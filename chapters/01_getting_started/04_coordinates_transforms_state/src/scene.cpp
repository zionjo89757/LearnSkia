#include "scene.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkColor.h"
#include "include/core/SkPaint.h"
#include "include/core/SkPathBuilder.h"
#include "include/core/SkPixmap.h"
#include "include/core/SkRRect.h"

namespace learnskia::transforms {
namespace {

constexpr SkColor kBackground = SkColorSetRGB(0xED, 0xE9, 0xE0);
constexpr SkColor kPanel = SkColorSetRGB(0xFF, 0xFF, 0xFF);
constexpr SkColor kGrid = SkColorSetRGB(0xE5, 0xE7, 0xEB);
constexpr SkColor kInk = SkColorSetRGB(0x1F, 0x29, 0x37);
constexpr SkColor kBlue = SkColorSetRGB(0x25, 0x63, 0xEB);
constexpr SkColor kOrange = SkColorSetRGB(0xF9, 0x73, 0x16);
constexpr SkColor kTeal = SkColorSetRGB(0x0D, 0x94, 0x88);
constexpr SkColor kPurple = SkColorSetRGB(0x93, 0x33, 0xEA);

void draw_panel(SkCanvas* canvas, const SkRect& bounds) {
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setColor(kPanel);
    canvas->drawRoundRect(bounds, 20.0F, 20.0F, paint);
}

void draw_grid(SkCanvas* canvas, SkScalar width, SkScalar height, SkScalar step) {
    SkPaint paint;
    paint.setColor(kGrid);
    paint.setStrokeWidth(1.0F);
    for (SkScalar x = 0.0F; x <= width; x += step) {
        canvas->drawLine(x, 0.0F, x, height, paint);
    }
    for (SkScalar y = 0.0F; y <= height; y += step) {
        canvas->drawLine(0.0F, y, width, y, paint);
    }
}

void draw_axes(SkCanvas* canvas, SkScalar x_length, SkScalar y_length) {
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setStrokeWidth(3.0F);
    paint.setStrokeCap(SkPaint::kRound_Cap);
    paint.setColor(kOrange);
    canvas->drawLine(0.0F, 0.0F, x_length, 0.0F, paint);
    paint.setColor(kTeal);
    canvas->drawLine(0.0F, 0.0F, 0.0F, y_length, paint);
    paint.setColor(kInk);
    canvas->drawCircle(0.0F, 0.0F, 5.0F, paint);
}

void draw_transform_gallery(SkCanvas* canvas) {
    SkAutoCanvasRestore panel_restore(canvas, true);
    canvas->clipRRect(SkRRect::MakeRectXY({40.0F, 40.0F, 460.0F, 330.0F}, 20.0F, 20.0F),
                      true);
    canvas->translate(70.0F, 75.0F);
    draw_grid(canvas, 360.0F, 220.0F, 20.0F);
    draw_axes(canvas, 350.0F, 210.0F);

    SkPaint paint;
    paint.setAntiAlias(true);

    paint.setColor(kBlue);
    canvas->drawRect({20.0F, 25.0F, 95.0F, 85.0F}, paint);

    {
        SkAutoCanvasRestore restore(canvas, true);
        canvas->translate(170.0F, 65.0F);
        canvas->rotate(25.0F);
        paint.setColor(kOrange);
        canvas->drawRect({-42.0F, -30.0F, 42.0F, 30.0F}, paint);
    }

    {
        SkAutoCanvasRestore restore(canvas, true);
        canvas->translate(285.0F, 135.0F);
        canvas->scale(1.25F, 0.7F);
        canvas->skew(0.25F, 0.0F);
        paint.setColor(kPurple);
        canvas->drawRect({-42.0F, -30.0F, 42.0F, 30.0F}, paint);
    }
}

void draw_orbit_guide(SkCanvas* canvas, SkScalar center_x) {
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeWidth(2.0F);
    paint.setColor(kGrid);
    canvas->drawCircle(center_x, 180.0F, 70.0F, paint);
    paint.setStyle(SkPaint::kFill_Style);
    paint.setColor(kInk);
    canvas->drawCircle(center_x, 180.0F, 5.0F, paint);
}

void draw_order_comparison(SkCanvas* canvas) {
    SkAutoCanvasRestore panel_restore(canvas, true);
    canvas->clipRRect(SkRRect::MakeRectXY({500.0F, 40.0F, 920.0F, 330.0F}, 20.0F, 20.0F),
                      true);
    draw_orbit_guide(canvas, 610.0F);
    draw_orbit_guide(canvas, 810.0F);

    SkPaint paint;
    paint.setAntiAlias(true);

    {
        SkAutoCanvasRestore restore(canvas, true);
        canvas->translate(610.0F, 180.0F);
        canvas->rotate(35.0F);
        canvas->translate(70.0F, 0.0F);
        paint.setColor(kBlue);
        canvas->drawRoundRect({-24.0F, -18.0F, 24.0F, 18.0F}, 7.0F, 7.0F, paint);
    }

    {
        SkAutoCanvasRestore restore(canvas, true);
        canvas->translate(810.0F, 180.0F);
        canvas->translate(70.0F, 0.0F);
        canvas->rotate(35.0F);
        paint.setColor(kOrange);
        canvas->drawRoundRect({-24.0F, -18.0F, 24.0F, 18.0F}, 7.0F, 7.0F, paint);
    }
}

void draw_arm_segment(SkCanvas* canvas, SkScalar length, SkColor color) {
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setColor(color);
    canvas->drawRoundRect({0.0F, -14.0F, length, 14.0F}, 14.0F, 14.0F, paint);
    paint.setColor(kInk);
    canvas->drawCircle(0.0F, 0.0F, 8.0F, paint);
}

void draw_hierarchical_arm(SkCanvas* canvas) {
    SkAutoCanvasRestore restore(canvas, true);
    canvas->clipRRect(SkRRect::MakeRectXY({40.0F, 370.0F, 460.0F, 680.0F}, 20.0F, 20.0F),
                      true);

    SkPaint floor_paint;
    floor_paint.setColor(kGrid);
    floor_paint.setStrokeWidth(3.0F);
    canvas->drawLine(70.0F, 635.0F, 430.0F, 635.0F, floor_paint);

    canvas->translate(115.0F, 605.0F);
    canvas->rotate(-18.0F);
    draw_arm_segment(canvas, 135.0F, kBlue);

    canvas->translate(135.0F, 0.0F);
    canvas->rotate(-48.0F);
    draw_arm_segment(canvas, 110.0F, kTeal);

    canvas->translate(110.0F, 0.0F);
    canvas->rotate(78.0F);
    draw_arm_segment(canvas, 72.0F, kOrange);

    canvas->translate(72.0F, 0.0F);
    SkPaint end_paint;
    end_paint.setAntiAlias(true);
    end_paint.setColor(kPurple);
    canvas->drawCircle(0.0F, 0.0F, 15.0F, end_paint);
}

void draw_clip_content(SkCanvas* canvas, const SkRect& bounds) {
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setColor(kBlue);
    canvas->drawRect(bounds.makeOutset(30.0F, 0.0F), paint);
    paint.setColor(kOrange);
    canvas->drawCircle(bounds.centerX() - 18.0F, bounds.centerY(), 72.0F, paint);
    paint.setColor(kTeal);
    canvas->drawCircle(bounds.centerX() + 45.0F, bounds.centerY() + 55.0F, 65.0F, paint);
}

void draw_clip_outline(SkCanvas* canvas, const SkPath& path) {
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setColor(kInk);
    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeWidth(3.0F);
    canvas->drawPath(path, paint);
}

void draw_clip_comparison(SkCanvas* canvas) {
    const SkRect rect = {520.0F, 430.0F, 630.0F, 625.0F};
    const SkRRect rrect = SkRRect::MakeRectXY({660.0F, 430.0F, 770.0F, 625.0F}, 28.0F, 28.0F);
    const SkPath triangle = SkPathBuilder()
                                    .moveTo(855.0F, 425.0F)
                                    .lineTo(915.0F, 625.0F)
                                    .lineTo(795.0F, 625.0F)
                                    .close()
                                    .detach();

    {
        SkAutoCanvasRestore restore(canvas, true);
        canvas->clipRect(rect, false);
        draw_clip_content(canvas, rect);
    }
    draw_clip_outline(canvas, SkPathBuilder().addRect(rect).detach());

    {
        SkAutoCanvasRestore restore(canvas, true);
        canvas->clipRRect(rrect, true);
        draw_clip_content(canvas, rrect.rect());
    }
    draw_clip_outline(canvas, SkPathBuilder().addRRect(rrect).detach());

    {
        SkAutoCanvasRestore restore(canvas, true);
        canvas->clipPath(triangle, true);
        draw_clip_content(canvas, triangle.getBounds());
    }
    draw_clip_outline(canvas, triangle);
}

}  // namespace

void draw_scene(SkCanvas* canvas) {
    canvas->clear(kBackground);
    draw_panel(canvas, {40.0F, 40.0F, 460.0F, 330.0F});
    draw_panel(canvas, {500.0F, 40.0F, 920.0F, 330.0F});
    draw_panel(canvas, {40.0F, 370.0F, 460.0F, 680.0F});
    draw_panel(canvas, {500.0F, 370.0F, 920.0F, 680.0F});

    draw_transform_gallery(canvas);
    draw_order_comparison(canvas);
    draw_hierarchical_arm(canvas);
    draw_clip_comparison(canvas);
}

bool verify_scene(const SkPixmap& pixels) {
    return pixels.getColor(0, 0) == kBackground &&
           pixels.getColor(50, 50) == kPanel &&
           pixels.getColor(120, 115) == kBlue &&
           pixels.getColor(115, 605) == kInk;
}

}  // namespace learnskia::transforms
