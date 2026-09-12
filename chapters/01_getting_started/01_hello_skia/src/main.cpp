#include "include/core/SkCanvas.h"
#include "include/core/SkColor.h"
#include "include/core/SkImageInfo.h"
#include "include/core/SkPaint.h"
#include "include/core/SkPixmap.h"
#include "include/core/SkStream.h"
#include "include/core/SkSurface.h"
#include "include/encode/SkPngEncoder.h"

#include <iostream>

namespace {

constexpr int kWidth = 640;
constexpr int kHeight = 360;
constexpr SkColor kBackgroundColor = SkColorSetRGB(0xF6, 0xF2, 0xE8);
constexpr SkColor kCircleColor = SkColorSetRGB(0x25, 0x63, 0xEB);
constexpr SkColor kRectangleColor = SkColorSetRGB(0xF9, 0x73, 0x16);

bool draw_and_encode(const char* output_path) {
    const SkImageInfo image_info = SkImageInfo::MakeN32Premul(kWidth, kHeight);
    const sk_sp<SkSurface> surface = SkSurfaces::Raster(image_info);
    if (!surface) {
        std::cerr << "Failed to create the " << kWidth << 'x' << kHeight
                  << " raster surface.\n";
        return false;
    }

    SkCanvas* canvas = surface->getCanvas();
    canvas->clear(kBackgroundColor);

    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setColor(kCircleColor);
    canvas->drawCircle(220.0F, 180.0F, 96.0F, paint);

    paint.setColor(kRectangleColor);
    canvas->drawRoundRect({330.0F, 108.0F, 540.0F, 252.0F}, 24.0F, 24.0F, paint);

    SkPixmap pixels;
    if (!surface->peekPixels(&pixels)) {
        std::cerr << "Failed to access the raster surface pixels.\n";
        return false;
    }
    if (pixels.getColor(0, 0) != kBackgroundColor ||
        pixels.getColor(220, 180) != kCircleColor ||
        pixels.getColor(435, 180) != kRectangleColor) {
        std::cerr << "The rendered pixels did not match the expected lesson output.\n";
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
        std::cerr << "Usage: hello_skia OUTPUT.png\n";
        return 2;
    }
    return draw_and_encode(argv[1]) ? 0 : 1;
}
