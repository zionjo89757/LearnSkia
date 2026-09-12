# 01.01 第一张 Skia 图片

> 状态：章节正文与构建链路已验证。

面向读者的完整章节正文：

- [第 1 章：环境搭建与 Hello Skia](chapter.md)

## 学习目标

- 跑通 `SkSurface → SkCanvas → SkPaint → PNG` 的最小 Raster 绘制链路。
- 知道 Surface 是像素目标，Canvas 接收绘制命令，Paint 描述绘制样式。
- 观察 `sk_sp` 管理 Surface 生命周期，而 `getCanvas()` 返回的 Canvas 由 Surface 拥有。

## 前置条件

- Apple Silicon Mac。
- Xcode Command Line Tools、Python 3、CMake 和 Ninja 已加入 `PATH`。
- 首次执行需要访问 Skia、Chromium 与 Google Storage 的官方依赖地址。
- 建议至少预留 2 GB 空间。脚本只同步 Raster + PNG 所需依赖，不获取完整 GPU/文本工具链。

项目当前固定使用 Skia `chrome/m152` 的提交
`e8efd15f214a4d59b427f55f7769b6dbbb09bbcc`。固定值记录在
[`config/skia-version.env`](../../../config/skia-version.env)，不要直接跟随分支头。

## 构建与运行

从仓库根目录执行：

```bash
./scripts/bootstrap_macos.sh
```

脚本将依次完成：

1. 下载或验证固定 revision 的 Skia checkout。
2. 同步 libpng 与 zlib，并生成 CPU-only Skia GN 构建。
3. 编译 `libskia.a`。
4. 用 CMake 编译 `hello_skia`。
5. 运行示例并校验 PNG 签名、chunk CRC 和 `640×360` 尺寸。

成功后输出位于：

```text
build/artifacts/hello_skia.png
```

已有 Skia checkout 时，可通过环境变量传入，但它必须恰好处于固定提交：

```bash
LEARNSKIA_SKIA_DIR=/path/to/skia ./scripts/bootstrap_macos.sh
```

## 预期结果

图片背景为暖白色，左侧是蓝色圆形，右侧是橙色圆角矩形。程序在编码前检查三个确定性像素，
CTest 随后检查 PNG 容器结构和尺寸。

## 本节暂不展开

本节刻意不创建窗口、不使用 GPU，也不绘制文字。这样可以先验证 Skia 的核心 Raster API、
构建链接和图片输出；Paint 样式、坐标、路径、颜色与文字会在后续章节逐步展开。
