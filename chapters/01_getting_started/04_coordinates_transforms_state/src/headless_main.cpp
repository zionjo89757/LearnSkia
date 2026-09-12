#include "scene.h"

#include "include/core/SkImageInfo.h"
#include "include/core/SkPixmap.h"
#include "include/core/SkStream.h"
#include "include/core/SkSurface.h"
#include "include/encode/SkPngEncoder.h"

#include <iostream>

namespace {

bool draw_and_encode(const char* output_path) {
    const SkImageInfo image_info = SkImageInfo::MakeN32Premul(
            learnskia::transforms::kSceneWidth, learnskia::transforms::kSceneHeight);
    const sk_sp<SkSurface> surface = SkSurfaces::Raster(image_info);
    if (!surface) {
        std::cerr << "Failed to create the transforms raster surface.\n";
        return false;
    }

    learnskia::transforms::draw_scene(surface->getCanvas());

    SkPixmap pixels;
    if (!surface->peekPixels(&pixels)) {
        std::cerr << "Failed to access the transforms raster pixels.\n";
        return false;
    }
    if (!learnskia::transforms::verify_scene(pixels)) {
        std::cerr << "The transforms scene did not match its expected pixels.\n";
        return false;
    }

    SkFILEWStream output(output_path);
    if (!output.isValid()) {
        std::cerr << "Failed to open output file: " << output_path << '\n';
        return false;
    }
    if (!SkPngEncoder::Encode(&output, pixels, {})) {
        std::cerr << "Failed to encode the transforms scene as PNG.\n";
        return false;
    }
    return true;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: transforms_headless OUTPUT.png\n";
        return 2;
    }
    return draw_and_encode(argv[1]) ? 0 : 1;
}
