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

bool sdl_error(const char* operation) {
    std::cerr << operation << ": " << SDL_GetError() << '\n';
    return false;
}

bool draw_frame(SDL_Renderer* renderer,
                TexturePtr* texture,
                int* texture_width,
                int* texture_height) {
    int width = 0;
    int height = 0;
    if (!SDL_GetRenderOutputSize(renderer, &width, &height)) {
        return sdl_error("SDL_GetRenderOutputSize failed");
    }
    if (width <= 0 || height <= 0) {
        return true;
    }

    if (!*texture || *texture_width != width || *texture_height != height) {
        TexturePtr replacement(SDL_CreateTexture(renderer,
                                                 SDL_PIXELFORMAT_RGBA32,
                                                 SDL_TEXTUREACCESS_STREAMING,
                                                 width,
                                                 height),
                               SDL_DestroyTexture);
        if (!replacement ||
            !SDL_SetTextureBlendMode(replacement.get(), SDL_BLENDMODE_NONE)) {
            return sdl_error("Creating the streaming texture failed");
        }
        *texture = std::move(replacement);
        *texture_width = width;
        *texture_height = height;
    }

    void* pixels = nullptr;
    int pitch = 0;
    if (!SDL_LockTexture(texture->get(), nullptr, &pixels, &pitch)) {
        return sdl_error("SDL_LockTexture failed");
    }

    bool drawn = false;
    {
        const SkImageInfo info = SkImageInfo::Make(
                width, height, kRGBA_8888_SkColorType, kPremul_SkAlphaType);
        const sk_sp<SkSurface> surface =
                SkSurfaces::WrapPixels(info, pixels, static_cast<size_t>(pitch));
        if (surface) {
            SkCanvas* canvas = surface->getCanvas();
            const SkScalar scale = std::min(
                    static_cast<SkScalar>(width) / learnskia::paths::kSceneWidth,
                    static_cast<SkScalar>(height) / learnskia::paths::kSceneHeight);
            canvas->translate((width - learnskia::paths::kSceneWidth * scale) * 0.5F,
                              (height - learnskia::paths::kSceneHeight * scale) * 0.5F);
            canvas->scale(scale, scale);
            learnskia::paths::draw_scene(canvas);
            drawn = true;
        }
    }
    SDL_UnlockTexture(texture->get());

    if (!drawn) {
        std::cerr << "SkSurfaces::WrapPixels failed.\n";
        return false;
    }
    if (!SDL_RenderTexture(renderer, texture->get(), nullptr, nullptr) ||
        !SDL_RenderPresent(renderer)) {
        return sdl_error("Presenting the paths scene failed");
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
        sdl_error("SDL_Init failed");
        return 1;
    }
    SdlQuitter quitter;

    SDL_Window* raw_window = nullptr;
    SDL_Renderer* raw_renderer = nullptr;
    constexpr SDL_WindowFlags kFlags =
            SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (!SDL_CreateWindowAndRenderer("LearnSkia - Paths and Geometry",
                                     learnskia::paths::kSceneWidth,
                                     learnskia::paths::kSceneHeight,
                                     kFlags,
                                     &raw_window,
                                     &raw_renderer)) {
        sdl_error("SDL_CreateWindowAndRenderer failed");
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
            sdl_error("SDL_WaitEvent failed");
            return 1;
        }
        do {
            running = !should_quit(event);
        } while (running && SDL_PollEvent(&event));

        if (running &&
            !draw_frame(renderer.get(), &texture, &texture_width, &texture_height)) {
            return 1;
        }
    }
    return 0;
}
