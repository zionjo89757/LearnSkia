# 第 2 章：Canvas、Paint 与基本图元

[← 第 1 章：环境搭建与 Hello Skia](../01_hello_skia/chapter.md) · [章节大纲](../../../outline/README.md)

第 1 章跑通了 `SkSurface → SkCanvas → SkPaint → PNG` 的最小链路，但只绘制了一个圆和一个圆角矩形。本章把注意力集中到真正的绘制接口：Canvas 接收什么命令，Paint 保存哪些样式，同一份几何为什么可以产生完全不同的结果。

完成本章后，你应该能够：

- 解释 Canvas、几何对象和 Paint 各自负责什么。
- 使用点、线、矩形、圆角矩形、圆和椭圆等基本图元。
- 在 fill 和 stroke 之间切换，并控制 stroke width。
- 区分 cap 和 join。
- 通过对照实验观察 anti-aliasing 对边缘覆盖的影响。
- 预测修改同一个 Paint 后，已经绘制的内容是否会变化。

## Terminology

| Term | 中文说明 |
| --- | --- |
| Canvas | 接收绘制命令并维护当前绘制状态的接口 |
| Paint | 描述颜色、样式与视觉效果的绘制配置 |
| primitive | 可以直接交给 Canvas 绘制的基础几何图元 |
| fill | 填满封闭几何内部区域的绘制样式 |
| stroke | 沿几何边界或线段中心线展开的描边样式 |
| stroke width | stroke 覆盖区域的宽度 |
| cap | 开放线段端点的形状规则 |
| join | 两段 stroke 相接处的形状规则 |
| anti-aliasing | 通过计算像素覆盖率减轻锯齿边缘的处理方式 |

## 本章最终结果

![基本图元、fill、stroke、cap、join 与 anti-aliasing 对照画面](assets/final_result.png)

这张 `960×720` PNG 由本章 `basic_shapes` 程序生成。四行内容依次对照基本图元、stroke、cap 与 join，以及 anti-aliasing 的差异。

本章所有代码都位于 [`src/main.cpp`](src/main.cpp)：从创建 Raster Surface、绘制场景和检查像素，到编码 PNG 与处理命令行参数，都可以在一个文件中按顺序阅读。运行后会生成一张图元与画笔样式表：

```text
第 1 行：填充的圆、矩形、圆角矩形、椭圆
第 2 行：相同图元的描边版本
第 3 行左侧：Butt、Round、Square 三种线帽，以及三种宽度的点
第 3 行右侧：Miter、Round、Bevel 三种连接方式
第 4 行：关闭与开启抗锯齿的圆和斜线
```

## 从上一章的四个对象开始

先回顾第 1 章的核心关系：

```text
SkImageInfo ──描述──▶ SkSurface ──拥有──▶ SkCanvas
                                             │
几何数据 + SkPaint ─────绘制命令──────────────┘
```

`SkSurface` 决定像素最终写到哪里，`SkCanvas` 提供绘制命令，几何参数描述画什么，`SkPaint` 描述怎样画。下面这句代码正好包含后三部分：

```cpp
canvas->drawCircle(150.0F, 120.0F, 50.0F, paint);
```

- `canvas` 是命令接收者。
- `(150, 120)` 和 `50` 描述圆心与半径。
- `paint` 描述颜色、填充或描边、抗锯齿等样式。

这种分工是 Skia Canvas API 的主线。后续即使几何变成 Path、内容变成图片、Surface 换成 GPU，仍然会反复遇到“内容 + Paint → Canvas”这个组合。

## 创建本章的 Raster 画面

本章继续使用 Raster Surface，输出尺寸扩大到 `960×720`：

```cpp
constexpr int kWidth = 960;
constexpr int kHeight = 720;

const SkImageInfo image_info = SkImageInfo::MakeN32Premul(kWidth, kHeight);
const sk_sp<SkSurface> surface = SkSurfaces::Raster(image_info);
```

我们暂时不引入窗口系统，这样可以把所有注意力放在绘制结果上。第 3 章会让同一份绘制逻辑进入持续运行的 SDL3 跨平台窗口，同时保留这里的 PNG 测试入口。

绘制内容集中在一个函数中：

```cpp
void draw_scene(SkCanvas* canvas) {
    canvas->clear(kBackground);
    // 绘制四个面板和各组对照内容……
}
```

当前函数只需要 Canvas，因为画面使用固定参考尺寸。第 3 章的窗口 Runner 会在调用它之前把动态窗口尺寸映射到这套参考坐标，本章不提前展开平台代码。

## 清空 Canvas：clear、drawColor 与 drawPaint

本章从下面这句开始：

```cpp
canvas->clear(kBackground);
```

三种 API 都能覆盖一片区域，但表达的意图不同：

| API | 适合表达什么 |
| --- | --- |
| `clear(color)` | 用一个明确颜色清理当前目标，不需要 Paint |
| `drawColor(color, mode)` | 用颜色和指定混合模式覆盖当前裁剪区域 |
| `drawPaint(paint)` | 用完整 Paint 覆盖当前裁剪区域，可以使用 Shader、Filter 等效果 |

在默认裁剪覆盖整个 Surface 的情况下，`clear()` 会让整张图片得到确定的初始颜色。不要依赖新分配像素恰好为零种值。

本章的白色卡片则使用普通几何绘制：

```cpp
void draw_panel(SkCanvas* canvas, const SkRect& bounds) {
    SkPaint panel_paint;
    panel_paint.setAntiAlias(true);
    panel_paint.setColor(kPanel);
    canvas->drawRoundRect(bounds, 20.0F, 20.0F, panel_paint);
}
```

这里需要圆角矩形的几何边界和圆角半径，所以 `drawRoundRect()` 比 `drawPaint()` 更准确地表达意图。

## 基本图元

Skia 为常用几何提供了直接绘制函数。简单图形不必先转换成 Path，这能减少对象构造，也能让后端识别并优化特定图元。

### 点和线

```cpp
canvas->drawPoint(x, y, paint);
canvas->drawLine(x0, y0, x1, y1, paint);
```

点只有一个位置，线由两个端点确定。它们没有可以填充的内部区域，因此主要受颜色、描边宽度、线帽和抗锯齿影响。

示例在第三行中央绘制了三个紫色圆点：

```cpp
paint.setStrokeCap(SkPaint::kRound_Cap);

paint.setStrokeWidth(10.0F);
canvas->drawPoint(425.0F, 440.0F, paint);

paint.setStrokeWidth(18.0F);
canvas->drawPoint(425.0F, 475.0F, paint);

paint.setStrokeWidth(26.0F);
canvas->drawPoint(425.0F, 510.0F, paint);
```

三个点的位置 x 相同，差别来自描边宽度。圆形线帽让每个点显示为圆；这也说明 Paint 的 cap 不只影响 `drawLine()` 的端点。

当描边宽度增大时，线不再是数学上没有面积的线段，而会覆盖端点两侧的一片像素区域。线帽决定覆盖区域如何越过或结束于端点。

### 矩形

```cpp
canvas->drawRect({280.0F, 70.0F, 400.0F, 170.0F}, paint);
```

花括号中的四个值按 `left, top, right, bottom` 排列。它们描述的是四条边的位置，不是 `x, y, width, height`。

因此，这个矩形的宽度是 `400 - 280 = 120`，高度是 `170 - 70 = 100`。把 right 或 bottom 误当成尺寸，是初学 Skia 几何时非常常见的错误。

### 圆角矩形

```cpp
canvas->drawRoundRect(
    {500.0F, 70.0F, 650.0F, 170.0F},
    24.0F,
    24.0F,
    paint
);
```

后两个数值分别是水平和垂直圆角半径。二者相等时得到常见的圆形转角，不相等时得到椭圆形转角。

Skia 还提供 `SkRRect`，它可以表达每个角不同的半径。我们会在需要更复杂几何数据时再使用它。

### 圆与椭圆

```cpp
canvas->drawCircle(150.0F, 120.0F, 50.0F, paint);
canvas->drawOval({730.0F, 75.0F, 890.0F, 165.0F}, paint);
```

圆通过圆心和半径描述。椭圆则内接于一个矩形：矩形越宽，椭圆越扁；矩形宽高相等时，结果就是圆。

## SkScalar 与浮点坐标

Skia 几何大量使用 `SkScalar`。在当前构建中，它对应单精度浮点数，因此示例显式使用 `150.0F` 这样的字面量。

浮点坐标不是“自动选择最近的像素”。绘制一个圆时，真实边界通常穿过像素内部，Skia 需要决定每个像素被图形覆盖了多少。抗锯齿会利用这种覆盖率生成平滑边缘。

暂时可以把未变换的 Raster Canvas 理解为：左上角是 `(0, 0)`，x 向右增加，y 向下增加。但不要把局部坐标永远等同于物理像素；第 4 章引入 Canvas 变换和 Retina scale 后，这个区别会变得重要。

## Paint 的默认填充样式

第一行图元使用同一个 Paint：

```cpp
SkPaint paint;
paint.setAntiAlias(true);

paint.setColor(kBlue);
canvas->drawCircle(150.0F, 120.0F, 50.0F, paint);

paint.setColor(kOrange);
canvas->drawRect({280.0F, 70.0F, 400.0F, 170.0F}, paint);
```

新建 Paint 的默认 style 是 `kFill_Style`，所以圆和矩形内部都会被颜色覆盖。本章仍然显式设置抗锯齿和颜色，不依赖那些容易被忘记的默认状态。

注意调用顺序：蓝色圆先被绘制，随后我们把 Paint 改成橙色再绘制矩形。修改 Paint 不会改变已经落入 Surface 的圆。Canvas 从调用方视角是即时模式 API，而 Paint 是每次 draw 调用读取的参数。

## 从填充切换到描边

第二行使用相同类型的几何，但改变 Paint：

```cpp
SkPaint paint;
paint.setAntiAlias(true);
paint.setStyle(SkPaint::kStroke_Style);
paint.setStrokeWidth(12.0F);
```

`kStroke_Style` 只绘制轮廓，`setStrokeWidth(12)` 把轮廓宽度设置为 12 个局部坐标单位。描边通常以几何边界为中心展开：一部分覆盖边界内侧，另一部分覆盖外侧。

这解释了测试中的一个看似奇怪的断言：

```cpp
pixels.getColor(150, 300) == kPanel
```

`(150, 300)` 是第二行蓝色圆的圆心。因为圆只有描边，圆心仍然显示白色卡片背景。如果这里变成蓝色，说明结果不再是单纯描边。

`SkPaint` 还支持 `kStrokeAndFill_Style`，它会同时覆盖内部和轮廓。基础绘制通常优先选择明确的 fill 或 stroke，让结果和边界更容易推理。

## 线帽：一条线如何结束

第三行左侧用两条灰色竖线标出相同的几何端点，再绘制三条宽度为 18 的水平线：

```cpp
paint.setStrokeWidth(18.0F);

paint.setStrokeCap(SkPaint::kButt_Cap);
canvas->drawLine(100.0F, 440.0F, 350.0F, 440.0F, paint);

paint.setStrokeCap(SkPaint::kRound_Cap);
canvas->drawLine(100.0F, 475.0F, 350.0F, 475.0F, paint);

paint.setStrokeCap(SkPaint::kSquare_Cap);
canvas->drawLine(100.0F, 510.0F, 350.0F, 510.0F, paint);
```

从上到下观察：

- `kButt_Cap`：覆盖在端点处直接结束。
- `kRound_Cap`：用半圆延伸过端点。
- `kSquare_Cap`：用半个描边宽度的方形区域延伸过端点。

后两条线看起来比第一条更长，但它们传给 `drawLine()` 的几何端点完全相同。变化来自 Paint，而不是线段数据。

## 连接方式：两段线如何相遇

第三行右侧展示三条 V 形折线。折线暂时通过 `SkPathBuilder` 创建：

```cpp
const SkPath path = SkPathBuilder()
                            .moveTo(center_x - 50.0F, 515.0F)
                            .lineTo(center_x, 425.0F)
                            .lineTo(center_x + 50.0F, 515.0F)
                            .detach();
```

现在只需把 Path 理解成连接起来的线段；曲线、轮廓和填充规则会在第 5 章完整展开。

```cpp
paint.setStyle(SkPaint::kStroke_Style);
paint.setStrokeWidth(20.0F);
paint.setStrokeJoin(join);
canvas->drawPath(path, paint);
```

三个 V 形从左到右分别使用：

- `kMiter_Join`：沿两条边延伸，形成尖角；尖角还受 miter limit 限制。
- `kRound_Join`：用圆弧连接外侧边缘。
- `kBevel_Join`：切掉尖角，用一条直边连接。

线帽处理开放轮廓的端点，连接方式处理相邻线段的拐角。它们解决的是不同位置的问题。

## 抗锯齿对照

最后一行左右两组使用相同颜色、尺寸和半像素坐标，只改变抗锯齿开关：

```cpp
paint.setAntiAlias(false);
canvas->drawCircle(310.5F, 625.5F, 54.0F, paint);

paint.setAntiAlias(true);
canvas->drawCircle(650.5F, 625.5F, 54.0F, paint);
```

关闭抗锯齿时，边缘像素更接近“覆盖或不覆盖”的离散选择，放大后容易看到阶梯。开启后，边缘像素会根据覆盖率得到中间颜色，看起来更加平滑。

抗锯齿没有增加图片分辨率，也不会改变圆的数学半径。它改变的是边界附近像素如何表达部分覆盖。不同后端可能使用不同实现，因此精确边缘像素不适合被随意写成跨平台的固定断言。

本章的自动测试只检查远离边缘的稳定像素，视觉上的抗锯齿差异则通过输出图片观察。后续建立 golden image 时，再为边缘误差设计明确容差。

## 为什么把画面分成多个函数？

`draw_scene()` 没有堆成一个很长的函数，而是按一个视觉问题拆开：

```cpp
draw_filled_primitives(canvas);
draw_stroked_primitives(canvas);
draw_line_caps(canvas);
draw_points(canvas);
draw_line_joins(canvas);
draw_antialias_comparison(canvas);
```

这些函数不是为了建立通用 UI 框架，而是让源码结构与图片的四个区域一一对应。读者看到某个现象时，可以直接定位相关代码。

本章刻意保留一个完整 `main.cpp`，不依赖其他章节源码。虽然绘制函数已经按视觉问题拆开，它们仍与 Surface 创建、像素验证和 PNG 编码放在同一文件中，读者可以从程序入口追踪完整执行路径。

第 3 章需要同时讲场景和 SDL 窗口宿主，因此会在自己的目录中复制本章场景，并拆成 `scene.h`、`scene.cpp`、`main.cpp`。这点重复是有意的：每章代码保持独立，比跨章节链接一份“共享答案”更方便阅读、修改和回退。

## 构建与运行

如果还没有完成第 1 章，从仓库根目录执行完整引导：

```bash
./scripts/bootstrap_macos.sh
```

已有构建环境时，只需：

```bash
cmake -S . -B build
cmake --build build --parallel
./build/basic_shapes build/artifacts/basic_shapes.png
```

运行全部测试：

```bash
ctest --test-dir build --output-on-failure
```

本章对应两个测试：

- `basic_shapes_generates_png`：运行程序，程序内部检查背景、填充图元、描边圆心和线段中心等关键像素。
- `basic_shapes_png_is_valid`：验证 PNG 签名、chunk CRC、必要 chunk 和 `960×720` 尺寸。

输出文件位于：

```text
build/artifacts/basic_shapes.png
```

## 动手实验

### 实验 1：在 fill 与 stroke 之间切换

把 `draw_stroked_primitives()` 中的 style 改回 `kFill_Style`，但保留 `setStrokeWidth(12)`。运行前先预测线宽是否会影响填充图元，再用输出验证。不要忘记恢复代码，否则描边圆心的像素测试会按预期失败。

### 实验 2：改变描边宽度

依次尝试 `1.0F`、`6.0F`、`24.0F`。观察描边相对几何边界向内和向外扩展的效果，以及圆角矩形内部空间怎样变化。

### 实验 3：交换线帽

保持三条线的端点不变，只交换它们的 Cap。用灰色端点参考线判断每种样式是否延伸过端点。

### 实验 4：放大抗锯齿边缘

用图片查看工具把最后一行放大到至少 800%。分别观察圆弧和斜线，找出完全由图形色覆盖、完全由背景覆盖以及两者混合的像素。

### 实验 5：验证即时模式

绘制蓝色圆后立刻把 Paint 改成红色，但不再次绘制圆。预测旧圆是否变化。然后增加第二次 `drawCircle()` 调用，验证 Paint 只在 draw 调用发生时被读取。

## 常见问题

### 所有图元都是黑色

检查每次 draw 之前是否设置了 Paint 颜色。新 Paint 有默认颜色，但示例不应该依赖它表达设计意图。

### 描边图元看起来被裁掉

描边会以几何边界为中心向两侧扩展。如果几何边界紧贴 Surface 或 clip 边缘，向外的一半可能不可见。给图元留出至少半个描边宽度的空间。

### 修改 stroke width 没有效果

确认 Paint 的 style 是 `kStroke_Style` 或 `kStrokeAndFill_Style`。单纯的 `kFill_Style` 不使用描边宽度来扩展内部填充。

### Round Cap 看起来比 Butt Cap 更长

这是预期行为。Round 和 Square Cap 都会延伸过几何端点约半个描边宽度；Butt Cap 在端点处结束。

### 抗锯齿差异不明显

不要只在适应窗口大小的缩略图中观察。按实际像素放大最后一行，并优先看圆弧与斜线边缘。

## 本章回顾

- Canvas 接收绘制命令，但颜色、描边和抗锯齿等样式来自 Paint。
- 圆、矩形、圆角矩形和椭圆可以直接绘制，不必先构造 Path。
- `SkRect` 的四个值是 left、top、right、bottom，而不是位置加尺寸。
- fill 覆盖内部，stroke 围绕几何边界展开。
- Cap 决定开放端点的形状，Join 决定相邻线段拐角的形状。
- 抗锯齿用中间覆盖值平滑边缘，不会提高图像分辨率。
- 修改 Paint 不会追溯改变已经绘制的像素。
- 稳定像素适合精确断言，抗锯齿边缘需要视觉检查或带容差的图片比较。

[下一章](../03_sdl_window_wsi/chapter.md)将通过 SDL3 接入跨平台窗口系统。我们会把本章的绘制函数同时交给 headless Raster Runner 和 SDL3 窗口 Runner，在保留自动测试的同时，让示例成为可以 resize、重绘和交互的持续运行程序。

[← 第 1 章](../01_hello_skia/chapter.md) · [返回章节大纲](../../../outline/README.md)

## 延伸阅读

- [SkCanvas Overview](https://skia.org/docs/user/api/skcanvas_overview/)：Canvas 状态和绘制命令的官方概览。
- [SkPaint Overview](https://skia.org/docs/user/api/skpaint_overview/)：Paint 样式与效果节点的官方介绍。
- [SkCanvas API](https://api.skia.org/classSkCanvas.html)：基本图元绘制函数参考。
- [SkPaint API](https://api.skia.org/classSkPaint.html)：Style、StrokeWidth、Cap、Join 和 AntiAlias 参考。
