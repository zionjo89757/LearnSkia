# LearnSkia

通过循序渐进的章节和可运行代码实践学习 Skia 渲染引擎。

## 当前阶段

项目已完成首轮内容预研，并以 macOS/Apple Silicon 作为第一阶段支持平台。当前固定使用
Skia `chrome/m152` 的提交 `e8efd15f214a4d59b427f55f7769b6dbbb09bbcc`，先从可验证的
Raster PNG 示例开始，主体章节完成后再逐步扩展到其他终端系统。

- [章节大纲](outline/README.md)
- [预研记录与资料索引](outline/research.md)
- [第 0 章：什么是 Skia，我们将怎样学习它](chapters/00_introduction/00_what_is_skia/chapter.md)
- [第 1 章：环境搭建与 Hello Skia](chapters/01_getting_started/01_hello_skia/chapter.md)
- [第 2 章：Canvas、Paint 与基本图元](chapters/01_getting_started/02_canvas_paint_primitives/chapter.md)
- [第 3 章：SDL3 窗口与跨平台 WSI](chapters/01_getting_started/03_sdl_window_wsi/chapter.md)
- [第 4 章：坐标系、变换与 Canvas 状态](chapters/01_getting_started/04_coordinates_transforms_state/chapter.md)
- [第 5 章：Path、曲线与几何运算](chapters/01_getting_started/05_paths_curves_geometry/chapter.md)

## macOS 快速开始

需要 Apple Silicon Mac、Xcode Command Line Tools、Python 3、CMake 和 Ninja。首次构建需要
下载固定 revision 的 Skia 源码以及 libpng、zlib：

```bash
./scripts/bootstrap_macos.sh
```

构建、运行和测试成功后，示例输出位于 `build/artifacts/hello_skia.png`。

第 3 章加入 SDL3 窗口后，可以在 macOS 启动交互式 Raster Runner：

```bash
open build/basic_shapes_app.app
```
