#include "scene.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkColor.h"
#include "include/core/SkPaint.h"
#include "include/core/SkPathBuilder.h"
#include "include/core/SkPathMeasure.h"
#include "include/core/SkPixmap.h"
#include "include/effects/SkDashPathEffect.h"
#include "include/pathops/SkPathOps.h"

#include <array>

namespace learnskia::paths {
namespace {

constexpr SkColor kBackground = SkColorSetRGB(0xED, 0xE9, 0xE0);
constexpr SkColor kPanel = SkColorSetRGB(0xFF, 0xFF, 0xFF);
constexpr SkColor kGuide = SkColorSetRGB(0xD1, 0xD5, 0xDB);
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

void draw_control_line(SkCanvas* canvas, SkPoint a, SkPoint b) {
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setColor(kGuide);
    paint.setStrokeWidth(2.0F);
    canvas->drawLine(a, b, paint);
    paint.setColor(kInk);
    canvas->drawCircle(a, 4.0F, paint);
    canvas->drawCircle(b, 4.0F, paint);
}

void draw_curves(SkCanvas* canvas) {
    SkPaint stroke;
    stroke.setAntiAlias(true);
    stroke.setStyle(SkPaint::kStroke_Style);
    stroke.setStrokeWidth(6.0F);
    stroke.setStrokeCap(SkPaint::kRound_Cap);

    const SkPoint quad_start = {75.0F, 110.0F};
    const SkPoint quad_control = {175.0F, 45.0F};
    const SkPoint quad_end = {275.0F, 110.0F};
    draw_control_line(canvas, quad_start, quad_control);
    draw_control_line(canvas, quad_control, quad_end);
    const SkPath quad = SkPathBuilder()
                                .moveTo(quad_start)
                                .quadTo(quad_control, quad_end)
                                .detach();
    stroke.setColor(kBlue);
    canvas->drawPath(quad, stroke);

    const SkPoint conic_start = {75.0F, 190.0F};
    const SkPoint conic_control = {175.0F, 125.0F};
    const SkPoint conic_end = {275.0F, 190.0F};
    draw_control_line(canvas, conic_start, conic_control);
    draw_control_line(canvas, conic_control, conic_end);
    const SkPath conic = SkPathBuilder()
                                 .moveTo(conic_start)
                                 .conicTo(conic_control, conic_end, 0.55F)
                                 .detach();
    stroke.setColor(kTeal);
    canvas->drawPath(conic, stroke);

    const SkPoint cubic_start = {75.0F, 275.0F};
    const SkPoint cubic_control_a = {125.0F, 205.0F};
    const SkPoint cubic_control_b = {245.0F, 325.0F};
    const SkPoint cubic_end = {315.0F, 250.0F};
    draw_control_line(canvas, cubic_start, cubic_control_a);
    draw_control_line(canvas, cubic_control_a, cubic_control_b);
    draw_control_line(canvas, cubic_control_b, cubic_end);
    const SkPath cubic = SkPathBuilder()
                                 .moveTo(cubic_start)
                                 .cubicTo(cubic_control_a, cubic_control_b, cubic_end)
                                 .detach();
    stroke.setColor(kPurple);
    canvas->drawPath(cubic, stroke);

    const SkPath arc = SkPathBuilder()
                               .arcTo({330.0F, 80.0F, 430.0F, 180.0F}, -90.0F, 270.0F, true)
                               .detach();
    stroke.setColor(kOrange);
    canvas->drawPath(arc, stroke);
}

SkPath make_donut(SkScalar center_x, SkPathFillType fill_type) {
    return SkPathBuilder()
            .setFillType(fill_type)
            .addCircle(center_x, 175.0F, 92.0F, SkPathDirection::kCW)
            .addCircle(center_x, 175.0F, 43.0F, SkPathDirection::kCW)
            .detach();
}

void draw_fill_rules(SkCanvas* canvas) {
    const SkPath winding = make_donut(620.0F, SkPathFillType::kWinding);
    const SkPath even_odd = make_donut(810.0F, SkPathFillType::kEvenOdd);

    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setColor(kBlue);
    canvas->drawPath(winding, paint);
    paint.setColor(kOrange);
    canvas->drawPath(even_odd, paint);

    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeWidth(2.0F);
    paint.setColor(kInk);
    canvas->drawCircle(620.0F, 175.0F, 43.0F, paint);
    canvas->drawCircle(810.0F, 175.0F, 43.0F, paint);
}

SkPath make_measure_path() {
    return SkPathBuilder()
            .moveTo(75.0F, 590.0F)
            .cubicTo(130.0F, 410.0F, 300.0F, 650.0F, 425.0F, 450.0F)
            .detach();
}

void draw_measurement_and_effect(SkCanvas* canvas) {
    const SkPath path = make_measure_path();

    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeCap(SkPaint::kRound_Cap);
    paint.setStrokeWidth(14.0F);
    paint.setColor(kPurple);
    canvas->drawPath(path, paint);

    constexpr std::array<SkScalar, 2> kIntervals = {18.0F, 12.0F};
    paint.setStrokeWidth(4.0F);
    paint.setColor(kOrange);
    paint.setPathEffect(SkDashPathEffect::Make(kIntervals, 0.0F));
    canvas->drawPath(path, paint);

    SkPathMeasure measure(path, false);
    const SkScalar length = measure.getLength();
    SkPathBuilder segment_builder;
    if (measure.getSegment(0.0F, length * 0.5F, &segment_builder, true)) {
        paint.setPathEffect(nullptr);
        paint.setStrokeWidth(5.0F);
        paint.setColor(kBlue);
        canvas->drawPath(segment_builder.detach(), paint);
    }
    paint.setPathEffect(nullptr);
    paint.setStyle(SkPaint::kFill_Style);
    paint.setColor(kTeal);
    for (int i = 0; i <= 8; ++i) {
        SkPoint position;
        SkVector tangent;
        if (measure.getPosTan(length * i / 8.0F, &position, &tangent)) {
            canvas->drawCircle(position, 6.0F, paint);
        }
    }
}

SkPath make_right_operand(SkScalar center_x, SkScalar center_y) {
    return SkPathBuilder()
            .moveTo(center_x + 22.0F, center_y - 52.0F)
            .lineTo(center_x + 74.0F, center_y)
            .lineTo(center_x + 22.0F, center_y + 52.0F)
            .lineTo(center_x - 30.0F, center_y)
            .close()
            .detach();
}

void draw_operands(SkCanvas* canvas,
                   SkScalar center_x,
                   SkScalar center_y,
                   const SkPath& right) {
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeWidth(2.0F);
    paint.setColor(kGuide);
    canvas->drawCircle(center_x - 22.0F, center_y, 48.0F, paint);
    canvas->drawPath(right, paint);
}

void draw_path_op(SkCanvas* canvas,
                  SkScalar center_x,
                  SkScalar center_y,
                  SkPathOp operation,
                  SkColor color) {
    const SkPath left = SkPathBuilder().addCircle(center_x - 22.0F, center_y, 48.0F).detach();
    const SkPath right = make_right_operand(center_x, center_y);
    const std::optional<SkPath> result = Op(left, right, operation);
    if (!result) {
        return;
    }

    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setColor(color);
    canvas->drawPath(*result, paint);
    draw_operands(canvas, center_x, center_y, right);
}

void draw_path_ops(SkCanvas* canvas) {
    draw_path_op(canvas, 610.0F, 475.0F, kUnion_SkPathOp, kBlue);
    draw_path_op(canvas, 810.0F, 475.0F, kIntersect_SkPathOp, kOrange);
    draw_path_op(canvas, 610.0F, 600.0F, kDifference_SkPathOp, kTeal);
    draw_path_op(canvas, 810.0F, 600.0F, kXOR_SkPathOp, kPurple);
}

}  // namespace

void draw_scene(SkCanvas* canvas) {
    canvas->clear(kBackground);
    draw_panel(canvas, {40.0F, 40.0F, 460.0F, 330.0F});
    draw_panel(canvas, {500.0F, 40.0F, 920.0F, 330.0F});
    draw_panel(canvas, {40.0F, 370.0F, 460.0F, 680.0F});
    draw_panel(canvas, {500.0F, 370.0F, 920.0F, 680.0F});

    draw_curves(canvas);
    draw_fill_rules(canvas);
    draw_measurement_and_effect(canvas);
    draw_path_ops(canvas);
}

bool verify_scene(const SkPixmap& pixels) {
    return pixels.getColor(0, 0) == kBackground &&
           pixels.getColor(50, 50) == kPanel &&
           pixels.getColor(620, 175) == kBlue &&
           pixels.getColor(810, 175) == kPanel &&
           pixels.getColor(610, 475) == kBlue;
}

}  // namespace learnskia::paths
