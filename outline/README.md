# LearnSkia 章节大纲

> 状态：章节规划 v0.3（2026-09-11）

本大纲圈定 LearnSkia 的知识边界和阅读顺序。项目直接以章节组织知识讲解和代码实践，不再
设置课时这一层级。只有当某章的文档、代码与验证方式都准备好时，才在 `chapters/` 中
创建对应实现。

## 内容定位

内容面向具备基础 C++ 能力、但不要求有图形学经验的读者。读完并完成主干章节后，应当能：

- 解释 Skia 的即时模式绘制模型，以及 `SkSurface`、`SkCanvas`、`SkPaint` 等核心对象的职责。
- 正确处理路径、坐标变换、裁剪、图层、像素格式、透明度、色彩空间与图像采样。
- 理解字形绘制、文本 shaping 和段落布局是不同层次的问题。
- 在 Raster、Ganesh、Graphite、PDF、Picture 等目标之间识别公共 API 与后端差异。
- 编写 SkSL Runtime Effect，并理解它在 Skia 绘制管线中的位置。
- 使用确定性图片、基准测试和 trace 定位正确性与性能问题。
- 独立完成一个具有资源管理、缓存、测试与性能分析的 2D 渲染项目。

## 章节设计原则

- **双运行载体**：Raster PNG 提供确定性输出和自动测试；SDL3 窗口提供持续运行、交互与
  实时观察。二者调用同一份绘制函数，窗口模式不替代离屏基线。
- **WSI 早接入、GPU 晚接入**：基础图元之后先用 SDL3 + Raster 讲窗口、事件、缩放和呈现；
  掌握公共绘制模型后，再把同一窗口主线升级为 Vulkan + Ganesh/Graphite。
- **先公共模型，后具体后端**：先掌握 Canvas/Paint/Path/Image，再分别学习 Ganesh 与
  Graphite，避免把某个 GPU API 误认为 Skia 本身。
- **颜色与透明度提前讲透**：预乘 Alpha、色彩空间和混合会影响图像、滤镜、SkSL 与 GPU，
  不能只作为附录。
- **文字单独成章**：绘制 glyph 不等于把 Unicode 文本正确排版；字体匹配、shaping、换行和
  双向文本必须明确分层。
- **测试贯穿全程**：每章都要有可观察结果，最终章再系统学习 GM/DM、基准和 tracing 思路。
- **API 以选定版本为准**：Skia 文档明确仍在持续建设，章节实现前必须锁定 revision，并对照
  对应头文件验证名称和行为。

## 学习路线总览

从 [第 0 章：什么是 Skia，我们将怎样学习它](../chapters/00_introduction/00_what_is_skia/chapter.md)
开始，建立项目边界与全书的阅读地图。

| 阶段 | 章节 | 核心问题 | 代表性实践输出 |
| --- | --- | --- | --- |
| I 基础 | 00–05 | 如何建立绘制目标、运行程序并描述几何与空间？ | PNG、SDL3 窗口、路径实验 |
| II 内容 | 06–10 | 像素、图像、颜色、效果和文字如何进入管线？ | 采样对照、混合图谱、排版卡片 |
| III 管线 | 11–14 | 如何记录、换后端并扩展渲染管线？ | SKP/PDF、Vulkan 窗口、SkSL 效果 |
| IV 工程 | 15 | 如何验证、分析并完成真实渲染项目？ | 回归测试、trace、综合作品 |

主干依赖关系为：

```text
00 → 01 → 02 → 03 → 04 → 05 → 06 → 07 → 08 → 09 → 10 → 11
               │                                       ├────→ 12 → 13
               │                                       └────→ 14
               └─ 各章保留独立绘制代码，窗口章内部再分离 scene 与 Runner
11 + 12 + 13 + 14 → 15
```

Graphite 与 SkSL 并非严格串行：学完公共绘制管线后可以分别学习，但综合项目应理解二者如何
与 Skia 后端协作。

## 第一阶段：建立绘制心智模型

### 01. 环境、构建与第一张图片

**目标**：跑通最小闭环，建立“创建目标 → 获取 Canvas → 发出绘制命令 → 快照 → 编码”的
整体认识。

内容范围：

1. 回顾第 0 章的 Skia 职责边界，并明确本章只验证 Raster 最小闭环。
2. 获取并锁定 Skia revision；GN/Ninja、C++20、Debug/Release 与可选依赖概念。
3. LearnSkia 根构建入口与 `SKIA_DIR`/等价配置，不写死本机路径。
4. `SkImageInfo`、Raster `SkSurface`、`SkCanvas`、`SkPaint` 的首次相遇。
5. `makeImageSnapshot()`、PNG 编码、文件流与错误处理。
6. `sk_sp`、引用计数和由谁拥有 `SkCanvas`。

章节实践：生成一张固定尺寸的 `hello_skia.png`，绘制背景和一个简单图形；自动检查文件可
解码、尺寸正确，并抽查关键像素。

暂不包含：窗口系统、GPU 上下文、复杂字体配置。

### 02. Canvas、Paint 与基本图元

**目标**：理解 Skia 将“画什么”和“怎么画”分离的 API 设计。

内容范围：

1. `SkCanvas` 的绘制入口与目标；`clear`、`drawColor`、`drawPaint` 的区别。
2. 点、线、矩形、圆角矩形、圆、椭圆等基本图元。
3. `SkPaint` 的 fill/stroke、颜色、线宽、端点、连接和抗锯齿。
4. 浮点几何、像素覆盖与为什么坐标不总是“落在某个像素上”。
5. 复用 Paint 与保持示例状态可读性的平衡。

章节实践：绘制“图元与画笔样式表”，用同一几何比较填充、描边、端点和抗锯齿。

### 03. SDL3 窗口与跨平台 WSI

**目标**：让同一份 Skia 绘制代码在持续运行的跨平台窗口中显示，同时明确窗口系统、SDL3
与 Skia 的职责边界。

内容范围：

1. WSI 负责什么：窗口、事件循环、输入、尺寸变化、High-DPI 与最终呈现。
2. 用 `draw_scene(SkCanvas*)` 隔离内容绘制与宿主代码，由 Runner 负责尺寸映射。
3. headless Raster 章节与 SDL3 窗口章节各自保留完整绘制代码，不建立跨章节源码依赖。
4. SDL Window、Renderer、streaming texture 与事件循环的最小关系。
5. `SDL_GetRenderOutputSize()`、window coordinates、真实 pixels 与显示缩放。
6. 锁定 texture，通过 `SkSurfaces::WrapPixels()` 直接绘制，避免中间 copy。
7. RGBA、pitch、premultiplied Alpha 与 `SDL_BLENDMODE_NONE` 的边界。
8. resize 后重建 texture，按需重绘、简单输入和资源销毁顺序。

章节实践：把第 2 章的图元样式表同时输出为 PNG 并显示在 SDL3 可缩放窗口中；窗口变化时正确重绘，
自动测试仍走离屏 Runner。

实现边界：SDL Renderer 只呈现 Skia 已完成的 Raster 像素，不在本章引入 Skia GPU backend；
SDL 固定版本并只构建 Video/Render 所需子系统。

### 04. 坐标系、变换与 Canvas 状态

**目标**：建立 local space、device space、矩阵栈和状态隔离的心智模型。

内容范围：

1. 左上角原点、设备坐标和局部坐标。
2. 平移、缩放、旋转、斜切、矩阵连接与变换顺序。
3. `save()`、`restore()`、`SkAutoCanvasRestore` 与状态作用域。
4. 矩形、圆角矩形、Path 裁剪及抗锯齿裁剪。
5. Canvas 变换与 Shader local matrix 的差异预览。

章节实践：绘制带局部坐标网格的机械臂或太阳系层级图，并制作裁剪前后对照。

### 05. Path、曲线与几何运算

**目标**：用轮廓描述任意 2D 几何，并理解填充、描边和路径质量。

内容范围：

1. contour、`moveTo`、直线、二次/三次 Bézier、conic、arc 与 close。
2. winding/even-odd 填充规则和孔洞。
3. stroke 如何展开为覆盖区域；join、cap、miter limit。
4. Path 测量、分段与沿路径放置内容。
5. Path effect 与虚线；PathOps 的并、交、差、异或作为进阶内容。
6. 抗锯齿、曲线细分与“视觉正确”不等于“几何精确”。

章节实践：构建可组合图标，展示填充规则与布尔运算，并输出轮廓调试叠层。

## 第二阶段：像素、内容与视觉效果

### 06. 像素内存与图像对象

**目标**：分清描述、存储、可变像素视图、不可变图像和绘制目标。

内容范围：

1. `SkImageInfo`：尺寸、`SkColorType`、`SkAlphaType`、`SkColorSpace`。
2. row bytes、地址、对齐和安全计算缓冲区大小。
3. `SkPixmap`、`SkBitmap`、`SkImage`、`SkSurface` 的职责和所有权。
4. 直接包装像素、复制、快照、不可变性与 copy-on-write 的可观察行为。
5. `peekPixels`、`readPixels`、GPU 像素不可直接访问的边界。

章节实践：生成棋盘像素缓冲，将其包装、绘制、快照并安全读回；验证尺寸、步长和像素值。

### 07. 图像解码、编码与采样

**目标**：正确地把外部图片变成 Skia 内容，并理解缩放质量与资源成本。

内容范围：

1. `SkData`、codec、延迟解码和错误输入。
2. 图像方向、尺寸、子集、缩放与目标矩形。
3. `SkSamplingOptions`：nearest、linear、cubic 与 mipmap。
4. tile mode 与 image shader；普通颜色图像和数据纹理的区别预告。
5. PNG/JPEG/WebP 等编码能力由构建选项决定，不能假设全部存在。
6. CPU/GPU 上传、读回和缓存成本的初步认识。

章节实践：制作多种采样方式的缩放对照图，并对无效图片给出可诊断错误。

### 08. 颜色、Alpha 与混合

**目标**：理解像素为何呈现为某种颜色，以及透明内容如何与背景合成。

内容范围：

1. 颜色分量、整数/浮点表示、sRGB 与线性光。
2. straight/unpremultiplied 与 premultiplied Alpha。
3. source、destination、Porter–Duff 和常用 `SkBlendMode`。
4. `SkColorSpace`、transfer function、gamut、源到目标的颜色转换。
5. 未标记色彩空间的兼容行为，以及为什么显式标记更可预测。
6. HDR/广色域作为进阶认知，不在首个实践中追求平台显示一致。

章节实践：生成可计算验证的 source-over 图和混合模式图谱；比较 sRGB 与线性空间中的渐变或
混合结果。

### 09. Shader、Filter、Effect 与 Layer

**目标**：理解 `SkPaint` 上的效果节点如何组成绘制管线，以及何时需要中间图层。

内容范围：

1. 线性、径向、扫描与双点锥形渐变 `SkShader`。
2. 图片 Shader、tile mode 与 local matrix。
3. `SkColorFilter`、`SkMaskFilter`、`SkImageFilter`、`SkPathEffect` 的作用阶段。
4. 效果组合、输入/输出边界和 filter bounds。
5. `saveLayer` 的语义、合成时机、离屏分配与常见性能陷阱。
6. 用清晰的管线图连接 geometry、coverage、shader、filter、blend 与 destination。

章节实践：实现一张效果卡片，分别开关渐变、模糊、颜色矩阵、阴影与 layer，记录输出和中间
表面尺寸。

### 10. 字体、Glyph、Shaping 与段落布局

**目标**：从“画出字形”走向“正确排版 Unicode 文本”。

内容范围：

1. `SkTypeface`、`SkFont`、font metrics、glyph ID 与文字基线。
2. UTF 编码、字符、码点、字素簇和 glyph 的区别。
3. 直接 glyph 绘制、`SkTextBlob` 及其适用边界。
4. shaping：字形选择、kerning、连字、复杂文字与双向文本。
5. `SkShaper` 与 HarfBuzz/ICU 等可选构建依赖。
6. SkParagraph：样式 run、换行、对齐、fallback、hit testing 的整体流程。
7. 测试字体固定化，避免系统字体差异造成不稳定截图。

章节实践：排版包含中英混排、连字和 RTL 片段的卡片；输出 glyph/cluster 调试信息和最终 PNG。

## 第三阶段：记录系统与渲染后端

### 11. Picture、回放与文档后端

**目标**：理解绘制命令可以被记录、重放和发送到不同类型的 Canvas。

内容范围：

1. `SkPictureRecorder`、recording canvas、cull rect 与不可变 `SkPicture`。
2. 回放、嵌套、矩阵/裁剪隔离、操作数与近似内存成本。
3. SKP 序列化的资源回调、版本兼容和不受信输入边界。
4. Raster、Picture、PDF、SVG Canvas 的共同点与能力差异。
5. `SkDocument` 的分页模型；矢量输出中可能发生的栅格化降级。

章节实践：用同一个纯绘制函数输出 PNG、SKP 和 PDF，并比较哪些视觉效果能保持矢量语义。

### 12. GPU 渲染与 Ganesh

**目标**：理解 Skia 接入而不创建原生 GPU 上下文，并能完成最小 Ganesh 生命周期。

内容范围：

1. Raster 与 GPU 后端的 API 公共层；延迟执行、flush、submit、同步和读回。
2. 复用第 3 章的 SDL3 WSI，由 SDL 提供 Vulkan instance extensions 和平台 `VkSurfaceKHR`。
3. 由宿主创建 Vulkan instance、physical/device queue 和 swapchain，Skia 不替应用创建它们。
4. `GrDirectContext`、backend texture/render target 与 GPU `SkSurface`。
5. swapchain image acquire、flush、submit、present 与 resize 的帧生命周期。
6. 资源缓存、预算、上下文丢失和销毁顺序。
7. CPU/GPU 跨越、上传/读回、批处理与避免无意义同步。
8. 用同一绘制函数对比 Raster 与 Ganesh 输出；允许合理的后端像素容差。

章节实践：先在 macOS + MoltenVK 上显示并导出 Vulkan GPU 画面，记录 acquire/flush/present
时序；随后用相同 SDL3/Vulkan 主线验证 Windows 与 Linux。

### 13. Graphite：新一代 GPU 架构

**目标**：建立 Graphite 的独立心智模型，而不是机械替换 Ganesh 类型名。

内容范围：

1. 为什么同时讲 Ganesh 与 Graphite；二者共享 Canvas API 但架构和生命周期不同。
2. Graphite `Context`、`Recorder`、Recording/提交与线程责任。
3. Surface、纹理、同步、资源提供和缓存的基本关系。
4. backend factory 与当前可用后端由编译参数、平台和 revision 决定。
5. 预编译/管线缓存等性能主题只在当前选定 revision 验证后展开。
6. 功能支持差异与 fallback 必须显式报告，不能静默把 Graphite 示例切回 Ganesh。

章节实践：移植第 12 章的公共绘制函数和 SDL3/Vulkan 窗口宿主，记录 Graphite 的录制与提交阶段，
并比较输出与生命周期。

### 14. SkSL 与 Runtime Effects

**目标**：用自定义代码扩展 Skia 管线，并正确处理坐标、子 Shader、颜色和预乘 Alpha。

内容范围：

1. SkSL 与 GLSL 的相似点及根本区别：编写的是 Skia 管线中的一个节点。
2. `SkRuntimeEffect` 编译结果、错误文本、uniform 与 child shader。
3. Shader、ColorFilter、Blender 三类 Runtime Effect 的输入输出契约。
4. local coordinates、image shader 的非归一化坐标与 local matrix。
5. `layout(color)`、工作色彩空间、raw image shader 与数据纹理。
6. 所有 Shader 输出预乘颜色；透明效果的正确与错误对照。
7. CPU/Raster 与不同 GPU 后端的能力限制、测试矩阵和失败策略。

章节实践：完成一个组合渐变、图片和时间 uniform 的效果，并在 Raster 与可用 GPU 后端上做
结果对比；编译错误必须可读。

## 第四阶段：工程质量与综合实践

### 15. 测试、调试、性能与综合项目

**目标**：把前面知识整合成可维护、可测量的渲染程序，并学会用证据定位问题。

内容范围：

1. 确定性 Raster 测试：尺寸、像素探针、原始像素 hash 与基准图片 diff。
2. 理解 Skia 上游的 unit test、GM、DM、Skia Gold 与跨后端测试思路。
3. microbenchmark 设计、预热、重复测量、方差和“不要只测一帧”。
4. nanobench、Viewer、SKP、操作计数等上游工具的用途。
5. tracing：限定场景与时长，阅读 CPU/GPU、flush、上传、编译和 readback 事件。
6. 典型问题分类：错误像素、状态泄漏、资源生命周期、后端同步、缓存抖动。
7. 综合项目的架构、验收、性能预算和复盘。

综合项目建议：实现一个小型 2D 场景/信息卡片渲染器，包含 Path 图形、图片、正确排版的文本、
颜色管理、至少一个效果、Picture 缓存、Raster 基准输出，以及一个可选 GPU 展示后端。项目需有
自动化图片验证和一份基于 trace/benchmark 的性能报告。

## 可选专题

这些专题不阻塞主干完成，只有在基础章节稳定后再展开：

- CanvasKit/WASM 与浏览器宿主环境。
- Skottie/Lottie 动画播放。
- SVG DOM、SVG 解析与渲染。
- SkMesh、顶点颜色与自定义网格效果。
- Android、iOS、HarmonyOS/OHOS 或 Flutter Engine 的平台集成。
- 视频帧、YUV/YUVA、HDR 与广色域输出。
- 深入 Raster Pipeline、Path renderer、字形 atlas 和 Skia 源码导读。

## 已确定的工程基线与待定项

已经确定：

1. **Skia 版本**：使用随 Chromium 稳定化的 `chrome/m152`，固定到提交
   `e8efd15f214a4d59b427f55f7769b6dbbb09bbcc`，不直接跟随移动分支。
2. **依赖形态**：项目脚本从源码构建 Skia；允许通过 `LEARNSKIA_SKIA_DIR` 复用处于相同
   revision 的 checkout。
3. **LearnSkia 构建系统**：Skia 本体沿用上游 GN/Ninja，章节示例使用根 CMake 工程消费
   `libskia.a`。
4. **首要平台**：主体章节完成前集中支持 macOS/Apple Silicon，之后再逐步扩展其他终端系统。
5. **首章测试基线**：程序检查关键 Raster 像素，测试脚本检查 PNG 结构、CRC 和尺寸。
6. **WSI 策略**：第 3 章加入 SDL3 + Raster 窗口 Runner，同时永久保留 headless Runner。
7. **GPU 平台 API**：桌面主线采用 SDL3 + Vulkan；macOS 通过 MoltenVK，先接 Ganesh，再以
   同一宿主比较 Graphite。

仍待确定：

1. **完整图片回归策略**：评估原始像素 hash 与带容差 golden image 工具。
2. **窗口自动化策略**：决定窗口 resize、Retina scale 和输入事件的可重复测试边界。
3. **许可与大文件**：示例字体、图片和上游参考材料的来源、许可证与仓库存储方式。

待定项应在相关章节开始实现前解决；大纲不替它们做未经验证的默认选择。
