#ifndef LEARNSKIA_PATHS_CURVES_SCENE_H_
#define LEARNSKIA_PATHS_CURVES_SCENE_H_

class SkCanvas;
class SkPixmap;

namespace learnskia::paths {

inline constexpr int kSceneWidth = 960;
inline constexpr int kSceneHeight = 720;

void draw_scene(SkCanvas* canvas);
bool verify_scene(const SkPixmap& pixels);

}  // namespace learnskia::paths

#endif  // LEARNSKIA_PATHS_CURVES_SCENE_H_
