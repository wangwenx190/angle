# ANGLE 定制版

本仓库的 `main` 分支为 [Qt SDK](https://github.com/wangwenx190/qt-sdk) 提供 Windows 版 EGL 和 OpenGL ES。`upstream` 跟踪 [Google ANGLE 的 main 分支](https://github.com/google/angle/tree/main)。

## 为 Qt 单独构建 D3D11 后端

上游的完整构建流程需要准备 Chromium 的工具链和多组外部依赖。Qt 在 Windows 上只需要其中一部分功能。为减少额外下载，并让 ANGLE 使用与 Qt Base 一致的编译器、运行库和优化参数，本分支增加了由 SDK 直接调用的 CMake 构建入口。

- **后端范围。** 从上游维护的源码清单中选取 EGL、OpenGL ES、着色器编译器、HLSL 转换器和 D3D11 渲染后端，补齐 Win32 窗口及图形设备支持。硬件加速不可用时可以使用 D3D11 的 WARP 软件渲染。此构建入口不包含其他图形后端，未启用的捕获、回溯和软件纹理解码功能使用上游的空实现。
- **版本与缓存。** 构建时生成 ANGLE 提交信息和程序序列化版本，让运行时能识别所用版本，并在相关源码变化后区分不同版本的着色器缓存。
- **部署方式。** 同一组源码可以生成 `libEGL` 和 `libGLESv2` 的动态库或静态库，并安装对应头文件。动态构建保留标准导出入口，便于独立部署和更新。静态构建允许 Qt 的 Windows 平台插件直接链接这两个库，减少运行时需要携带的 DLL。

## 让程序缓存复用 Qt 的 zlib

着色器程序序列化和内存缓存原先使用 Chromium 提供的压缩辅助接口。为了避免单独拉取这套依赖，本分支直接编译 [Qt Base 内置的 zlib 源码](https://github.com/wangwenx190/qtbase/tree/custom3/src/3rdparty/zlib)，并提供 gzip 压缩所需的容量估算和写入逻辑。这样可以先构建 ANGLE，再构建使用它的 Qt，无需预先安装 Qt Core。

缓存仍使用 gzip 格式。压缩前检查输入长度能否由底层接口表示，解压时检查数据长度、声明的解压大小和调用方设置的上限，再通过 ANGLE 的流式解压器核对实际输出长度。这些检查用于拒绝截断、损坏或过大的缓存数据。

此构建入口按 SDK 的目录布局查找源码，要求本仓库位于 `vendor/angle`，并在 SDK 根目录下提供配套的 `qtbase`。

[查看相对上游的完整差异](https://github.com/wangwenx190/angle/compare/upstream...main) · [许可声明](LICENSE)
