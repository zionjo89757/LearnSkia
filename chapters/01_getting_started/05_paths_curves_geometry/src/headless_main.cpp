#include "scene.h"

#include "include/core/SkImageInfo.h"
#include "include/core/SkPixmap.h"
#include "include/core/SkStream.h"
#include "include/core/SkSurface.h"
#include "include/encode/SkPngEncoder.h"

#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: paths_headless OUTPUT.png\n";
        return 2;
    }
    const SkImageInfo info = SkImageInfo::MakeN32Premul(
            learnskia::paths::kSceneWidth, learnskia::paths::kSceneHeight);
    const sk_sp<SkSurface> surface = SkSurfaces::Raster(info);
    if (!surface) {
        std::cerr << "Failed to create the paths raster surface.\n";
        return 1;
    }
    learnskia::paths::draw_scene(surface->getCanvas());

    SkPixmap pixels;
    if (!surface->peekPixels(&pixels) || !learnskia::paths::verify_scene(pixels)) {
        std::cerr << "The paths scene did not match its expected pixels.\n";
        return 1;
    }
    SkFILEWStream output(argv[1]);
    if (!output.isValid() || !SkPngEncoder::Encode(&output, pixels, {})) {
        std::cerr << "Failed to write the paths PNG.\n";
        return 1;
    }
    return 0;
}
