# 圆明园入画

这是一款面向 PICO 4 Ultra 的离线 VR 游园应用。场景以 1786 年为背景，用艺术复原的方式呈现圆明园、长春园和绮春园的景观。可探访 72 处景点、取桨泛舟、拨动时盘看海晏堂水钟和夜间提灯，还可以使用望远镜和全景图。

[下载 1.1.1 签名 APK](https://github.com/zaizhi-1112/yuanmingyuan-ruhua-download/releases/download/v1.1.1/yuanmingyuan-ruhua-1.1.1.apk)　·　[安装与操作说明](https://github.com/zaizhi-1112/yuanmingyuan-ruhua-download#readme)

![万方安和的木桥，圆明园入画](media/poster.jpg)

## 体验与核验

本次版本为 1.1.1，内部构建号 4。应用标识为 `cn.ruhua.garden1786.pico`。原生 C++ 与 OpenGL ES 3 渲染，使用 PICO OpenXR Native SDK 3.0.0 和 Android 的 arm64-v8a 架构。应用本身不需要账号或联网。

- 初次运行时选手柄练习或直接游园。用食指扣扳机选中，左摇杆移动，右摇杆转向。按下左摇杆打开游园册，右手 B 或左手 Y 返回。
- 在游园册里选乘船。上船后左右手握住握把键取桨，手向后划，松开即可收桨。徒手游园需先在头显系统开启手势追踪，用拇指和食指捏合点选，拇指和中指捏合握桨。
- 打开时盘，选择正午观看十二兽首齐喷，切换到夜晚可查看提灯人、船灯和檐灯。建议在身边留出挥臂的空间。
- 1.1.1 修复了手柄练习第 7 步开册后无法继续的问题，增加左右按键提示，改进虎口、握桨和船舱细节。第 4 次构建将应用改名为《圆明园入画》，沿用原签名与包名。
- 展示图来自相同的原生渲染器和模拟输入。第 4 次构建的验证涵盖包签名、文件、源码编译和模拟操作，尚无本次构建的真机帧率结论。

## 复核源码

`app/` 是 Android 入口、媒体和 OpenXR 会话，`engine/` 是双眼绘制、导航和交互逻辑，`generated/` 是渲染与场景所需的生成表，`res/` 是 Android 资源。平台文案及展示素材分别在 `vibelab.yaml` 和 `media/`。

使用 Python 3.10 或更新版本、JDK 21、Android 34 的构建工具和平台、Android NDK 的 arm64 工具链及 PICO OpenXR Native SDK 3.0.0 头文件。设置以下环境变量。

- `JAVA_HOME` 指向 JDK，`BUILD_TOOLS` 指向含 aapt2、zipalign 和 lib/d8.jar 的目录，`ANDROID_JAR` 指向 android.jar。
- `ANDROID_NDK_HOME` 指向 NDK 根目录或其 LLVM 工具链目录，`OPENXR_INCLUDE` 指向含 openxr/openxr.h 的头文件目录。可用 `CXX` 指定兼容的 clang++。
- 将本次签名 APK 作为只读资源包，使用 `python3 -B build.py yuanmingyuan-ruhua-1.1.1.apk --compile-only`。脚本会校验整包摘要、316 项资源和 OpenXR 加载器，重新编译 C++ 引擎与 Java 入口，并比对二进制摘要。渲染代码、逻辑和入口都由本仓库源码编译。
- 省略 `--compile-only` 会生成 `out/unsigned.apk`。本地完整封装请预留足够磁盘空间。测试重签名请用独立测试设备和自己的测试证书。签名私钥不在仓库中。不同证书不能覆盖正式版本，请勿卸载已有存档的应用。

`release.json` 保存本次可安装版本的 SHA-256 和逐项资源摘要。仓库不包含发布账号、签名材料或真实房间图像。
