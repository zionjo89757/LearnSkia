#ifndef LEARNSKIA_COORDINATES_TRANSFORMS_SCENE_H_
#define LEARNSKIA_COORDINATES_TRANSFORMS_SCENE_H_

class SkCanvas;
class SkPixmap;

namespace learnskia::transforms {

inline constexpr int kSceneWidth = 960;
inline constexpr int kSceneHeight = 720;

void draw_scene(SkCanvas* canvas);
bool verify_scene(const SkPixmap& pixels);

}  // namespace learnskia::transforms

#endif  // LEARNSKIA_COORDINATES_TRANSFORMS_SCENE_H_
