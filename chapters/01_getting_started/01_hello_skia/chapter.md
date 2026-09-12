# 第 1 章：环境搭建与 Hello Skia

[← 第 0 章：什么是 Skia](../../00_introduction/00_what_is_skia/chapter.md) · [章节大纲](../../../outline/README.md)

到目前为止，我们已经知道这个项目要学习 Skia，但还没有真正让它画出任何东西。现在就来完成第一条绘制链路：创建一块内存中的画布，画一个圆和一个圆角矩形，最后把结果保存成 PNG 图片。

如果一切正常，你会得到这样一张 `640×360` 的图片：暖白色背景上，左边是蓝色圆形，右边是橙色圆角矩形。

本章结束后，你不仅能运行第一个 Skia 程序，还应该能够回答下面三个问题：

- Skia 把图形画到哪里？
- 谁接收 `drawCircle` 这样的绘制命令？
- 内存中的像素如何变成磁盘上的 PNG 文件？

完整源码位于 [`src/main.cpp`](src/main.cpp)。建议先顺着文章自己敲出关键代码，遇到问题时再对照完整文件。

## Terminology

| Term | 中文说明 |
| --- | --- |
| context | 图形 API 执行命令时依赖的状态与资源环境；本章不需要创建 GPU context |
| Raster backend | 由 CPU 直接向内存像素绘制的 Skia backend |
| milestone branch | Chromium/Skia 围绕某个里程碑维护的版本分支 |
| `SkImageInfo` | 描述像素尺寸、颜色格式和透明度格式，但不持有像素内存 |
| `SkSurface` | Skia 的 drawing destination，拥有或关联实际绘制目标 |
| `SkCanvas` | Skia 的 drawing context，接收绘制命令并维护绘制状态 |
| `SkPaint` | 描述颜色、填充、描边及其他绘制属性的对象 |
| premultiplied alpha | RGB 分量预先乘以 Alpha 的像素表示方式 |
| immediate-mode | 调用方发出绘制命令时就把命令提交给当前目标的 API 使用方式 |
| readback | 把 GPU 等不可直接访问的资源内容复制回 CPU 可见内存的操作 |

## 本章最终结果

![暖白色背景上的蓝色圆形和橙色圆角矩形](assets/final_result.png)

图中的 `640×360` PNG 由本章 `hello_skia` 程序生成，并作为本章最终结果归档。后文的构建与验证步骤会重新生成同样的画面。

## 开始之前

第一阶段章节暂时只支持 Apple Silicon Mac，需要准备：

- macOS 与 Xcode Command Line Tools
- Python 3
- CMake 3.20 或更新版本
- Ninja
- 可以访问 Skia、Chromium 和 Google Storage 官方地址的网络
- 至少 2 GB 可用磁盘空间

可以先检查工具是否存在：

```bash
uname -m
clang++ --version
python3 --version
cmake --version
ninja --version
```

`uname -m` 当前应输出 `arm64`。工具的补丁版本不必与作者机器完全一致，只要满足上述条件并能通过本章构建即可。

## 为什么先从 Raster 输出开始？

Skia 可以向内存、GPU、PDF、Picture 等多种目标发送相似的 Canvas 绘制命令，但它不会替应用创建平台窗口，也不会替应用创建 OpenGL、Metal 或 Vulkan 设备。本章的核心目标是先跑通一条最小绘制链路，因此暂时排除窗口系统与 GPU context 的额外变量。

因此，我们先选择最简单的 Raster backend：

```text
C++ 绘制代码
    │
    ▼
SkCanvas ──绘制命令──▶ SkSurface ──拥有──▶ CPU 像素内存
                                         │
                                         ▼
                                     PNG 文件
```

它有几个适合本章的优点：

- 不依赖窗口系统或显卡驱动。
- 程序执行一次就结束，控制流非常清楚。
- 输出图片可以保存、比较并自动测试。
- 以后换成 GPU Surface 时，大部分 Canvas 绘制代码仍然可以复用。

这里的 `hello_skia.png`，就相当于我们确认“渲染环境已经工作”的第一扇窗口。

## 项目使用哪个 Skia 版本？

Skia 不以常见的语义化版本号发布稳定 C++ SDK。官方提供随 Chromium 一起经过稳定流程的 milestone branch。项目当前选择 `chrome/m152`，并进一步固定到精确提交：

```text
e8efd15f214a4d59b427f55f7769b6dbbb09bbcc
```

分支仍可能接受修复，而提交 SHA 不会移动。固定 SHA 能保证今天和以后阅读章节时使用同一份头文件、源码和构建参数。版本来源统一记录在 [`config/skia-version.env`](../../../config/skia-version.env)；示例代码中不要写入本机绝对路径。

## 一次完成环境搭建

从仓库根目录执行：

```bash
./scripts/bootstrap_macos.sh
```

首次执行会完成五件事：

1. 下载固定 revision 的 Skia 源码到 `third_party/skia/`。
2. 只同步当前 Raster + PNG 示例需要的 libpng 和 zlib。
3. 使用 Skia 官方 GN 配置构建，再由 Ninja 编译 `libskia.a`。
4. 使用 LearnSkia 的 CMake 工程编译 `hello_skia`。
5. 通过 CTest 运行程序并验证生成的 PNG。

这里同时出现了两套构建工具，它们的职责并不冲突：

| 工具 | 本项目中的职责 |
| --- | --- |
| GN | 按固定参数配置 Skia 本体 |
| Ninja | 执行 GN 生成的 Skia 编译任务 |
| CMake | 组织 LearnSkia 的章节示例 |
| CTest | 运行示例与结果验证 |

我们尊重上游的 GN 构建方式，同时让每个章节示例保持熟悉、清晰的 CMake 入口。构建产物和下载的 Skia checkout 都已被 Git 忽略，不会混入项目源码。

成功时，输出末尾类似：

```text
1/2 Test #1: hello_skia_generates_png ......... Passed
2/2 Test #2: hello_skia_png_is_valid .......... Passed

100% tests passed, 0 tests failed out of 2
```

最终图片位于：

```text
build/artifacts/hello_skia.png
```

脚本可以重复运行。Skia revision 和构建参数没有变化时，Ninja 与 CMake 只会处理需要更新的部分。

## 从一个空的程序开始

先观察程序的外壳：

```cpp
int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: hello_skia OUTPUT.png\n";
        return 2;
    }
    return draw_and_encode(argv[1]) ? 0 : 1;
}
```

程序不写死输出路径，而是从命令行接收它。这样 CTest 可以把结果放进构建目录，你也可以手动选择位置：

```bash
./build/hello_skia /tmp/my_first_skia.png
```

参数错误返回 `2`，绘制或编码失败返回 `1`，成功返回 `0`。明确的退出码让脚本和测试能够判断程序是否真的成功，而不是只看“有没有打印错误”。

真正的绘制工作放在 `draw_and_encode()` 中。接下来按照数据流逐段构建它。

## 第一步：描述我们想要的像素

```cpp
constexpr int kWidth = 640;
constexpr int kHeight = 360;

const SkImageInfo image_info = SkImageInfo::MakeN32Premul(kWidth, kHeight);
```

`SkImageInfo` 只描述像素，并不持有像素内存。这里指定了：

- 图片宽度为 640 像素。
- 图片高度为 360 像素。
- `N32` 使用当前平台原生的 32 位颜色类型。
- `Premul` 表示颜色分量使用 premultiplied alpha。

现在不用急着推导预乘 Alpha 的公式。暂时记住：像素不仅有 RGB，还有透明度；Skia 需要知道这些分量用什么格式解释。我们会在颜色与混合章节专门验证它。

一个很重要的区分是：`SkImageInfo` 类似像素内存的“规格说明”，而不是像素内存本身。

## 第二步：创建 Raster Surface

```cpp
const sk_sp<SkSurface> surface = SkSurfaces::Raster(image_info);
if (!surface) {
    std::cerr << "Failed to create the raster surface.\n";
    return false;
}
```

`SkSurface` 是 drawing destination。`SkSurfaces::Raster()` 根据刚才的 `SkImageInfo` 分配 CPU 像素内存，并创建与这块内存关联的 Canvas。

工厂函数可能失败，所以必须检查空指针。常见原因包括非法尺寸、不支持的像素格式或内存不足。教程代码很短并不意味着可以静默忽略失败，否则真正的问题只会在更远的位置表现为崩溃。

返回值使用 `sk_sp<SkSurface>`。它是 Skia 的引用计数智能指针：最后一个 `sk_sp` 离开作用域时，Surface 会被释放。我们不需要手写 `delete`。

## 第三步：从 Surface 获取 Canvas

```cpp
SkCanvas* canvas = surface->getCanvas();
```

`SkCanvas` 是 drawing context，`drawCircle`、`drawPath`、`drawImage` 等绘制命令都由它接收。

这里得到的是普通指针，但不能删除它。Canvas 由 Surface 创建并拥有，它的有效期不会超过 Surface。可以把二者的关系记成：

```text
Surface 决定“画到哪里”
Canvas 提供“怎么发出绘制命令”的入口
```

后面学习 PDF 或 Picture 时，我们还会遇到由其他对象提供的 Canvas。Canvas API 相似，但绘制命令最终去往不同目标。

## 第四步：清空背景

```cpp
constexpr SkColor kBackgroundColor = SkColorSetRGB(0xF6, 0xF2, 0xE8);

canvas->clear(kBackgroundColor);
```

新分配的像素不应该被假定为某种颜色，所以每一帧或每张新图片通常都从一个明确背景开始。`clear()` 用指定颜色覆盖整个 Surface，不需要 Paint。

这里的十六进制 RGB 分量分别是 `F6`、`F2`、`E8`，组成一个暖白色。因为 `SkColorSetRGB()` 没有传 Alpha，它生成完全不透明的颜色。

## 第五步：配置 Paint

```cpp
SkPaint paint;
paint.setAntiAlias(true);
paint.setColor(kCircleColor);
```

`SkPaint` 描述一次绘制的样式。在本章中只使用两个属性：

- `setAntiAlias(true)`：打开抗锯齿，让曲线边缘的覆盖变化更加平滑。
- `setColor(...)`：设置随后图元的颜色。

Paint 不拥有 Canvas，也不是“画笔光标”。它更像一组可以传给不同绘制命令的参数。我们可以修改同一个 Paint，再用它绘制下一个对象。

官方 API 的核心分工可以概括为：几何对象描述“画什么”，Paint 描述“以什么样式画”，Canvas 负责接收这次绘制。

## 第六步：发出绘制命令

```cpp
canvas->drawCircle(220.0F, 180.0F, 96.0F, paint);

paint.setColor(kRectangleColor);
canvas->drawRoundRect(
    {330.0F, 108.0F, 540.0F, 252.0F},
    24.0F,
    24.0F,
    paint
);
```

圆的参数依次是圆心 `x`、圆心 `y` 和半径。圆角矩形先用四个边界值描述矩形，再传入水平、垂直圆角半径。

目前可以把坐标理解为像素单位，原点 `(0, 0)` 在图片左上角，`x` 向右增加，`y` 向下增加。这只是未施加变换时的直观情况；局部坐标、设备坐标和矩阵会在坐标与变换章节系统学习。

注意第二次绘制前只修改了 Paint 的颜色。圆已经绘制进 Surface，之后改变 Paint 不会回头改变它。从调用方视角看，Canvas 是 immediate-mode API：调用绘制函数时，命令就被发送给当前目标；目标 backend 仍可能选择延迟执行或记录命令。

## 第七步：观察 Raster 像素

```cpp
SkPixmap pixels;
if (!surface->peekPixels(&pixels)) {
    std::cerr << "Failed to access the raster surface pixels.\n";
    return false;
}
```

`SkPixmap` 把像素地址、行跨度和 `SkImageInfo` 组合成一个轻量视图。它不拥有这里的像素；Surface 仍然是所有者。

Raster Surface 的内存在 CPU 可见，因此可以用 `peekPixels()` 取得直接视图。以后换成 GPU Surface 时，像素通常不能这样直接访问，需要显式 readback。这正是我们先从 Raster 开始的另一个原因。

示例随后检查三个远离抗锯齿边缘的像素：

```cpp
if (pixels.getColor(0, 0) != kBackgroundColor ||
    pixels.getColor(220, 180) != kCircleColor ||
    pixels.getColor(435, 180) != kRectangleColor) {
    std::cerr << "The rendered pixels did not match the expected lesson output.\n";
    return false;
}
```

这不是完整的图片回归测试，但比“文件存在”更有意义：它证明背景、圆心和矩形中心确实写入了预期颜色。为什么不检查边缘像素？因为抗锯齿边缘可能是图形色与背景色按覆盖率混合的结果。

## 第八步：编码 PNG

```cpp
SkFILEWStream output(output_path);
if (!output.isValid()) {
    std::cerr << "Failed to open output file: " << output_path << '\n';
    return false;
}

if (!SkPngEncoder::Encode(&output, pixels, {})) {
    std::cerr << "Failed to encode the raster surface as PNG.\n";
    return false;
}
```

这里发生了两件不同的事：

1. `SkFILEWStream` 打开目标文件，负责接收字节。
2. `SkPngEncoder` 读取 Pixmap 中的像素，把它们编码成 PNG 字节并写入 stream。

“绘制”和“编码”不是同一步。Surface 中保存的是像素，PNG 是带有文件签名、元数据、压缩数据和校验值的文件格式。也正因为二者分离，同一份像素以后可以编码成其他格式，前提是 Skia 构建启用了相应 encoder。

项目的最小 Skia 构建只启用了 PNG encode，因此依赖清单中只有 libpng 和 zlib。功能是否存在由 Skia 构建参数决定，不能仅凭头文件存在就假设链接时一定可用。

## 完整的数据流

现在我们刚刚完成了这条链路：

```text
SkImageInfo
    │ 描述尺寸、颜色类型、Alpha 类型
    ▼
SkSurface
    │ 拥有 Raster 像素和 Canvas
    ▼
SkCanvas + SkPaint
    │ 把背景、圆、圆角矩形写入像素
    ▼
SkPixmap
    │ 提供 CPU 像素视图
    ▼
SkPngEncoder + SkFILEWStream
    │ 编码并写入
    ▼
hello_skia.png
```

第一次接触时，类型名可能显得很多。不要把它们记成一串固定调用顺序，而要记住每个对象解决的问题：描述、拥有、绘制、观察和编码。后续章节会替换其中某一环，同时保留其他环节。

## 手动重新运行

环境搭建完成后，不必每次重新同步和构建 Skia。可以只构建章节示例：

```bash
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

也可以直接运行：

```bash
./build/hello_skia build/artifacts/hello_skia.png
```

验证工具会检查 PNG 签名、每个 chunk 的 CRC、必要的 `IHDR`/`IDAT`/`IEND` chunk，以及图片尺寸：

```bash
python3 scripts/verify_png.py build/artifacts/hello_skia.png 640 360
```

预期输出：

```text
Verified PNG: build/artifacts/hello_skia.png (640x360)
```

## 动手实验

不要停在“成功运行”。依次完成下面三个小实验，每次修改后重新构建并观察结果。

### 实验 1：改变颜色

把圆改成你喜欢的颜色。`SkColorSetRGB` 的三个分量范围都是 `0x00` 到 `0xFF`。修改后别忘了同步更新程序中的像素断言，否则测试应该失败——这正好说明断言确实在保护当前输出。

### 实验 2：关闭抗锯齿

将：

```cpp
paint.setAntiAlias(true);
```

改成：

```cpp
paint.setAntiAlias(false);
```

放大图片边缘，比较圆和圆角处的变化。中心像素测试仍应通过，因为我们刻意没有选择边缘像素。

### 实验 3：让图形发生重叠

把矩形左边界从 `330` 改到 `180`。预测重叠区域最终是什么颜色，再运行验证。当前默认混合模式下，后绘制且完全不透明的矩形会覆盖先绘制的圆。透明度和混合公式会在后续章节正式展开。

## 常见问题

### `required command not found`

引导脚本会直接指出缺失的命令。先安装对应工具，并确认它能从终端的 `PATH` 中找到。不要只确认某个 GUI 应用已经安装。

### Skia revision 不匹配

如果通过 `LEARNSKIA_SKIA_DIR` 传入已有 checkout，它必须位于项目固定 SHA。脚本故意在不匹配时停止，不会擅自切换或覆盖你的 Skia 工作区。使用默认的 `third_party/skia`，或传入一个干净且版本正确的 checkout。

### 下载失败

首次执行需要访问多个 Google/Chromium 官方源。阅读错误中第一个失败的 URL，确认网络或代理可以访问它，然后重新运行脚本。依赖仓库按 commit 固定，已成功下载的内容通常可以复用。

### CMake 找不到 `libskia.a`

这通常说明跳过了引导脚本，或者 Skia GN 构建没有成功完成。确认下面的文件存在：

```text
third_party/skia/out/LearnSkia/libskia.a
```

不要从其他 revision 随意复制一个同名库。Skia 不承诺稳定 C++ ABI，头文件和静态库必须来自同一次兼容构建。

### 程序运行但没有图片

直接运行时必须提供输出路径，并且父目录要存在：

```bash
mkdir -p build/artifacts
./build/hello_skia build/artifacts/hello_skia.png
echo $?
```

退出码为 `0` 才表示绘制和编码都成功。

## 本章回顾

现在我们已经完成了第一张 Skia 图片，并建立了最重要的基础关系：

- `SkImageInfo` 描述像素格式与尺寸。
- `SkSurface` 是绘制目标，并拥有本例中的 Raster 像素。
- `SkCanvas` 接收绘制命令，由 Surface 拥有。
- `SkPaint` 描述颜色和抗锯齿等绘制样式。
- `SkPixmap` 是对现有像素的非拥有视图。
- `SkPngEncoder` 把像素编码为 PNG，而不是负责绘制。
- `sk_sp` 通过引用计数管理 Skia 对象生命周期。

更重要的是，我们拥有了一条可以自动验证的最小渲染链路。[下一章](../02_canvas_paint_primitives/chapter.md)会在这条链路上增加基本图元和 Paint 样式，而不是一次引入所有图形概念。

## 延伸阅读

- [Skia API Reference and Overview](https://skia.org/docs/user/api/)：Canvas、Paint、Surface 等核心类型的官方总览。
- [SkCanvas Creation](https://skia.org/docs/user/api/skcanvas_creation/)：Raster、GPU、PDF、Picture 等不同 Canvas 来源。
- [How to build Skia](https://skia.org/docs/user/build/)：GN 参数、Ninja 与第三方依赖的官方说明。
- [SkSurface API](https://api.skia.org/classSkSurface.html)：Surface 所有权和像素目标的 API 参考。
