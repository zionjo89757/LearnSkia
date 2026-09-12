#include "scene.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkColor.h"
#include "include/core/SkPaint.h"
#include "include/core/SkPathBuilder.h"

namespace learnskia::basic_shapes {
namespace {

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

}  // namespace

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

}  // namespace learnskia::basic_shapes
