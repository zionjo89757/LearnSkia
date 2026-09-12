# Skia 章节预研记录

> 调研日期：2026-09-11
>
> 范围：为 LearnSkia 章节大纲确认核心概念、合理顺序和当前上游边界。本文不是 API 冻结
> 文档；实现章节时仍需对照届时选定的 Skia revision。

## 结论摘要

1. Skia 的用户 API 以 `SkCanvas` 为绘制入口，以几何/图像描述“画什么”，以 `SkPaint`
   描述颜色、描边和效果，以 `SkSurface` 管理 Raster 或 GPU 绘制目标。因此章节应围绕这组
   对象建立主线，而不是照搬 OpenGL 的 shader/buffer/texture 顺序。
2. Raster surface 能把同一 Canvas 绘制逻辑输出为确定性图片，最适合作为入门环境和大部分
   章节的验证后端。GPU 应在公共绘制模型之后介绍。
3. Canvas 只维护矩阵和裁剪栈，大部分绘制属性属于 Paint；坐标系和状态栈应在 Path、Shader
   等复杂内容之前讲清。
4. 像素格式、Alpha 表示和色彩空间贯穿图片、混合、滤镜、SkSL 和 GPU，必须作为主干章节，
   不能降格为附录。
5. Skia 可以绘制 glyph，但完整 Unicode 排版还涉及 shaping、字体 fallback、双向文本和段落
   布局。文字章节需要分层介绍 `SkFont`/glyph、`SkShaper` 和 SkParagraph。
6. Ganesh 与 Graphite 都需要独立章节。Skia 不替应用创建底层 OpenGL/Vulkan 等上下文；
   Graphite 还显式区分录制与提交职责。
7. SkSL Runtime Effect 是 Skia 管线的一部分，不等同于独占 GPU 阶段的 GLSL fragment shader；
   坐标、颜色管理和预乘 Alpha 是必要前置知识。
8. Skia 上游使用 unit/GM/DM 做正确性验证、nanobench 做性能度量，并支持 trace/Perfetto。
   LearnSkia 不必复制整套基础设施，但应借鉴“同一绘制源跨配置输出”和原始像素验证思路。
9. WSI 应作为独立宿主层接入，而不是替代离屏输出。SDL3 窗口章节在本章内分离 scene 与
   Runner；headless 章节保留自己的完整源码和确定性测试，跨章节不建立源码依赖。

## 官方与上游资料

### 入门、构建与 API 模型

- [User Documentation](https://skia.org/docs/user/)：官方用户文档入口，概括 Text、Geometry、
  Image 能力和 Raster、GPU、PDF、SVG、Picture 等后端。
- [Release Information](https://skia.org/docs/user/release/)：Skia 推荐多数客户端跟随主线；
  需要较低更新频率时，可采用随 Chromium 稳定化的里程碑分支。本项目据此选择固定 M152
  提交，而不是假设 Skia 存在稳定 ABI 或 SemVer 发行版。
- [How to download Skia](https://skia.org/docs/user/download/)：官方源码与依赖获取流程。
- [How to build Skia](https://skia.org/docs/user/build/)：当前文档说明 Skia 使用 GN 配置、Ninja
  构建，使用 C++20；codec、ICU、字体和 GPU 等能力受 GN 参数控制。项目必须记录实际参数。
- [API Reference and Overview](https://skia.org/docs/user/api/)：核心类型清单和 Canvas/Paint
  总体模型。页面同时提醒官方文档仍在持续建设。
- [SkCanvas Overview](https://skia.org/docs/user/api/skcanvas_overview/)：Canvas 是绘制上下文，
  保存矩阵与裁剪状态，颜色和样式由 Paint 提供。
- [SkPaint Overview](https://skia.org/docs/user/api/skpaint_overview/)：Paint 承载颜色、描边、
  Shader、ColorFilter、BlendMode、MaskFilter 和 PathEffect 等绘制属性。
- [SkCanvas Creation](https://skia.org/docs/user/api/skcanvas_creation/)：展示 Raster、Ganesh、
  PDF、Picture 等 Canvas 的创建差异，并明确 GPU 上下文由调用方创建。
- [Skia Viewer](https://skia.org/docs/user/sample/viewer/)：上游交互工具可在窗口中切换 Raster
  与 GPU 后端并观察性能，证明交互 Runner 的学习价值，但不构成稳定宿主 API。
- [SDL3 CMake](https://github.com/libsdl-org/SDL/blob/main/docs/README-cmake.md)：SDL3 可以作为
  system package 或 vendored CMake 子项目使用；本项目固定 3.4.16 提交并构建静态库。
- [SDL3 High-DPI](https://wiki.libsdl.org/SDL3/README-highdpi)：不同桌面系统的 window coordinates
  与 pixels 关系不同，应查询真实 render output size。

### 几何、坐标、颜色与效果

- [Skia Coordinate Spaces](https://skia.org/docs/user/coordinates/)：区分 local/device space，
  并解释 Canvas matrix 与 Shader local matrix 的关系。
- [SkPath Overview](https://skia.org/docs/user/api/skpath_overview/)：Path 的官方概览，支持将
  任意轮廓、曲线和填充规则放入基础几何主线。
- [SkBlendMode Overview](https://skia.org/docs/user/api/skblendmode_overview/)：source、
  destination、Alpha 和标准混合模式的参考。
- [Skia Color Management](https://skia.org/docs/user/color/)：说明 transfer function、gamut、
  XYZ D50 连接空间、预乘处理与未标记色彩空间的兼容行为。
- [SkImage API](https://api.skia.org/classSkImage.html) 与
  [SkPixmap API](https://api.skia.org/classSkPixmap.html)：帮助区分不可变图像、像素访问、
  readback 和 row bytes；Doxygen 页面可能滞后，编码时以固定 revision 的头文件为准。

### 文字、记录与可扩展管线

- [Tips & FAQ](https://skia.org/docs/user/tips/)：明确“绘制 glyph”和“文本 shaping”不是同一
  件事，并指出 shaping 通常需要 HarfBuzz 等组件。
- [Text API Overview](https://docs.skia.org/docs/dev/design/text_overview/)：上游文本 API 的
  分层设计背景。它位于 design 文档下，应作为概念参考而非稳定 API 保证。
- [SkPicture API](https://api.skia.org/classSkPicture.html)：Picture 记录 Canvas 命令并可稍后
  回放；序列化外部资源需要显式处理。
- [SkSL & Runtime Effects](https://docs.skia.org/docs/user/sksl/)：SkSL 可生成 Shader、
  ColorFilter 与 Blender；文档详细说明 child shader、坐标、色彩空间和预乘 Alpha。
- [Graphite Context source](https://skia.googlesource.com/skia/+/main/src/gpu/graphite/Context.cpp)：
  当前上游源码显示 Graphite Context 可创建 Recorder，支持把录制与提交作为独立概念学习。
- [Ganesh GrDirectContext source](https://skia.googlesource.com/skia/+/main/include/gpu/ganesh/GrDirectContext.h)：
  当前上游 Ganesh 上下文接口。实现章节时还需结合所选 backend factory 头文件。

### 测试与性能

- [Testing](https://skia.org/docs/dev/testing/)：上游正确性、性能与大规模测试工具总览。
- [Correctness Testing](https://skia.org/docs/dev/testing/testing/)：DM 将 unit、GM、image、SKP
  等 source 跑到不同 config/sink，并以原始像素校验结果；适合作为项目测试架构参考。
- [Tracing Skia Execution](https://skia.org/docs/dev/tools/tracing/)：官方工具可输出 JSON trace，
  也支持 Perfetto；文档建议缩小场景和控制 trace 时长。
- [Profiling Skia with pprof](https://skia.org/docs/dev/testing/profiling/)：CPU/heap profile 的
  上游方案，适合放入可选性能扩展。

## 对 LearnOpenGL 组织方式的借鉴

本地 `LearnOpenGL-master/` 体现了三个值得保留的组织特点：数字化章节顺序、每章独立源码、
根构建脚本统一收集目标。LearnSkia 采用这些组织特点，但不复刻其知识顺序：

- OpenGL 内容围绕 GPU pipeline 和显式资源对象展开；Skia 章节应围绕 Canvas 绘制模型展开。
- LearnOpenGL 早期依赖窗口和实时渲染；LearnSkia 前半程可以用离屏 Raster PNG 降低门槛。
- Skia 的文本、颜色管理、多后端 Canvas 和记录系统需要独立主线，不能硬套 OpenGL 章节。

`LearnOpenGL-master/` 是本地只读参考，并已通过根 `.gitignore` 排除，不作为 LearnSkia 源码
或依赖提交。

## 本地环境核查

- `../engine/skia/` 实际属于 Flutter Engine checkout，只含 Skia 集成的 `BUILD.gn`、
  `flutter_defines.gni` 与部分 module 配置，不是完整 Skia 源码仓库。
- 首次验证时本机为 Apple Silicon、macOS 26.5.1、Apple Clang 17、CMake 4.4.2 和
  Ninja 1.13.2。
- 已根据 Skia 的稳定里程碑策略选择 `chrome/m152`，并固定到 2026-09-08 的提交
  `e8efd15f214a4d59b427f55f7769b6dbbb09bbcc`。固定 SHA 而不是分支名是项目可复现性的依据。
- 首章采用上游 GN/Ninja 构建 CPU-only `libskia.a`，LearnSkia 示例通过 CMake 链接；只启用
  Raster 和 PNG 编码所需功能。
- 窗口层使用 SDL 3.4.16，固定提交 `fa2c02bb6e21974a89ea9824bc53c9932abe5f9c`。本章只启用
  Video/Render，关闭音频、手柄、相机、HIDAPI 等无关子系统。

## 风险与后续预研

- **API 演进**：官网教程、Doxygen 和 main 分支可能不是同一 revision。每节实现时要用固定
  commit 的头文件核对 API，并在文档中标注 revision。
- **构建复杂度**：codec、HarfBuzz/ICU、Ganesh、Graphite 和具体 GPU backend 都受 GN 参数
  影响。需要设计一套最小构建矩阵，避免学习者一次编译无关模块。
- **跨平台差异**：系统字体、窗口、GPU 驱动和颜色输出会影响结果。主干测试以固定资源和
  Raster 为基线，GPU 测试使用容差与能力探测。
- **Graphite 状态**：可用 backend、公开接口和功能覆盖随 revision 变化。第 13 章必须基于
  当时选定版本重新做一次小范围上游核查。
- **资产许可**：项目需要可再分发字体和图片；选择资产前单独核对许可证，不直接复制网上
  示例资源。

版本、构建系统和第 1–3 章闭环均已验证。第 2 章保留完整单文件 Raster/PNG 程序，第 3 章
独立包含 scene 与 SDL3 Runner；下一步进入第 4 章坐标、变换与 Canvas 状态。
