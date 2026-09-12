# 第 5 章：Path、曲线与几何运算

[← 第 4 章：坐标系、变换与 Canvas 状态](../04_coordinates_transforms_state/chapter.md) · [章节大纲](../../../outline/README.md)

矩形、圆和椭圆都有专用绘制函数，但真实图形经常由不规则轮廓、曲线、孔洞或多个区域组合而成。`SkPath` 用一串有顺序的轮廓命令描述这类几何，是 Skia 中连接矢量形状、裁剪、描边、测量和布尔运算的核心对象。

完成本章后，你应该能够：

- 使用 `moveTo`、`lineTo`、`quadTo`、`conicTo`、`cubicTo`、`arcTo` 和 `close` 构造 Path。
- 区分 Path、contour、verb、控制点和端点。
- 解释 winding 与 even-odd fill rule 如何决定孔洞。
- 理解 stroke 如何沿 Path 中心线展开，以及 PathEffect 何时生效。
- 使用 `SkPathMeasure` 获取轮廓长度并按距离采样位置。
- 使用 PathOps 计算 union、intersect、difference 和 XOR。
- 区分几何正确、栅格化质量和视觉近似。

## Terminology

| Term | 中文说明 |
| --- | --- |
| Path | 由一个或多个 contour 及其有序命令组成的矢量几何 |
| contour | Path 中一段连续且彼此相连的轮廓 |
| verb | 构造 Path 的命令类型，例如 move、line、quad、conic、cubic 和 close |
| quadratic Bézier | 由起点、一个控制点和终点定义的二次 Bézier 曲线 |
| conic | 带 weight 的有理二次曲线，可表达圆锥曲线的一部分 |
| cubic Bézier | 由起点、两个控制点和终点定义的三次 Bézier 曲线 |
| fill rule | 多个 contour 重叠时判断哪些区域属于内部的规则 |
| winding | 根据有向边穿越次数判断内部区域的 fill rule |
| even-odd | 根据穿越次数奇偶性判断内部区域的 fill rule |
| PathEffect | 在绘制 stroke 前改变路径表现形式的效果 |
| PathMeasure | 按 contour 长度查询位置和 tangent 的测量工具 |
| PathOps | 对 Path 执行 union、intersect、difference、XOR 等布尔运算的能力 |

## 本章最终结果

![Path 曲线、fill rule、路径测量与 PathOps 的四面板画面](assets/final_result.png)

这张 `960×720` PNG 由本章 `paths_headless` 程序生成并归档。四个面板分别对应曲线构造、fill rule、PathMeasure 与 PathOps。

本章画面包含四个面板：

```text
左上：quadratic、conic、cubic 与 arc，以及控制线
右上：winding 与 even-odd 对同向双轮廓的不同填充
左下：虚线路径与按真实路径长度等距采样
右下：union、intersect、difference、XOR
```

## 独立章节结构

```text
05_paths_curves_geometry/src/
  scene.h
  scene.cpp
  main.cpp
  headless_main.cpp
```

`scene.cpp` 只实现 Path 画面，SDL Runner 负责窗口，headless Runner 负责 PNG、关键像素和自动测试。

## Path 是一串有顺序的命令

`SkPathBuilder` 用命令逐步构造不可变 `SkPath`：

```cpp
const SkPath path = SkPathBuilder()
        .moveTo(75.0F, 110.0F)
        .quadTo(175.0F, 45.0F, 275.0F, 110.0F)
        .detach();
```

`moveTo` 开始新的 contour，但不会产生可见线段；`quadTo` 从当前点生成一条 quadratic Bézier；`detach()` 取出构造结果并让 builder 回到可继续使用的状态。

Path 自身只保存几何。它没有颜色、stroke width 或抗锯齿属性，这些仍由传给 `drawPath()` 的 `SkPaint` 决定。

## Contour、verb 与 close

一个 Path 可以包含多个互不连接的 contour。再次调用 `moveTo` 会开始新 contour，因此外轮廓和孔洞可以存在于同一个 Path 中。

构造命令通常称为 verb：move、line、quad、conic、cubic、close 等。点数组只有结合 verb 顺序才能被正确解释。

`close()` 用直线把当前 contour 的最后一点连接回起点，并标记它为闭合。填充开放 contour 时，栅格器会在计算区域时隐式考虑闭合边，但 stroke 是否有开放端点、PathMeasure 是否报告 closed，仍受显式 close 影响。

不要为了“看起来已经闭合”而省略 close。几何拓扑、cap 行为和后续运算可能因此不同。

## Line 与 quadratic Bézier

`lineTo(end)` 从当前点直达端点。二次 Bézier 多一个控制点：

```cpp
builder.quadTo(control, end);
```

曲线从 start 出发并到达 end，通常不会穿过 control。控制点决定曲线在起点离开的方向和接近终点的方向。左上蓝色曲线旁的灰线连接 start–control–end，帮助观察这层关系。

二次曲线可以写为：

```text
B(t) = (1-t)²P₀ + 2(1-t)tP₁ + t²P₂,  0 ≤ t ≤ 1
```

这里 `P₀` 是当前点，`P₁` 是控制点，`P₂` 是终点。参数 t 不是沿曲线的物理距离，所以相同 t 间隔通常不会产生视觉上的等距点。

## Conic：带权二次曲线

```cpp
builder.conicTo(control, end, 0.55F);
```

Conic 在二次曲线基础上增加 weight。不同 weight 会改变曲线被控制点吸引的程度；适当权重还能精确表达圆锥曲线的一部分。Skia 的圆和 arc 内部也可能用 rational conic 表示。

当 weight 为 1 时，它与普通 quadratic 形式一致；极端或非法权重可能被退化或转换，编码时应检查输入范围。

## Cubic Bézier

```cpp
builder.cubicTo(control_a, control_b, end);
```

三次 Bézier 有两个控制点。第一个主要影响起点切线，第二个主要影响终点切线，因此能够表达 S 形和更复杂的曲率变化。

左上紫色曲线的灰色控制折线依次连接 start、control A、control B、end。曲线只保证通过 start 和 end，不保证通过两个控制点。

三次曲线表达式为：

```text
B(t) = (1-t)³P₀ + 3(1-t)²tP₁ + 3(1-t)t²P₂ + t³P₃
```

## Arc

```cpp
const SkPath arc = SkPathBuilder()
        .arcTo(oval, -90.0F, 270.0F, true)
        .detach();
```

这个重载沿 oval 从起始角绘制指定 sweep angle。`forceMoveTo=true` 会从新的 contour 开始，而不是从当前点连接一条额外直线。

SkPathBuilder 还提供切线圆角和 SVG elliptical arc 形式的 `arcTo`。这些重载解决的问题不同，不能只凭函数名猜测参数语义。

## Fill rule 决定什么是“内部”

一个 Path 可以让同一位置被多个 contour 包围。栅格器需要 fill rule 决定该像素是否属于内部。

右上两个 Path 都由同方向的外圆和内圆组成：

```cpp
SkPathBuilder()
    .setFillType(fill_type)
    .addCircle(cx, cy, 92.0F, SkPathDirection::kCW)
    .addCircle(cx, cy, 43.0F, SkPathDirection::kCW)
    .detach();
```

左侧使用 winding。穿过两个同向 contour 时 winding count 不为零，所以内圆仍被填充；深色内圈只是调试轮廓，不是孔洞。

右侧使用 even-odd。射线穿过奇数次为内部、偶数次为外部，因此内圆形成透明孔洞。它不依赖 contour 方向。

如果希望 winding 产生孔洞，内外 contour 通常应使用相反方向。导入 SVG、字体或用户编辑路径时，contour 方向与 fill type 必须一起检查。

## Stroke 是从中心线扩展出的区域

Path 不会预先保存“描边后的轮廓”。调用 `drawPath(path, strokePaint)` 时，Skia 根据 stroke width、cap、join 和 miter limit 计算覆盖区域。

同一个 Path 可以先用宽紫色 stroke 绘制，再用橙色 dash overlay：

```cpp
constexpr std::array<SkScalar, 2> intervals = {18.0F, 12.0F};
paint.setStyle(SkPaint::kStroke_Style);
paint.setPathEffect(SkDashPathEffect::Make(intervals, 0.0F));
canvas->drawPath(path, paint);
```

intervals 按 on、off、on、off 交替，数量必须为偶数。phase 控制虚线从周期中的哪个位置开始。PathEffect 只在 stroke 路径中有意义，fill 不会因为设置 dash 自动变成虚线区域。

## PathMeasure：t 与距离不是一回事

如果直接令 cubic 参数 t 取 `0, 1/8, 2/8...`，点通常不会等距。`SkPathMeasure` 对 contour 建立近似长度模型，使调用方可以按距离查询：

```cpp
SkPathMeasure measure(path, false);
const SkScalar length = measure.getLength();

for (int i = 0; i <= 8; ++i) {
    SkPoint position;
    SkVector tangent;
    if (measure.getPosTan(length * i / 8.0F, &position, &tangent)) {
        canvas->drawCircle(position, 6.0F, markerPaint);
    }
}
```

左下绿色点按测得长度等距分布。`getPosTan` 同时返回位置和切线，后续可以让箭头、文字或粒子沿路径方向摆放。

PathMeasure 一次处理一个 contour；有多个 contour 时，使用 `nextContour()` 继续。测量结果是针对栅格与几何应用的数值近似，不应当成符号数学的精确弧长证明。

`getSegment()` 还可以把一段距离范围提取到新的 builder。本章把前半段提取后用蓝色细线覆盖，演示进度动画、路径裁剪或逐步绘制路径的基础：

```cpp
SkPathBuilder segment_builder;
if (measure.getSegment(0.0F, length * 0.5F, &segment_builder, true)) {
    canvas->drawPath(segment_builder.detach(), segment_paint);
}
```

## PathOps：对封闭区域做集合运算

PathOps 处理的是两个填充区域，而不是简单拼接 verb 数组。本章使用一个圆和一个由 `lineTo()`/`close()` 构造的菱形作为输入：

```cpp
const SkPath diamond = SkPathBuilder()
        .moveTo(top)
        .lineTo(right)
        .lineTo(bottom)
        .lineTo(left)
        .close()
        .detach();
```

然后执行区域运算：

```cpp
const std::optional<SkPath> result = Op(left, right, operation);
if (result) {
    canvas->drawPath(*result, paint);
}
```

右下四个结果按阅读顺序是：

- Union：属于任一输入的区域。
- Intersect：同时属于两个输入的区域。
- Difference：属于第一个输入但不属于第二个输入的区域。
- XOR：只属于其中一个输入、不属于重叠部分的区域。

Difference 不满足交换律，`A - B` 与 `B - A` 结果不同。Union、intersect 和 XOR 在区域意义上可交换，但输入路径方向、退化边和数值精度仍可能影响计算是否成功。

M152 的 `Op()` 返回 `std::optional<SkPath>`。失败时必须保留错误路径或停止该结果绘制，不能假装空 Path 就是正确答案。

## 为什么 PathOps 是独立链接组件？

`SkPathOps.h` 是公开头文件，但固定 Skia 构建中的 GN `pathops` 是独立 source set，不包含在当前最小 `libskia.a` 中。根 CMake 因此从固定 revision 的 `src/pathops/*.cpp` 构建 `learnskia_pathops` 静态库，并使用与 Skia 一致的实现宏、无异常和无 RTTI 配置。

这不是失败时复制算法的 workaround，而是明确表达上游组件边界。只有第 5 章及以后实际使用 PathOps 的 target 才链接它。

## Bounds、精度与抗锯齿

`path.getBounds()` 返回控制点相关的保守 bounds，`computeTightBounds()` 尝试计算更紧的几何范围。bounds 适合粗略裁剪和布局提示，不等于 stroke、PathEffect、MaskFilter 之后的最终像素范围。

Skia 会把曲线转换为 Raster 或 GPU 后端可以覆盖像素的形式。抗锯齿决定边界像素的 coverage，但不会改变 Path 的数学控制点。

“看起来平滑”不等于几何完全精确；“控制点精确”也不保证经过缩放、stroke 和采样后的像素在所有后端逐位一致。测试应把稳定内部像素与允许容差的边界像素分开。

## 构建与运行

生成 PNG：

```bash
cmake -S . -B build
cmake --build build --target paths_headless --parallel
./build/paths_headless build/artifacts/paths.png
python3 scripts/verify_png.py build/artifacts/paths.png 960 720
```

启动窗口：

```bash
cmake --build build --target paths_app --parallel
open build/paths_app.app
```

运行全部测试：

```bash
ctest --test-dir build --output-on-failure
```

本章测试会验证 PNG 容器、尺寸，以及 winding 实心中心、even-odd 孔洞中心、PathOps union 中心等稳定像素。曲线边缘和控制线通过视觉判定验证。

## 动手实验

### 实验 1：改变 conic weight

依次尝试 `0.25F`、`1.0F` 和 `2.0F`，观察绿色 conic 与控制点的关系。记录 weight 为 1 时它与 quadratic 的对应性。

### 实验 2：反转内 contour

把 winding 示例内圆方向改为 counter-clockwise，预测中心像素，再运行 headless test。修改断言前先确认这是预期教学变化。

### 实验 3：改变 dash phase

保持 intervals 不变，只调整 phase。观察虚线周期沿曲线移动，但底层 Path 和绿色测量点保持不变。

### 实验 4：沿切线放置短线

使用 `getPosTan()` 返回的 tangent，在每个绿色采样点画一条短方向线。先归一化 tangent，再决定可视长度。

### 实验 5：交换 difference 输入

把 `Op(left, right, kDifference_SkPathOp)` 的两个输入交换，验证保留区域移动到另一侧。

## 常见问题

### 第一条线从 `(0, 0)` 开始

在新 contour 开始时显式调用 `moveTo()`。直接 `lineTo()` 会使用 builder 定义的隐式起点行为，通常不是想要的形状。

### 孔洞没有出现

同时检查 fill type 和 contour direction。Even-odd 看交叉次数奇偶，winding 看有符号绕行次数。

### 虚线没有效果

确认 Paint 使用 stroke style、interval 数量为偶数且所有长度有效。PathEffect 不会把普通 fill 自动改成虚线。

### 等参数采样点不等距

Bézier 参数 t 不是弧长。使用 PathMeasure 按 distance 查询，不要把 t 的线性变化当成匀速移动。

### PathOps 链接失败

确认 target 链接 `learnskia_pathops`，并且它与 `libskia.a` 来自同一个固定 revision。不要混用不同版本的内部 pathops 源码和公开头文件。

## 本章回顾

- Path 由有顺序的 verb、点和一个或多个 contour 组成。
- moveTo 开始 contour，close 明确闭合拓扑。
- Quadratic 有一个控制点，conic 增加 weight，cubic 有两个控制点。
- Arc 有多种重载，必须根据具体参数模型选择。
- Fill rule 与 contour direction 一起决定内部和孔洞。
- Stroke 与 PathEffect 在绘制时从 Path 计算覆盖区域，不会修改原 Path。
- PathMeasure 按近似弧长查询 position/tangent，并可遍历多个 contour。
- PathOps 对封闭区域执行集合运算，失败通过 optional 显式返回。
- Bounds、几何精度和最终抗锯齿像素属于不同层次。

下一章将进入像素内存与图像对象，区分 `SkImageInfo`、`SkPixmap`、`SkBitmap`、`SkImage` 与 `SkSurface` 的描述、视图、所有权和可变性。

[← 第 4 章](../04_coordinates_transforms_state/chapter.md) · [返回章节大纲](../../../outline/README.md)

## 延伸阅读

- [SkPath Overview](https://skia.org/docs/user/api/skpath_overview/)：Path、contour 与 fill type 概览。
- [SkPath API](https://api.skia.org/classSkPath.html)：不可变 Path 的查询接口。
- [SkPathBuilder API](https://api.skia.org/classSkPathBuilder.html)：Path 构造接口。
- [SkPathMeasure API](https://api.skia.org/classSkPathMeasure.html)：长度、位置、切线和 segment。
- [Skia PathOps Presentation](https://skia.org/docs/dev/present/pathops/)：布尔运算的设计背景。
