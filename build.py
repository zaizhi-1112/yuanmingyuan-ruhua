"""Compile the Android / OpenXR client without signing keys or network access."""
from pathlib import Path
from subprocess import run
import argparse, gzip, hashlib, io, json, os, shutil, zipfile

ROOT = Path(__file__).resolve().parent
OUT = ROOT/'out'
APP = ROOT/'app'
LIB = 'lib/arm64-v8a/'
SDK = json.loads((ROOT/'release.json').read_text())

def digest(stream):
    h = hashlib.sha256()
    for block in iter(lambda: stream.read(1024*1024), b''):
        h.update(block)
    return h.hexdigest()

def verified(path, expected):
    with path.open('rb') as stream:
        if digest(stream) != expected:
            raise ValueError('File does not match release manifest: '+str(path))

def env(key):
    path = Path(os.environ[key]).expanduser().resolve(strict=True)
    return path

def call(*args):
    run([str(arg) for arg in args], check=True)

def compile_engine():
    ndk = env('ANDROID_NDK_HOME')
    if (ndk/'toolchains').exists():
        ndk = next((ndk/'toolchains/llvm/prebuilt').glob('*'))
    target = ndk/'sysroot/usr/lib/aarch64-linux-android/28'
    clang = os.environ.get('CXX',str(ndk/'bin/clang++'))
    builtin = next((ndk/'lib/clang').glob('*/lib/linux/libclang_rt.builtins-aarch64-android.a'))
    headers = env('OPENXR_INCLUDE')
    if not (headers/'openxr/openxr.h').exists():
        raise ValueError('OPENXR_INCLUDE must contain openxr/openxr.h')
    obj = OUT/'garden.o'
    call(clang, '--target=aarch64-linux-android28','--sysroot='+str(ndk/'sysroot'),
         '-fPIC','-mno-outline-atomics','-fstack-protector-strong','-std=c++17','-fno-math-errno','-O3',
         '-fvisibility=hidden','-fno-exceptions','-fno-rtti','-ffunction-sections','-fdata-sections',
         '-Wall','-Wextra','-Werror','-Wno-missing-field-initializers','-nostdinc++',
         '-I',ROOT/'engine','-I',ROOT/'generated','-I',headers,'-c',APP/'entry.cpp','-o',obj)
    call(ndk/'bin/lld','-flavor','gnu','-shared','-soname','libruhua.so','--no-undefined',
         '--strip-all','--gc-sections','-z','relro','-z','now','-z','noexecstack',
         '-z','max-page-size=16384','--build-id=sha1',target/'crtbegin_so.o',obj,
         '-L'+str(target),'-L'+str(OUT),'-lopenxr_loader','-lGLESv3','-lEGL','-landroid',
         '-laaudio','-llog','-ldl','-lm','-lz','-lc',builtin,target/'crtend_so.o','-o',OUT/'libruhua.so')

def compile_android():
    bt, jar, jdk = env('BUILD_TOOLS'), env('ANDROID_JAR'), env('JAVA_HOME')/'bin'
    res, apk = OUT/'res.zip', OUT/'base.apk'
    classes, dex = OUT/'classes', OUT/'dex'
    for folder in (classes,dex):
        folder.mkdir(exist_ok=True)
    call(bt/'aapt2','compile','--dir',ROOT/'res','-o',res)
    call(bt/'aapt2','link','-o',apk,'-I',jar,'--manifest',APP/'AndroidManifest.xml','--java',OUT,res)
    call(jdk/'javac','-J-Xmx256m','-encoding','UTF-8','--release','8','-classpath',jar,'-d',classes,
         OUT/'cn/ruhua/garden1786/pico/R.java',APP/'Garden.java',APP/'Clip.java',APP/'Theatre.java')
    call(jdk/'java','-Xmx320m','-XX:ActiveProcessorCount=2','-Dfile.encoding=UTF-8','-cp',
         bt/'lib/d8.jar','com.android.tools.r8.D8','--release','--min-api','28','--lib',jar,
         '--output',dex,*sorted(classes.rglob('*.class')))
    return apk

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('package',type=Path,help='Signed 1.1.5 build 8 or 9, used as the read-only asset pack')
    parser.add_argument('--compile-only',action='store_true',help='Validate assets and compile both code layers without duplicating large files')
    args = parser.parse_args()
    with args.package.open('rb') as stream:
        package_hash = digest(stream)
    base_pack = package_hash == SDK['asset_base']['sha256']
    if not base_pack and package_hash != SDK['sha256']:
        raise ValueError('Unexpected APK. Use the signed 1.1.5 asset pack.')
    # The new window controls use a different glyph table. Ship its matching
    # texture so a clean checkout still works with the published build 8 APK.
    atlas_key = 'assets/characters.bin'
    with gzip.open(ROOT/'generated/characters.bin.gz', 'rb') as stream:
        atlas = stream.read(2880*2220+1)
    if hashlib.sha256(atlas).hexdigest() != SDK['assets'][atlas_key]:
        raise ValueError('Incorrect glyph atlas')
    OUT.mkdir(exist_ok=True)
    with zipfile.ZipFile(args.package) as source:
        assets = SDK['assets']
        if {x for x in source.namelist() if x.startswith('assets/')} != set(assets):
            raise ValueError('Unexpected asset inventory')
        for key, expected in assets.items():
            if base_pack and key == atlas_key:
                expected = SDK['asset_base']['characters']
            with source.open(key) as stream:
                if digest(stream)!=expected:
                    raise ValueError(key)
        loader = OUT/'libopenxr_loader.so'
        loader.write_bytes(source.read(LIB+loader.name))
        verified(loader,SDK['loader'])
        compile_engine()
        base = compile_android()
        for path, ref in ((OUT/'libruhua.so','engine'),(OUT/'dex/classes.dex','dex')):
            with path.open('rb') as stream:
                print(path.name, 'matches identical toolchain' if digest(stream)==SDK[ref] else 'compiled with a different binary digest')
        print('Verified',len(assets),'in-package assets')
        if args.compile_only:
            return
        with zipfile.ZipFile(base,'a') as dst:
            for lib in ('libruhua.so','libopenxr_loader.so'):
                dst.write(OUT/lib,LIB+lib)
            dst.write(OUT/'dex/classes.dex','classes.dex',zipfile.ZIP_DEFLATED)
            for key in assets:
                info = zipfile.ZipInfo(key)
                info.compress_type = source.getinfo(key).compress_type
                with (io.BytesIO(atlas) if key == atlas_key else source.open(key)) as inp, dst.open(info,'w') as target:
                    shutil.copyfileobj(inp,target,512*1024)
        unsigned = OUT/'unsigned.apk'
        call(env('BUILD_TOOLS')/'zipalign','-f','-p','4',base,unsigned)
        call(env('BUILD_TOOLS')/'zipalign','-c','-p','4',unsigned)
        print('Unsigned build at',unsigned)

if __name__ == '__main__':
    main()
