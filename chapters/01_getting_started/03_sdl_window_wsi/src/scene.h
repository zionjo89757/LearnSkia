#ifndef LEARNSKIA_SDL_WINDOW_SCENE_H_
#define LEARNSKIA_SDL_WINDOW_SCENE_H_

class SkCanvas;

namespace learnskia::basic_shapes {

inline constexpr int kSceneWidth = 960;
inline constexpr int kSceneHeight = 720;

void draw_scene(SkCanvas* canvas);

}  // namespace learnskia::basic_shapes

#endif  // LEARNSKIA_SDL_WINDOW_SCENE_H_
