# 第 3 章：SDL3 窗口与跨平台 WSI

[← 第 2 章：Canvas、Paint 与基本图元](../02_canvas_paint_primitives/chapter.md) · [章节大纲](../../../outline/README.md)

前两章的程序完成绘制后会写出 PNG 并退出。这种 headless 模式适合自动测试，却无法展示窗口 resize、键盘输入和持续运行。本章引入 SDL3，让同一份 Skia Raster 场景运行在跨平台窗口中。

完成本章后，你应该能够：

- 解释 Window System Integration (WSI) 负责什么。
- 区分场景绘制代码、headless Runner 和窗口 Runner。
- 使用 SDL3 创建窗口、Renderer 和事件循环。
- 根据真实 render output pixels 创建 High-DPI Raster Surface。
- 锁定 streaming texture，让 Skia 直接绘制进 SDL 提供的像素内存。
- 正确匹配 `SDL_PIXELFORMAT_RGBA32` 与 `kRGBA_8888_SkColorType`。
- 在 resize 后重建 texture，并保持场景纵横比。
- 理解为什么 SDL 窗口不能替代 PNG 回归测试。

## Terminology

| Term | 中文说明 |
| --- | --- |
| Window System Integration (WSI) | 把渲染结果接入操作系统窗口、尺寸变化和事件循环的集成层 |
| headless Runner | 不创建窗口、直接生成确定性输出的程序入口 |
| window Runner | 创建窗口并持续处理事件与呈现的程序入口 |
| render output pixels | Renderer 实际输出目标的像素尺寸，High-DPI 下可能不同于窗口逻辑尺寸 |
| streaming texture | 允许 CPU 频繁锁定并更新像素内容的 SDL texture |
| pitch | 相邻两行像素起始地址之间的字节跨度，可能大于有效像素宽度 |
| backbuffer | 窗口在 present 前用于接收一帧画面的后台缓冲区 |
| present | 把已经完成的 backbuffer 交给窗口系统显示的操作 |
| resize | 窗口或输出像素尺寸发生改变，需要同步调整绘制目标的过程 |

## 本章最终结果

![运行在 SDL3 窗口中的 Skia Raster 基本图元场景](assets/final_result.png)

这是 `basic_shapes_app` 在 Apple Silicon macOS 上的实机运行截图。归档图只保留示例窗口，用于确认 Skia Raster 结果已经通过 SDL3 Renderer 呈现在窗口中；跨平台源码不依赖 macOS 窗口 API。

本章仍然没有启用 Skia GPU backend。Skia 在 CPU 上完成 Raster 绘制，SDL Renderer 只负责把最终像素复制到窗口 backbuffer 并 present。Ganesh、Graphite 和 Vulkan 会在后续章节单独建立资源与同步关系。

## 为什么选择 SDL3？

项目主要面向跨平台读者，因此窗口、事件、High-DPI 与 Raster 像素呈现应该尽早使用统一接口，避免为 Windows、macOS 和 Linux 分别维护窗口代码。

GLFW 也能跨平台创建窗口，但它没有独立的 CPU 像素呈现 API。使用 GLFW 展示 Raster 结果，还需要额外接入 OpenGL texture、Vulkan swapchain 或每个平台的原生绘制接口。

SDL3 同时提供窗口、事件、High-DPI 查询、streaming texture 和 2D present。本章只增加 SDL3 一个依赖，就能保持窗口源码为普通 C++：

```text
SDL3 Window + Renderer
          │
          ▼
Streaming Texture ──lock──▶ pixels + pitch
                                  │
                                  ▼
                        SkSurfaces::WrapPixels
                                  │
                                  ▼
                              draw_scene
                                  │
                                  ▼
SDL_RenderTexture + SDL_RenderPresent
```

SDL 内部可以在不同系统选择 Metal、Direct3D、OpenGL、Vulkan 或软件 Renderer，但这只是窗口呈现实现，不会把本章的 Skia Raster Surface 变成 Skia GPU Surface。

## 固定 SDL3 版本

项目使用 SDL `3.4.16`，固定到官方 release tag 对应的提交：

```text
fa2c02bb6e21974a89ea9824bc53c9932abe5f9c
```

根 CMake 工程通过 `FetchContent` 获取这个精确提交，不跟随可移动分支：

```cmake
FetchContent_Declare(
  SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG fa2c02bb6e21974a89ea9824bc53c9932abe5f9c
  GIT_PROGRESS TRUE
)
FetchContent_MakeAvailable(SDL3)
```

本章只需要 Video 和 Render。音频、相机、手柄、HID、Haptic、Sensor、Dialog、Tray 和 SDL GPU 等子系统在 CMake 中显式关闭，避免窗口演示无意链接本机 libusb 等可选依赖。

SDL 构建为静态库，测试、示例和安装 target 也被关闭。下载内容位于 CMake 的 `build/_deps/`，已经由根 `.gitignore` 排除。

## 独立章节中的三文件结构

第 2 章用单个 `main.cpp` 展示完整 Raster/PNG 程序。第 3 章在自己的目录中延续相同画面，但为了分离 SDL 宿主职责，拆成三个文件：

```text
03_sdl_window_wsi/src/
  scene.h      场景尺寸与绘制接口
  scene.cpp    只包含 Skia 绘制代码
  main.cpp     SDL 窗口、texture、事件循环和 present
```

本章文件分别负责：

- [`scene.h`](src/scene.h)：声明参考画面尺寸与 `draw_scene()` 接口。
- [`scene.cpp`](src/scene.cpp)：只包含 Skia 场景绘制，不知道 SDL Window、Renderer 或 Texture 的存在。
- [`main.cpp`](src/main.cpp)：初始化 SDL，锁定窗口 texture，调用 `draw_scene()`，再 present 到屏幕。

三个文件构成可以独立复制、修改和构建的完整示例。以后接入 Skia GPU backend 时，本章的 `draw_scene()` 仍然不需要知道 Vulkan 或 swapchain。

## CMake 中的 SDL 窗口目标

SDL 本身由 C 实现，因此项目启用 C 和 C++ 两种语言：

```cmake
project(LearnSkia LANGUAGES C CXX)
```

窗口 target 只需要本章场景库和 SDL3：

```cmake
add_executable(
  basic_shapes_app
  WIN32
  MACOSX_BUNDLE
  chapters/01_getting_started/03_sdl_window_wsi/src/main.cpp
)
target_link_libraries(basic_shapes_app PRIVATE basic_shapes_scene SDL3::SDL3)
```

`WIN32` 和 `MACOSX_BUNDLE` 是对应平台的打包属性，不会把窗口源码变成平台专用代码。在 macOS 上生成 `.app` 便于正常启动和自动化定位；Windows 会生成 GUI executable；其他平台按普通 executable 构建。

## 初始化 SDL Video

程序首先启用 Video 子系统：

```cpp
if (!SDL_Init(SDL_INIT_VIDEO)) {
    report_sdl_error("SDL_Init failed");
    return 1;
}
```

SDL3 的许多函数返回 `bool`，失败时可通过 `SDL_GetError()` 获取线程相关的错误文本。示例为每个可能失败的阶段标注具体 operation，避免只输出含义不明的“初始化失败”。

一个小型 RAII guard 确保退出时执行全局清理：

```cpp
struct SdlQuitter {
    ~SdlQuitter() { SDL_Quit(); }
};
```

窗口、Renderer 和 Texture 使用带 SDL destroy function 的 `std::unique_ptr`。局部变量按相反顺序销毁，因此 Texture 先于 Renderer，Renderer 先于 Window，最后才调用 `SDL_Quit()`。

## 创建窗口和默认 Renderer

```cpp
constexpr SDL_WindowFlags kWindowFlags =
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;

SDL_CreateWindowAndRenderer(
        "LearnSkia - Canvas and Paint",
        kSceneWidth,
        kSceneHeight,
        kWindowFlags,
        &raw_window,
        &raw_renderer
);
```

`SDL_WINDOW_RESIZABLE` 允许用户改变窗口尺寸。`SDL_WINDOW_HIGH_PIXEL_DENSITY` 请求高像素密度 backbuffer；在 Retina、Wayland 或其他缩放环境中，窗口坐标尺寸和真实 render output pixels 可能不同。

`SDL_CreateWindowAndRenderer()` 让 SDL 选择当前平台可用的默认 2D Renderer。这个 Renderer 只承担最终 texture 呈现，不参与 `draw_scene()` 中的 Skia 图元绘制。

## 为什么查询 Render Output Size？

每次绘制前，程序获取 Renderer 的真实输出像素：

```cpp
int pixel_width = 0;
int pixel_height = 0;
SDL_GetRenderOutputSize(renderer, &pixel_width, &pixel_height);
```

不要直接用创建窗口时的 `960×720`。在 2x Retina 屏幕上，窗口可能仍是 `960×720` window coordinates，但 Renderer 实际输出是 `1920×1440` pixels。使用真实像素尺寸创建 Skia Surface，曲线和斜线才能利用完整分辨率。

如果窗口最小化，输出尺寸可能暂时为零。示例直接跳过这一帧，等待后续窗口事件，而不是创建非法 Surface。

## Streaming Texture 的生命周期

程序维护当前 texture 尺寸。只在首次绘制或输出像素尺寸变化时重新创建：

```cpp
SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STREAMING,
        pixel_width,
        pixel_height
);
```

`SDL_TEXTUREACCESS_STREAMING` 表示应用会频繁写入像素。resize 后旧 texture 与新 backbuffer 尺寸不匹配，因此 `ensure_texture()` 创建 replacement，成功配置后再替换旧对象；如果创建失败，旧资源仍由 RAII 安全管理。

texture blend mode 被设为：

```cpp
SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE);
```

Skia 已经把场景合成为最终不透明像素，SDL 只应复制结果。如果再使用普通 Alpha blending，未来加入透明内容时可能对已经预乘的结果进行第二次混合。

## 直接让 Skia 写入 SDL Texture

锁定 texture 后，SDL 返回像素地址和每行字节数：

```cpp
void* pixels = nullptr;
int pitch = 0;
SDL_LockTexture(texture, nullptr, &pixels, &pitch);
```

`pitch` 不能假定等于 `width * 4`；Renderer 可能为每行加入 padding。它应直接传给 Skia：

```cpp
const SkImageInfo image_info = SkImageInfo::Make(
        pixel_width,
        pixel_height,
        kRGBA_8888_SkColorType,
        kPremul_SkAlphaType
);

const sk_sp<SkSurface> surface =
        SkSurfaces::WrapPixels(image_info, pixels, static_cast<size_t>(pitch));
```

这里显式使用 `kRGBA_8888_SkColorType`，与 `SDL_PIXELFORMAT_RGBA32` 的内存字节顺序对应，不再依赖平台相关的 `N32` 推断。两边还必须对 Alpha 表示达成一致；当前 scene 先清理为不透明背景，最终 texture 全部不透明。

`WrapPixels()` 不取得 SDL 像素所有权。Surface 必须在 `SDL_UnlockTexture()` 之前销毁，所以源码用一个内部作用域限制 `sk_sp<SkSurface>` 的生命周期。解锁后，Skia 不再访问这块内存。

这一设计没有中间 vector，也没有 `SDL_UpdateTexture()` 的第二次 CPU copy：Skia 直接写入 SDL 为 streaming texture 提供的 staging pixels。

## 让参考场景适应输出像素

本章场景以 `960×720` 为参考坐标。Runner 根据当前 output pixels 计算统一 scale：

```cpp
const SkScalar fit_scale = std::min(
        static_cast<SkScalar>(pixel_width) / kSceneWidth,
        static_cast<SkScalar>(pixel_height) / kSceneHeight);

canvas->translate(offset_x, offset_y);
canvas->scale(fit_scale, fit_scale);
draw_scene(canvas);
```

宽度和高度共用同一个 `fit_scale`，因此圆不会在非 4:3 窗口中变成椭圆。offset 把场景放在输出中央，多余区域成为留白。

这里先把 translate/scale 当作 WSI 坐标适配工具。矩阵连接顺序、local space 与 device space 会在第 4 章完整解释。

## Unlock、Render 与 Present

Skia 绘制完成并释放 Surface 后，程序结束写入并呈现：

```cpp
SDL_UnlockTexture(texture);
SDL_RenderTexture(renderer, texture, nullptr, nullptr);
SDL_RenderPresent(renderer);
```

`SDL_RenderTexture()` 把完整 texture 复制到 Renderer 当前 backbuffer。因为 texture 尺寸来自 `SDL_GetRenderOutputSize()`，正常情况下不会再发生额外缩放。

`SDL_RenderPresent()` 才把完成的 backbuffer 交给窗口系统。present 后不能假设 backbuffer 仍保留上一帧内容；本程序每次都由 Skia 重写完整 texture。

## 事件驱动的主循环

场景目前是静态的，没有必要持续占用 CPU 重绘。完成首帧后，程序阻塞等待事件：

```cpp
while (running) {
    SDL_Event event;
    if (!SDL_WaitEvent(&event)) {
        return 1;
    }

    do {
        if (should_quit(event)) {
            running = false;
        }
    } while (running && SDL_PollEvent(&event));

    if (running) {
        running = draw_frame(...);
    }
}
```

任意窗口事件都会触发新一帧，因此 resize、显示器缩放变化、窗口重新暴露和输入都会刷新场景。`SDL_WaitEvent()` 在没有事件时休眠，比空转的无限 render loop 更适合静态章节示例。

退出条件包括窗口关闭和 Escape：

```cpp
return event.type == SDL_EVENT_QUIT ||
       (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE);
```

后续加入动画时，可以改用带 timeout 的等待或稳定帧时钟，而不是简单删除所有休眠机制。

## 构建与运行

首次配置会下载固定 SDL3 源码。当前已验证平台仍是 Apple Silicon macOS：

```bash
cmake -S . -B build
cmake --build build --target basic_shapes_app --parallel
open build/basic_shapes_app.app
```

预期看到标题为 `LearnSkia - Canvas and Paint` 的窗口，画面与第 2 章 `basic_shapes.png` 方向、颜色和布局一致。拖动窗口边缘时，四个面板应保持完整，圆仍然是圆。

关闭窗口或按 Escape 可以退出。macOS 使用 `.app` 打包；SDL Runner 源码本身没有平台窗口 API 调用。等项目补齐各平台 Skia 构建脚本后，同一源码将用于 Windows 和 Linux 验证。

headless 测试仍然照常运行：

```bash
ctest --test-dir build --output-on-failure
```

窗口 target 不进入无人值守 CTest，因为它需要真实窗口服务。第 2 章的独立 headless 示例继续提供关键像素、PNG 结构和固定哈希基线；第 3 章 SDL 窗口通过实机 resize 与截图比较验证两章画面保持一致。

## 本章观察实验

### 实验 1：打印 window size 与 output size

同时调用 `SDL_GetWindowSize()` 和 `SDL_GetRenderOutputSize()`，在 Retina 与非 Retina 显示器之间移动窗口。观察 window coordinates 和 pixels 的差异。

### 实验 2：移除 High-DPI flag

临时删除 `SDL_WINDOW_HIGH_PIXEL_DENSITY`，重新配置并比较 output size 与边缘显示细节。实验后恢复该 flag。

### 实验 3：尝试非 4:3 窗口

把窗口拉得很宽或很高。判断 width 和 height 中哪一个限制 `fit_scale`，观察留白出现在哪一侧。

### 实验 4：制造像素格式错误

临时把 SDL texture 改成 BGRA，但保持 Skia Surface 为 RGBA。观察红蓝通道如何变化。实验后恢复一致格式；不要在 scene 中交换颜色来补偿宿主错误。

### 实验 5：比较事件等待与连续渲染

把 `SDL_WaitEvent()` 临时换成无等待的循环，通过 Activity Monitor 观察空闲窗口的 CPU 使用率。这个实验说明“能持续运行”不等于“应该持续重绘”。

## 常见问题

### CMake 无法下载 SDL

首次配置需要访问 SDL 官方 GitHub 仓库。依赖固定到提交 SHA，已经成功获取后会复用 `build/_deps/sdl3-src`。代理或网络恢复后重新执行同一条 CMake 命令即可。

### `SDL_CreateWindowAndRenderer` 失败

阅读程序输出的 `SDL_GetError()`。确认当前环境存在真实窗口服务；SSH、容器或无桌面 CI 默认不能打开窗口，应只运行 headless tests。

### 窗口颜色与 PNG 不一致

确认 SDL 使用 `SDL_PIXELFORMAT_RGBA32`，Skia 使用 `kRGBA_8888_SkColorType`，并保持 `SDL_BLENDMODE_NONE`。不要使用平台相关的 `kN32_SkColorType` 后再猜测通道顺序。

### resize 后出现旧内容或黑边

确认每个事件后都会调用 `draw_frame()`，并在 render output size 改变时重建 texture。Skia scene 必须清理完整 Surface，因为 locked texture 的旧内容不受保证。

### 窗口缩放时圆变成椭圆

不要分别把 `width / 960` 和 `height / 720` 直接用作 x/y scale。取两者最小值作为统一比例，再用 offset 居中。

## 本章回顾

- SDL3 用一个跨平台 API 统一窗口、事件、High-DPI 查询、texture 和 present。
- GLFW 没有 CPU 像素呈现 API，而 SDL streaming texture 很适合本章 Raster 输出。
- `draw_scene()` 同时服务 headless Runner 与 SDL Runner，场景不依赖运行载体。
- 使用 `SDL_GetRenderOutputSize()`，不能假定窗口坐标等于真实 pixels。
- Skia 可以通过 `WrapPixels()` 直接绘制到 locked streaming texture，无需中间 copy。
- SDL 和 Skia 必须使用一致的 RGBA 字节顺序、pitch 和 Alpha 约定。
- texture 在 output size 改变时重建，统一 scale 保持场景纵横比。
- `SDL_WaitEvent()` 让静态窗口在空闲时不持续占用 CPU。
- SDL 只负责呈现 Raster 结果，不代表 Skia 已经使用 GPU backend。
- 窗口提供交互观察，headless PNG 继续提供确定性回归证据。

下一章将系统学习坐标系、Canvas 状态栈、变换顺序与裁剪。本章为了适配不同 render output sizes 使用的 translate/scale，会在那里获得完整解释：[第 4 章：坐标系、变换与 Canvas 状态](../04_coordinates_transforms_state/chapter.md)。

[← 第 2 章](../02_canvas_paint_primitives/chapter.md) · [返回章节大纲](../../../outline/README.md)

## 延伸阅读

- [SDL3 项目说明](https://github.com/libsdl-org/SDL/blob/main/docs/README.md)：支持平台、许可证和项目定位。
- [SDL_CreateWindowAndRenderer](https://wiki.libsdl.org/SDL3/SDL_CreateWindowAndRenderer)：创建窗口与默认 Renderer。
- [SDL3 High-DPI 指南](https://wiki.libsdl.org/SDL3/README-highdpi)：window coordinates、pixels 与 scale。
- [SDL_LockTexture](https://wiki.libsdl.org/SDL3/SDL_LockTexture)：streaming texture 写入契约。
- [SDL_RenderTexture](https://wiki.libsdl.org/SDL3/SDL_RenderTexture) 与 [SDL_RenderPresent](https://wiki.libsdl.org/SDL3/SDL_RenderPresent)：texture 到窗口的呈现流程。
- [SkCanvas Creation](https://skia.org/docs/user/api/skcanvas_creation/)：Raster 与 GPU Surface 的官方创建方式。
