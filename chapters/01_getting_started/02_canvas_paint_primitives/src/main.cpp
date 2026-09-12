#include "include/core/SkCanvas.h"
#include "include/core/SkColor.h"
#include "include/core/SkImageInfo.h"
#include "include/core/SkPaint.h"
#include "include/core/SkPathBuilder.h"
#include "include/core/SkPixmap.h"
#include "include/core/SkStream.h"
#include "include/core/SkSurface.h"
#include "include/encode/SkPngEncoder.h"

#include <iostream>

namespace {

constexpr int kWidth = 960;
constexpr int kHeight = 720;
constexpr SkColor kBackground = SkColorSetRGB(0xEE, 0xEA, 0xE1);
constexpr SkColor kPanel = SkColorSetRGB(0xFF, 0xFF, 0xFF);
constexpr SkColor kGuide = SkColorSetRGB(0xD1, 0xD5, 0xDB);
constexpr SkColor kBlue = SkColorSetRGB(0x25, 0x63, 0xEB);
constexpr SkColor kOrange = SkColorSetRGB(0xF9, 0x73, 0x16);
constexpr SkColor kTeal = SkColorSetRGB(0x0D, 0x94, 0x88);
constexpr SkColor kPurple = SkColorSetRGB(0x93, 0x33, 0xEA);

void draw_panel(SkCanvas* canvas, const SkRect& bounds) {
    SkPaint panel_paint;
    panel_paint.setAntiAlias(true);
    panel_paint.setColor(kPanel);
    canvas->drawRoundRect(bounds, 20.0F, 20.0F, panel_paint);
}

void draw_filled_primitives(SkCanvas* canvas) {
    SkPaint paint;
    paint.setAntiAlias(true);

    paint.setColor(kBlue);
    canvas->drawCircle(150.0F, 120.0F, 50.0F, paint);

    paint.setColor(kOrange);
    canvas->drawRect({280.0F, 70.0F, 400.0F, 170.0F}, paint);

    paint.setColor(kTeal);
    canvas->drawRoundRect({500.0F, 70.0F, 650.0F, 170.0F}, 24.0F, 24.0F, paint);

    paint.setColor(kPurple);
    canvas->drawOval({730.0F, 75.0F, 890.0F, 165.0F}, paint);
}

void draw_stroked_primitives(SkCanvas* canvas) {
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeWidth(12.0F);

    paint.setColor(kBlue);
    canvas->drawCircle(150.0F, 300.0F, 50.0F, paint);

    paint.setColor(kOrange);
    canvas->drawRect({280.0F, 250.0F, 400.0F, 350.0F}, paint);

    paint.setColor(kTeal);
    canvas->drawRoundRect({500.0F, 250.0F, 650.0F, 350.0F}, 24.0F, 24.0F, paint);

    paint.setColor(kPurple);
    canvas->drawOval({730.0F, 255.0F, 890.0F, 345.0F}, paint);
}

void draw_cap_guides(SkCanvas* canvas) {
    SkPaint guide_paint;
    guide_paint.setColor(kGuide);
    guide_paint.setStrokeWidth(2.0F);
    canvas->drawLine(100.0F, 418.0F, 100.0F, 532.0F, guide_paint);
    canvas->drawLine(350.0F, 418.0F, 350.0F, 532.0F, guide_paint);
}

void draw_line_caps(SkCanvas* canvas) {
    draw_cap_guides(canvas);

    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setStrokeWidth(18.0F);

    paint.setColor(kBlue);
    paint.setStrokeCap(SkPaint::kButt_Cap);
    canvas->drawLine(100.0F, 440.0F, 350.0F, 440.0F, paint);

    paint.setColor(kTeal);
    paint.setStrokeCap(SkPaint::kRound_Cap);
    canvas->drawLine(100.0F, 475.0F, 350.0F, 475.0F, paint);

    paint.setColor(kOrange);
    paint.setStrokeCap(SkPaint::kSquare_Cap);
    canvas->drawLine(100.0F, 510.0F, 350.0F, 510.0F, paint);
}

void draw_points(SkCanvas* canvas) {
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setColor(kPurple);
    paint.setStrokeCap(SkPaint::kRound_Cap);

    paint.setStrokeWidth(10.0F);
    canvas->drawPoint(425.0F, 440.0F, paint);

    paint.setStrokeWidth(18.0F);
    canvas->drawPoint(425.0F, 475.0F, paint);

    paint.setStrokeWidth(26.0F);
    canvas->drawPoint(425.0F, 510.0F, paint);
}

void draw_join_sample(SkCanvas* canvas,
                      SkScalar center_x,
                      SkColor color,
                      SkPaint::Join join) {
    const SkPath path = SkPathBuilder()
                                .moveTo(center_x - 50.0F, 515.0F)
                                .lineTo(center_x, 425.0F)
                                .lineTo(center_x + 50.0F, 515.0F)
                                .detach();

    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setColor(color);
    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeWidth(20.0F);
    paint.setStrokeJoin(join);
    canvas->drawPath(path, paint);
}

void draw_line_joins(SkCanvas* canvas) {
    draw_join_sample(canvas, 545.0F, kBlue, SkPaint::kMiter_Join);
    draw_join_sample(canvas, 700.0F, kTeal, SkPaint::kRound_Join);
    draw_join_sample(canvas, 855.0F, kOrange, SkPaint::kBevel_Join);
}

void draw_antialias_comparison(SkCanvas* canvas) {
    SkPaint paint;
    paint.setColor(kPurple);
    paint.setAntiAlias(false);
    canvas->drawCircle(310.5F, 625.5F, 54.0F, paint);

    paint.setAntiAlias(true);
    canvas->drawCircle(650.5F, 625.5F, 54.0F, paint);

    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeWidth(5.0F);
    paint.setColor(kOrange);

    paint.setAntiAlias(false);
    canvas->drawLine(225.5F, 675.5F, 395.5F, 575.5F, paint);

    paint.setAntiAlias(true);
    canvas->drawLine(565.5F, 675.5F, 735.5F, 575.5F, paint);
}

void draw_scene(SkCanvas* canvas) {
    canvas->clear(kBackground);
    draw_panel(canvas, {40.0F, 40.0F, 920.0F, 200.0F});
    draw_panel(canvas, {40.0F, 220.0F, 920.0F, 380.0F});
    draw_panel(canvas, {40.0F, 400.0F, 920.0F, 550.0F});
    draw_panel(canvas, {40.0F, 570.0F, 920.0F, 700.0F});

    draw_filled_primitives(canvas);
    draw_stroked_primitives(canvas);
    draw_line_caps(canvas);
    draw_points(canvas);
    draw_line_joins(canvas);
    draw_antialias_comparison(canvas);
}

bool verify_scene(const SkPixmap& pixels) {
    return pixels.getColor(0, 0) == kBackground &&
           pixels.getColor(150, 120) == kBlue &&
           pixels.getColor(340, 120) == kOrange &&
           pixels.getColor(575, 120) == kTeal &&
           pixels.getColor(810, 120) == kPurple &&
           pixels.getColor(150, 300) == kPanel &&
           pixels.getColor(225, 440) == kBlue &&
           pixels.getColor(425, 475) == kPurple;
}

bool draw_and_encode(const char* output_path) {
    const SkImageInfo image_info = SkImageInfo::MakeN32Premul(kWidth, kHeight);
    const sk_sp<SkSurface> surface = SkSurfaces::Raster(image_info);
    if (!surface) {
        std::cerr << "Failed to create the raster surface.\n";
        return false;
    }

    draw_scene(surface->getCanvas());

    SkPixmap pixels;
    if (!surface->peekPixels(&pixels)) {
        std::cerr << "Failed to access the raster pixels.\n";
        return false;
    }
    if (!verify_scene(pixels)) {
        std::cerr << "The rendered pixels did not match the expected scene.\n";
        return false;
    }

    SkFILEWStream output(output_path);
    if (!output.isValid()) {
        std::cerr << "Failed to open output file: " << output_path << '\n';
        return false;
    }
    if (!SkPngEncoder::Encode(&output, pixels, {})) {
        std::cerr << "Failed to encode the raster surface as PNG.\n";
        return false;
    }

    std::cout << "Wrote " << output_path << " (" << kWidth << 'x' << kHeight << ")\n";
    return true;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: basic_shapes OUTPUT.png\n";
        return 2;
    }
    return draw_and_encode(argv[1]) ? 0 : 1;
}
