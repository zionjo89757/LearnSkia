# 第 4 章：坐标系、变换与 Canvas 状态

[← 第 3 章：SDL3 窗口与跨平台 WSI](../03_sdl_window_wsi/chapter.md) · [章节大纲](../../../outline/README.md)

前面的图形都直接使用最终画面附近的坐标。本章开始改变观察方式：几何可以始终在自己的局部原点附近描述，再由 Canvas 的当前变换矩阵决定它最终出现在哪里、朝向什么方向以及具有怎样的比例。

完成本章后，你应该能够：

- 区分 local space 和 device space。
- 理解 Canvas 的 Current Transformation Matrix (CTM) 的职责。
- 使用 `translate()`、`scale()`、`rotate()` 和 `skew()`。
- 解释相同变换以不同顺序调用为什么产生不同结果。
- 使用 `save()`/`restore()` 和 `SkAutoCanvasRestore` 隔离 Canvas 状态。
- 使用矩形、圆角矩形和 Path 裁剪限制绘制范围。
- 理解 clip 会相交累积，并在调用时受到 CTM 影响。
- 避免 `setMatrix()` 或 `resetMatrix()` 意外抹掉 Runner 已建立的尺寸映射。

## Terminology

| Term | 中文说明 |
| --- | --- |
| local space | 几何自身使用的局部坐标空间 |
| device space | 绘制目标最终使用的设备坐标空间；Raster Surface 中通常对应像素 |
| Current Transformation Matrix (CTM) | Canvas 用来把 local space 映射到 device space 的当前矩阵 |
| identity matrix | 不改变坐标的单位矩阵 |
| translate | 改变局部原点位置的平移变换 |
| scale | 改变坐标轴单位长度的缩放变换 |
| rotate | 围绕当前原点或指定 pivot 旋转坐标系的变换 |
| skew | 改变坐标轴夹角的错切变换 |
| Canvas state | Canvas 当前保存的 CTM、clip 等状态集合 |
| clip | 限制后续绘制可以影响的区域 |

## 本章最终结果

![坐标变换、变换顺序、层级变换与裁剪的四面板画面](assets/final_result.png)

这张 `960×720` PNG 由本章 `transforms_headless` 程序生成并归档，可以与 SDL3 窗口中的动态 resize 结果对照。

本章输出一张 `960×720` 的四面板图片：

```text
左上：局部网格上的 translate、rotate、scale、skew
右上：相同操作采用不同调用顺序
左下：使用层级变换绘制机械臂
右下：Rect、RRect、Path 三种裁剪
```

可以在 SDL3 窗口中 resize 观察，也可以生成固定 PNG 做自动验证。

## 本章代码结构

本章包含完整的 scene、窗口入口和 headless 入口：

```text
04_coordinates_transforms_state/src/
  scene.h           场景尺寸、绘制与像素验证接口
  scene.cpp         本章所有变换和裁剪示例
  main.cpp          SDL3 窗口 Runner
  headless_main.cpp 固定 PNG Runner
```

[`scene.cpp`](src/scene.cpp) 只接收 `SkCanvas*`，不知道 Canvas 来自 SDL texture 还是普通 Raster Surface。两个 Runner 各自负责目标创建和生命周期，这种分工只发生在本章内部。

## Local space 与 device space

局部坐标是我们提交给 Canvas 的坐标。例如：

```cpp
canvas->drawRect({20.0F, 25.0F, 95.0F, 85.0F}, paint);
```

矩形始终在自己的 local space 中从 `(20, 25)` 延伸到 `(95, 85)`。这些数值不会因为窗口移动或 Retina scale 自动改变。

设备坐标则描述绘制目标上的实际位置。对于固定 `960×720` Raster Surface，device space 基本对应最终像素；在 SDL High-DPI 窗口中，device space 对应 streaming texture 的真实 output pixels。

Canvas 使用 CTM 把 local space 映射到 device space：

```text
局部几何坐标 ── CTM ──▶ 设备坐标 ── clip/coverage ──▶ 最终像素
```

如果 CTM 是 identity matrix，local 和 device 坐标相同。每次调用 translate、scale、rotate、skew 或 concat，都会修改后续绘制使用的 CTM。

## 为什么移动坐标系而不是修改几何？

左上面板先把 Canvas 移动到卡片内部：

```cpp
canvas->translate(70.0F, 75.0F);
draw_grid(canvas, 360.0F, 220.0F, 20.0F);
draw_axes(canvas, 350.0F, 210.0F);
```

网格和坐标轴仍从 local `(0, 0)` 开始，但 CTM 会把它们放到 device `(70, 75)` 附近。之后的所有局部图形都共享这套坐标系。

这样做比给每个点手动加上 `70` 和 `75` 更容易维护。几何表达自身形状，Canvas 变换表达它在父空间中的位置。

## translate：改变局部原点

```cpp
canvas->translate(170.0F, 65.0F);
```

translate 不会移动已经绘制的像素，也不会修改 `SkRect` 数据。它改变后续 local coordinates 到 device coordinates 的映射。

可以把它理解为：“从现在开始，把局部 `(0, 0)` 看作父坐标中的 `(170, 65)`。”层级图形常常通过连续 translate 把原点移动到父节点的连接点。

## rotate：围绕当前原点旋转

```cpp
canvas->translate(170.0F, 65.0F);
canvas->rotate(25.0F);
canvas->drawRect({-42.0F, -30.0F, 42.0F, 30.0F}, paint);
```

Skia 的正角度在当前坐标约定下顺时针旋转。这里先把原点移动到目标位置，再绘制一个以 local 原点为中心的矩形，因此矩形会围绕自身中心旋转。

如果直接对位于远处的绝对坐标矩形调用 rotate，它会绕 Canvas 当前原点转动，常常表现为图形同时旋转并远离预期位置。

Skia 也提供带 pivot 的重载：

```cpp
canvas->rotate(degrees, pivot_x, pivot_y);
```

它把围绕某个点旋转所需的平移和旋转组合起来。显式 translate 到局部原点则更适合观察层级关系。

## scale：改变单位长度

```cpp
canvas->scale(1.25F, 0.7F);
```

x 方向的一个 local unit 会映射为 1.25 倍长度，y 方向映射为 0.7 倍。非等比 scale 会改变形状比例：圆可能变成椭圆，正方形可能变成长方形。

scale 也会影响描边和后续平移所处的 local space。需要固定 device-pixel 宽度的 hairline 或 UI 边框时，必须明确自己想要的是局部宽度还是设备宽度。

## skew：让坐标轴不再垂直

```cpp
canvas->skew(0.25F, 0.0F);
```

这里随着 y 增加，x 也会向右偏移，于是矩形变成平行四边形。skew 不只是“斜一下图形”，而是改变两个坐标轴之间的关系。

左上面板的紫色图形同时经历非等比 scale 和 skew，可以与未变换的蓝色矩形进行对照。

## concat：把显式矩阵接入 CTM

便捷方法最终都在修改 CTM。当变换来自布局系统、动画系统或外部数据时，通常会得到一个 `SkMatrix`，然后使用：

```cpp
SkMatrix matrix = SkMatrix::RotateDeg(15.0F);
canvas->concat(matrix);
```

`concat()` 将新矩阵与已有 CTM 连接，而不是覆盖旧值。`translate()`、`scale()`、`rotate()` 和 `skew()` 更适合表达单个操作；`concat()` 更适合应用已经组合好的矩阵。

不要仅凭代码从上到下把操作理解成“先改完所有点再绘制”。每次调用都把一个矩阵接入现有 CTM，矩阵乘法不满足交换律，所以调用顺序必须通过明确例子验证。

## 变换顺序为什么重要？

右上面板使用两个相同圆形轨道和两种调用顺序。左侧蓝色标记：

```cpp
canvas->translate(610.0F, 180.0F);
canvas->rotate(35.0F);
canvas->translate(70.0F, 0.0F);
canvas->drawRoundRect(marker, 7.0F, 7.0F, paint);
```

右侧橙色标记：

```cpp
canvas->translate(810.0F, 180.0F);
canvas->translate(70.0F, 0.0F);
canvas->rotate(35.0F);
canvas->drawRoundRect(marker, 7.0F, 7.0F, paint);
```

左侧先改变局部方向，再沿旋转后的 x 轴移动，因此标记出现在轨道斜下方。右侧先沿未旋转的 x 轴移动，再围绕已经移动后的 local 原点旋转标记自身，因此中心仍在轨道右侧。

两段代码包含相同数值和操作，仅顺序不同，结果却不相同。调试复杂矩阵时，先把每一步拆开并画出局部原点与轴线，通常比盯着九个矩阵数值更有效。

## Canvas 状态不只有矩阵

Canvas 的可保存状态主要包括：

- 当前变换矩阵
- 当前裁剪区域

Paint 的颜色、stroke width 和 Shader 等不属于 Canvas 状态栈。`save()` 不会替你复制或恢复 Paint。

手动作用域通常写成：

```cpp
canvas->save();
canvas->translate(...);
canvas->clipRect(...);
draw_something(canvas);
canvas->restore();
```

任何提前返回都可能漏掉 restore。项目示例优先使用 RAII：

```cpp
{
    SkAutoCanvasRestore restore(canvas, true);
    canvas->translate(...);
    canvas->rotate(...);
    draw_something(canvas);
}
```

构造参数 `true` 会先调用 `save()`。对象离开作用域时恢复到进入前的 save count，即使中间函数提前返回，也不会泄漏矩阵或 clip 状态。

## 为什么每个示例都需要状态隔离？

如果左上面板的 translate 和 rotate 没有恢复，右上、左下和右下所有图形都会继承它们。结果往往不是立即崩溃，而是后续内容整体偏移或被意外裁掉，因此更难定位。

每个面板入口都使用 `SkAutoCanvasRestore`：

```cpp
void draw_transform_gallery(SkCanvas* canvas) {
    SkAutoCanvasRestore panel_restore(canvas, true);
    canvas->clipRRect(...);
    canvas->translate(70.0F, 75.0F);
    // 本面板绘制……
}
```

局部状态只在函数执行期间有效，函数返回后 Canvas 回到调用者状态。这是绘制函数可以安全组合的基础。

## 层级变换：机械臂

左下机械臂不需要计算每个关节的 device coordinates。每节手臂都在自身 local space 中沿正 x 轴绘制：

```cpp
canvas->drawRoundRect({0.0F, -14.0F, length, 14.0F}, 14.0F, 14.0F, paint);
```

父级先移动到基座并旋转第一节：

```cpp
canvas->translate(115.0F, 605.0F);
canvas->rotate(-18.0F);
draw_arm_segment(canvas, 135.0F, kBlue);
```

然后把 local 原点移动到第一节末端，再旋转第二节：

```cpp
canvas->translate(135.0F, 0.0F);
canvas->rotate(-48.0F);
draw_arm_segment(canvas, 110.0F, kTeal);
```

第三节继续继承前两级 CTM。改变第一节角度时，所有子关节都会跟着移动；改变末端角度则不会反向影响父节点。这就是常见场景树层级变换的核心。

## Clip：限制后续绘制范围

clip 是 Canvas 状态的一部分。调用：

```cpp
canvas->clipRect(rect, false);
```

之后，绘制命令只有落在当前 clip 内的部分能够影响像素。clip 不会修改几何对象本身，也不会自动绘制边框。

Canvas 初始 clip 通常覆盖完整目标。新的 intersect clip 只能让可绘制区域变小：

```text
最终 clip = 之前的 clip ∩ 新的 clip
```

要恢复更大的 clip，必须回到之前保存的 Canvas 状态；再次调用一个更大的 `clipRect()` 不能把已经裁掉的区域加回来。

## Rect、RRect 与 Path clip

右下面板从左到右展示：

```cpp
canvas->clipRect(rect, false);
canvas->clipRRect(rrect, true);
canvas->clipPath(triangle, true);
```

- Rect clip 适合轴对齐矩形区域。
- RRect clip 增加圆角边界。
- Path clip 可以表达任意轮廓，本章用三角形做预览。

每个 clip 内部绘制的蓝色矩形、橙色圆和绿色圆都远大于裁剪区域。最终只剩下落在 clip 内的部分，随后在 restore 之后单独绘制深色边框，帮助观察边界。

`doAntiAlias` 控制裁剪边缘是否使用部分覆盖。左侧 Rect 使用 `false`，圆角矩形和三角形使用 `true`。放大输出图片可以比较斜边或圆角处的像素过渡。

## Clip 也受到 CTM 影响

传给 `clipRect()`、`clipRRect()` 或 `clipPath()` 的几何首先处于当前 local space，再通过调用当时的 CTM 映射到设备空间并加入 clip。

之后继续修改 CTM，不会让已经建立的 clip 像普通几何一样跟着移动。可以把它理解成：clip 在调用时被“盖章”进当前 Canvas 状态。

因此下面两段代码通常不等价：

```cpp
canvas->translate(100, 0);
canvas->clipRect(rect);
```

```cpp
canvas->clipRect(rect);
canvas->translate(100, 0);
```

第一段裁剪区域在变换后的空间建立，第二段先固定 clip，再移动后续几何。遇到“图形明明移动了却消失”的问题时，应同时检查 clip 建立时的 CTM。

## setMatrix 与 resetMatrix 为什么要谨慎？

`concat()` 在现有 CTM 上继续组合，`setMatrix()` 则直接覆盖整个 CTM，`resetMatrix()` 把它恢复为 identity。

第 3、4 章的 SDL Runner 在调用 `draw_scene()` 之前已经设置了窗口居中与缩放：

```cpp
canvas->translate(offset_x, offset_y);
canvas->scale(fit_scale, fit_scale);
draw_scene(canvas);
```

如果 scene 内部随意调用 `resetMatrix()`，它会连 Runner 的 High-DPI/resize 映射一起清除，场景只在某些窗口尺寸下看起来正确。

组件化绘制函数通常应该通过 save/restore 和 concat 添加局部变换，而不是覆盖调用者 CTM。只有明确拥有整个 Canvas 坐标系统的边界代码，才适合使用 setMatrix/resetMatrix。

## Shader local matrix 预览

Canvas CTM 同时影响几何和多数 Shader 的 local coordinates。有时我们希望移动几何但保持 Shader 图案不动，或者只旋转渐变而不旋转矩形，这时会使用 Shader 自己的 local matrix。

可以先记住两层关系：

```text
Canvas CTM          影响几何与 Shader 的整体 local space
Shader local matrix 在 Canvas local space 内进一步改变 Shader 采样坐标
```

本章只建立区别，不提前引入渐变 API。Shader 与 local matrix 会在效果章节通过可视化实验展开。

## 构建与运行

生成并验证固定 PNG：

```bash
cmake -S . -B build
cmake --build build --target transforms_headless --parallel
./build/transforms_headless build/artifacts/transforms.png
python3 scripts/verify_png.py build/artifacts/transforms.png 960 720
```

启动 SDL3 窗口：

```bash
cmake --build build --target transforms_app --parallel
open build/transforms_app.app
```

拖动窗口边缘时，四个面板应保持完整比例。关闭窗口或按 Escape 退出。

运行全部测试：

```bash
ctest --test-dir build --output-on-failure
```

本章对应：

- `transforms_generates_png`：运行 headless Runner，并在程序内部检查背景、面板、局部矩形和机械臂基座像素。
- `transforms_png_is_valid`：验证 PNG signature、chunk CRC、必要 chunk 和 `960×720` 尺寸。

## 动手实验

### 实验 1：交换 rotate 与 translate

交换右上面板任一组中的两行调用，先预测标记中心和自身角度，再生成 PNG 验证。给 local 原点画一个小圆可以帮助分析。

### 实验 2：删除局部状态保护

临时去掉左上某个内部 `SkAutoCanvasRestore`，观察后续紫色图形或其他面板如何继承错误 CTM。实验结束后恢复保护。

### 实验 3：修改父关节

只改变机械臂第一段的旋转角度，观察三段和末端一起移动；再只改变第三段角度，确认父级不受影响。

### 实验 4：交换 clip 与 translate

在任一 clip 示例前后加入 translate，并交换调用顺序。为 clip 绘制 restore 之后的轮廓，对比“移动裁剪区域”和“在固定裁剪中移动内容”。

### 实验 5：比较抗锯齿 clip

把三角形 `clipPath(..., true)` 改为 `false`，将 PNG 放大到至少 800%，观察斜边覆盖变化。不要使用内部稳定像素断言检查边缘。

## 常见问题

### 图形绕错误的点旋转

rotate 默认围绕当前 local 原点。先 translate 到 pivot，再 rotate，再绘制以原点为中心的几何；或者使用带 pivot 参数的 rotate。

### 一次变换影响了后续所有面板

检查 save/restore 是否成对，或使用 `SkAutoCanvasRestore` 把局部状态绑定到 C++ 作用域。Paint 复制不能恢复 Canvas CTM。

### 设置更大的 clip 后内容仍然不可见

intersect clip 只能缩小当前区域。恢复之前 save 的状态，再建立新的 clip。

### 窗口 resize 后场景跑到左上角

检查 scene 是否调用了 `resetMatrix()` 或 `setMatrix()`，覆盖了 Runner 建立的 offset 与 fit scale。

### 描边宽度在 scale 后改变

stroke width 是 local-space 数值，会随 CTM 映射到设备空间。需要固定 device-pixel hairline 时可研究 width 为零的特殊语义，但不要把它与普通局部描边混为一谈。

## 本章回顾

- 几何在 local space 中描述，CTM 把它映射到 device space。
- translate、scale、rotate、skew 和 concat 都在修改后续绘制使用的 CTM。
- 矩阵乘法不满足交换律，因此调用顺序是绘制语义的一部分。
- Canvas 状态栈保存矩阵和 clip，不保存 Paint。
- `SkAutoCanvasRestore` 用 RAII 防止局部状态泄漏。
- 层级变换通过移动到父节点末端并继续旋转，自然传播到所有子节点。
- clip 通过相交累积，只能用 restore 回到更大的区域。
- clip 几何在调用时通过当前 CTM 映射，之后不会自动跟随新的 CTM。
- setMatrix/resetMatrix 会覆盖调用者状态，组件化绘制代码应谨慎使用。
- Shader local matrix 与 Canvas CTM 处在不同层次，后续效果章节会继续展开。

下一章将进入 [Path、曲线与几何运算](../05_paths_curves_geometry/chapter.md)，把当前只用于三角形 clip 的 Path 扩展为任意轮廓、Bézier 曲线、填充规则与布尔运算。

[← 第 3 章](../03_sdl_window_wsi/chapter.md) · [返回章节大纲](../../../outline/README.md)

## 延伸阅读

- [Skia Coordinate Spaces](https://skia.org/docs/user/coordinates/)：local/device space 和 Shader local matrix。
- [SkCanvas API](https://api.skia.org/classSkCanvas.html)：变换、状态栈与裁剪接口。
- [SkMatrix API](https://api.skia.org/classSkMatrix.html)：3×3 矩阵、连接和坐标映射。
- [SkPath API](https://api.skia.org/classSkPath.html)：Path clip 使用的轮廓对象。
