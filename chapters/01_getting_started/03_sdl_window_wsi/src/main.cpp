#include "scene.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkColorType.h"
#include "include/core/SkImageInfo.h"
#include "include/core/SkSurface.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <iostream>
#include <memory>

namespace {

using WindowPtr = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>;
using RendererPtr = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>;
using TexturePtr = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;

struct SdlQuitter {
    ~SdlQuitter() { SDL_Quit(); }
};

bool report_sdl_error(const char* operation) {
    std::cerr << operation << ": " << SDL_GetError() << '\n';
    return false;
}

bool ensure_texture(SDL_Renderer* renderer,
                    int pixel_width,
                    int pixel_height,
                    TexturePtr* texture,
                    int* texture_width,
                    int* texture_height) {
    if (*texture && *texture_width == pixel_width && *texture_height == pixel_height) {
        return true;
    }

    TexturePtr replacement(SDL_CreateTexture(renderer,
                                             SDL_PIXELFORMAT_RGBA32,
                                             SDL_TEXTUREACCESS_STREAMING,
                                             pixel_width,
                                             pixel_height),
                           SDL_DestroyTexture);
    if (!replacement) {
        return report_sdl_error("SDL_CreateTexture failed");
    }
    if (!SDL_SetTextureBlendMode(replacement.get(), SDL_BLENDMODE_NONE)) {
        return report_sdl_error("SDL_SetTextureBlendMode failed");
    }

    *texture = std::move(replacement);
    *texture_width = pixel_width;
    *texture_height = pixel_height;
    return true;
}

bool draw_frame(SDL_Renderer* renderer,
                TexturePtr* texture,
                int* texture_width,
                int* texture_height) {
    int pixel_width = 0;
    int pixel_height = 0;
    if (!SDL_GetRenderOutputSize(renderer, &pixel_width, &pixel_height)) {
        return report_sdl_error("SDL_GetRenderOutputSize failed");
    }
    if (pixel_width <= 0 || pixel_height <= 0) {
        return true;
    }
    if (!ensure_texture(renderer,
                        pixel_width,
                        pixel_height,
                        texture,
                        texture_width,
                        texture_height)) {
        return false;
    }

    void* pixels = nullptr;
    int pitch = 0;
    if (!SDL_LockTexture(texture->get(), nullptr, &pixels, &pitch)) {
        return report_sdl_error("SDL_LockTexture failed");
    }

    bool draw_succeeded = false;
    {
        const SkImageInfo image_info = SkImageInfo::Make(
                pixel_width, pixel_height, kRGBA_8888_SkColorType, kPremul_SkAlphaType);
        const sk_sp<SkSurface> surface =
                SkSurfaces::WrapPixels(image_info, pixels, static_cast<size_t>(pitch));
        if (surface) {
            SkCanvas* canvas = surface->getCanvas();
            const SkScalar fit_scale = std::min(
                    static_cast<SkScalar>(pixel_width) /
                            learnskia::basic_shapes::kSceneWidth,
                    static_cast<SkScalar>(pixel_height) /
                            learnskia::basic_shapes::kSceneHeight);
            const SkScalar offset_x =
                    (pixel_width - learnskia::basic_shapes::kSceneWidth * fit_scale) * 0.5F;
            const SkScalar offset_y =
                    (pixel_height - learnskia::basic_shapes::kSceneHeight * fit_scale) * 0.5F;
            canvas->translate(offset_x, offset_y);
            canvas->scale(fit_scale, fit_scale);
            learnskia::basic_shapes::draw_scene(canvas);
            draw_succeeded = true;
        }
    }
    SDL_UnlockTexture(texture->get());

    if (!draw_succeeded) {
        std::cerr << "SkSurfaces::WrapPixels failed.\n";
        return false;
    }
    if (!SDL_RenderTexture(renderer, texture->get(), nullptr, nullptr)) {
        return report_sdl_error("SDL_RenderTexture failed");
    }
    if (!SDL_RenderPresent(renderer)) {
        return report_sdl_error("SDL_RenderPresent failed");
    }
    return true;
}

bool should_quit(const SDL_Event& event) {
    return event.type == SDL_EVENT_QUIT ||
           (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE);
}

}  // namespace

int main(int, char**) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        report_sdl_error("SDL_Init failed");
        return 1;
    }
    SdlQuitter sdl_quitter;

    SDL_Window* raw_window = nullptr;
    SDL_Renderer* raw_renderer = nullptr;
    constexpr SDL_WindowFlags kWindowFlags =
            SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (!SDL_CreateWindowAndRenderer("LearnSkia - Canvas and Paint",
                                     learnskia::basic_shapes::kSceneWidth,
                                     learnskia::basic_shapes::kSceneHeight,
                                     kWindowFlags,
                                     &raw_window,
                                     &raw_renderer)) {
        report_sdl_error("SDL_CreateWindowAndRenderer failed");
        return 1;
    }

    WindowPtr window(raw_window, SDL_DestroyWindow);
    RendererPtr renderer(raw_renderer, SDL_DestroyRenderer);
    TexturePtr texture(nullptr, SDL_DestroyTexture);
    int texture_width = 0;
    int texture_height = 0;

    if (!draw_frame(renderer.get(), &texture, &texture_width, &texture_height)) {
        return 1;
    }

    bool running = true;
    while (running) {
        SDL_Event event;
        if (!SDL_WaitEvent(&event)) {
            report_sdl_error("SDL_WaitEvent failed");
            return 1;
        }

        do {
            if (should_quit(event)) {
                running = false;
            }
        } while (running && SDL_PollEvent(&event));

        if (running &&
            !draw_frame(renderer.get(), &texture, &texture_width, &texture_height)) {
            return 1;
        }
    }

    return 0;
}
