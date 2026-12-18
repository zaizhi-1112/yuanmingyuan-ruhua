package cn.ruhua.garden1786.pico;

import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.media.Image;
import android.media.MediaCodec;
import android.media.MediaCodecInfo;
import android.media.MediaFormat;
import android.media.MediaMuxer;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.os.ParcelFileDescriptor;
import android.provider.MediaStore;
import java.io.File;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.util.ArrayList;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.TimeUnit;

// The XR thread only takes an empty slot, copies the ready data and hands it back.
// If an encoder is late a frame is skipped. Timestamps stay on the garden clock.
final class Clip implements Runnable {
    static final int W=1280,H=720,FPS=24,VIDEO=0,AUDIO=1,SIZE=W*H*3/2;
    static final int SAMPLES=48000/FPS;
    private final Context app;
    private final boolean audio;
    private final int channels;
    private final ArrayBlockingQueue<Packet> free=new ArrayBlockingQueue<>(3);
    private final ArrayBlockingQueue<Packet> queue=new ArrayBlockingQueue<>(3);
    private final MediaCodec[] codec=new MediaCodec[2];
    private final int[] track={-1,-1};
    private final boolean[] eos=new boolean[2];
    private final MediaCodec.BufferInfo info=new MediaCodec.BufferInfo();
    private final ArrayList<Sample> early=new ArrayList<>();
    private boolean started=false;
    private volatile boolean finishing=false;
    private volatile int state=1;
    private MediaMuxer mux;
    private ParcelFileDescriptor fd;
    private Uri uri;
    private int sent=0,latest=-1,audioFrames=0;
    private final byte[] silence=new byte[8192];

    private static final class Packet {
        final ByteBuffer pixels=ByteBuffer.allocateDirect(SIZE);
        final ByteBuffer sound=ByteBuffer.allocateDirect(12000*4);
        int frame;
    }
    private static final class Sample {
        final int kind;
        final ByteBuffer bytes;
        final MediaCodec.BufferInfo meta=new MediaCodec.BufferInfo();
        Sample(int kind,ByteBuffer data,MediaCodec.BufferInfo info) {
            this.kind=kind;
            bytes=ByteBuffer.allocateDirect(info.size);bytes.put(data);bytes.flip();
            meta.set(0,info.size,Math.max(0L,info.presentationTimeUs),info.flags);
        }
    }
    Clip(Context context,boolean withAudio){
        app=context.getApplicationContext();audio=withAudio;channels=audio?2:1;
    }
    int state(){return state;}
    void finish(){finishing=true;}
    int put(ByteBuffer pixels,ByteBuffer sound,int frame){
        if(state!=2||finishing)return -1;
        Packet p=free.poll();if(p==null)return 0;
        if(pixels.remaining()!=SIZE||sound.remaining()>p.sound.capacity()||frame<0||frame>=60*FPS)return -1;
        p.frame=frame;p.pixels.clear();p.pixels.put(pixels);p.pixels.flip();
        p.sound.clear();p.sound.put(sound);p.sound.flip();
        if(!queue.offer(p)){free.offer(p);return 0;}
        return 1;
    }
    private void prepare() throws IOException {
        File root=app.getExternalFilesDir(Environment.DIRECTORY_MOVIES);
        if(root==null||root.getUsableSpace()<118000000L)throw new IOException();
        for(int i=0;i<3;i++)free.add(new Packet());
        MediaFormat fm=MediaFormat.createVideoFormat(MediaFormat.MIMETYPE_VIDEO_AVC,W,H);
        fm.setInteger(MediaFormat.KEY_BIT_RATE,8200000);
        fm.setInteger(MediaFormat.KEY_FRAME_RATE,FPS);
        fm.setInteger(MediaFormat.KEY_I_FRAME_INTERVAL,1);
        fm.setInteger(MediaFormat.KEY_COLOR_FORMAT,MediaCodecInfo.CodecCapabilities.COLOR_FormatYUV420Flexible);
        fm.setInteger(MediaFormat.KEY_COLOR_STANDARD,MediaFormat.COLOR_STANDARD_BT709);
        fm.setInteger(MediaFormat.KEY_COLOR_RANGE,MediaFormat.COLOR_RANGE_LIMITED);
        fm.setInteger(MediaFormat.KEY_COLOR_TRANSFER,MediaFormat.COLOR_TRANSFER_SDR_VIDEO);
        if(Build.VERSION.SDK_INT>=29)fm.setInteger(MediaFormat.KEY_MAX_B_FRAMES,0);
        configure(VIDEO,fm);
        if(audio){
            MediaFormat af=MediaFormat.createAudioFormat(MediaFormat.MIMETYPE_AUDIO_AAC,48000,2);
            af.setInteger(MediaFormat.KEY_AAC_PROFILE,MediaCodecInfo.CodecProfileLevel.AACObjectLC);
            af.setInteger(MediaFormat.KEY_BIT_RATE,128000);
            af.setInteger(MediaFormat.KEY_MAX_INPUT_SIZE,16384);
            configure(AUDIO,af);
        }
    }
    private void configure(int index,MediaFormat format) throws IOException {
        MediaCodec c=codec[index]=MediaCodec.createEncoderByType(format.getString(MediaFormat.KEY_MIME));
        c.configure(format,null,null,MediaCodec.CONFIGURE_FLAG_ENCODE);c.start();
    }
    private void openMovie() throws IOException {
        String name="Yuanmingyuan-"+System.currentTimeMillis()+".mp4";
        if(Build.VERSION.SDK_INT>=29){
            ContentValues meta=new ContentValues();
            meta.put(MediaStore.Video.Media.DISPLAY_NAME,name);
            meta.put(MediaStore.Video.Media.MIME_TYPE,"video/mp4");
            meta.put(MediaStore.Video.Media.RELATIVE_PATH,Environment.DIRECTORY_MOVIES+"/Ruhua");
            meta.put(MediaStore.Video.Media.IS_PENDING,1);
            ContentResolver r=app.getContentResolver();
            uri=r.insert(MediaStore.Video.Media.EXTERNAL_CONTENT_URI,meta);
            if(uri==null)throw new IOException();
            fd=r.openFileDescriptor(uri,"rw");if(fd==null)throw new IOException();
            mux=new MediaMuxer(fd.getFileDescriptor(),MediaMuxer.OutputFormat.MUXER_OUTPUT_MPEG_4);
        }else{
            File dir=app.getExternalFilesDir(Environment.DIRECTORY_MOVIES);if(dir==null)throw new IOException();
            File f=new File(dir,name);uri=Uri.fromFile(f);
            mux=new MediaMuxer(f.getAbsolutePath(),MediaMuxer.OutputFormat.MUXER_OUTPUT_MPEG_4);
        }
    }
    private void complete() throws IOException {
        if(!started||sent==0)throw new IOException();
        mux.stop();started=false;mux.release();mux=null;
        if(fd!=null){fd.close();fd=null;}
        if(Build.VERSION.SDK_INT>=29){
            ContentValues meta=new ContentValues();
            meta.put(MediaStore.Video.Media.IS_PENDING,0);
            if(app.getContentResolver().update(uri,meta,null,null)<1)throw new IOException();
        }
        app.getSharedPreferences("visit",Context.MODE_PRIVATE).edit().putString("latest_clip",uri.toString())
                .putInt("length",((latest+1)*1000+FPS-1)/FPS).apply();
    }
    private void receive(int kind,long timeout) throws IOException {
        if(eos[kind])return;
        final MediaCodec c=codec[kind];
        for(int n=0;n<48;n++){
            int id=c.dequeueOutputBuffer(info,n==0?timeout:0);
            if(id==MediaCodec.INFO_TRY_AGAIN_LATER)return;
            if(id==MediaCodec.INFO_OUTPUT_FORMAT_CHANGED){
                if(track[kind]>=0)throw new IOException();
                if(mux==null)openMovie();
                track[kind]=mux.addTrack(c.getOutputFormat());
                if(track[0]>=0&&(!audio||track[1]>=0)){
                    mux.start();started=true;
                    for(Sample s:early)mux.writeSampleData(track[s.kind],s.bytes,s.meta);
                    early.clear();
                }
            }
            if(id<0)continue;
            try{
                if(info.size>0&&(info.flags&MediaCodec.BUFFER_FLAG_CODEC_CONFIG)==0){
                    info.presentationTimeUs=Math.max(0L,info.presentationTimeUs);
                    ByteBuffer data=c.getOutputBuffer(id);
                    if(data==null)throw new IOException();
                    data.limit(info.offset+info.size);data.position(info.offset);
                    if(started)mux.writeSampleData(track[kind],data,info);
                    else{
                        if(early.size()>=64||info.size>2*SIZE)throw new IOException();
                        early.add(new Sample(kind,data,info));
                    }
                }
                if((info.flags&MediaCodec.BUFFER_FLAG_END_OF_STREAM)!=0){eos[kind]=true;return;}
            }finally{c.releaseOutputBuffer(id,false);}
        }
    }
    private int acquire(int kind) throws IOException {
        long deadline=System.nanoTime()+2500000000L;
        do{
            receive(kind,0);
            int id=codec[kind].dequeueInputBuffer(5000L);
            if(id>=0)return id;
        }while(System.nanoTime()<deadline);
        throw new IOException();
    }
    private static native boolean plane(ByteBuffer src,int offset,ByteBuffer dst,int offsetDst,int line,int pixel,int width,int height);
    private void video(Packet p) throws IOException {
        if(p.frame<=latest)throw new IOException();
        int id=acquire(VIDEO);
        MediaCodec c=codec[VIDEO];
        try(Image image=c.getInputImage(id)){
            if(image==null||image.getWidth()!=W||image.getHeight()!=H)throw new IOException();
            Image.Plane[] channels=image.getPlanes();
            if(channels.length!=3)throw new IOException();
            int offset=0;
            for(int j=0;j<3;j++){
                int w=j==0?W:W/2,h=j==0?H:H/2;
                Image.Plane part=channels[j];
                ByteBuffer target=part.getBuffer();
                if(!plane(p.pixels,offset,target,target.position(),part.getRowStride(),part.getPixelStride(),w,h))throw new IOException();
                offset+=w*h;
            }
            c.queueInputBuffer(id,0,SIZE,p.frame*1000000L/FPS,0);
        }
        latest=p.frame;sent++;receive(VIDEO,0);
    }
    private void audio(Packet p) throws IOException {
        int target=(p.frame+1)*SAMPLES;
        int from=Math.max(0,target-p.sound.remaining()/4);
        while(audioFrames<target){
            int id=acquire(AUDIO);
            ByteBuffer b=codec[AUDIO].getInputBuffer(id);if(b==null)throw new IOException();
            b.clear();
            int frames=Math.min(b.remaining()/4,target-audioFrames);
            if(frames<=0)throw new IOException();
            int silent=Math.min(frames,Math.max(0,from-audioFrames));
            for(int n=silent*4;n>0;n-=silence.length)b.put(silence,0,Math.min(n,silence.length));
            if(frames>silent){
                int off=(audioFrames+silent-from)*4;
                ByteBuffer src=p.sound.duplicate();
                src.position(off);src.limit(off+(frames-silent)*4);b.put(src);
            }
            codec[AUDIO].queueInputBuffer(id,0,frames*4,audioFrames*1000000L/48000,0);
            audioFrames+=frames;
        }
        receive(AUDIO,0);
    }
    private void drain() throws IOException {
        if(sent<1)throw new IOException();
        for(int k=0;k<channels;k++){
            int id=acquire(k);
            codec[k].queueInputBuffer(id,0,0,(latest+1)*1000000L/FPS,MediaCodec.BUFFER_FLAG_END_OF_STREAM);
        }
        long deadline=System.nanoTime()+4000000000L;
        while(!eos[0]||(audio&&!eos[1])){
            for(int k=0;k<channels;k++)receive(k,3500);
            if(System.nanoTime()>deadline)throw new IOException();
        }
    }
    private void release(){
        for(MediaCodec c:codec)if(c!=null){
            try{c.stop();}catch(RuntimeException ignored){}
            try{c.release();}catch(RuntimeException ignored){}
        }
        if(mux!=null)try{mux.release();}catch(RuntimeException ignored){}
        if(fd!=null)try{fd.close();}catch(IOException ignored){}
        queue.clear();free.clear();early.clear();
    }
    @Override public void run(){
        boolean saved=false;
        try{
            prepare();state=2;
            while(!finishing||!queue.isEmpty()){
                Packet p=queue.poll(28,TimeUnit.MILLISECONDS);
                if(p!=null){
                    video(p);if(audio)audio(p);
                    free.offer(p);
                }else for(int k=0;k<channels;k++)receive(k,0);
            }
            state=3;drain();complete();saved=true;
        }catch(IOException|RuntimeException|OutOfMemoryError ignored){
            // Failure is displayed by the VR interface. Unfinished rows stay pending.
        }catch(InterruptedException e){Thread.currentThread().interrupt();}
        finally{release();state=saved?4:-1;}
    }
}
