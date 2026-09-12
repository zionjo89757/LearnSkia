cmake_minimum_required(VERSION 3.20)

project(LearnSkia LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT APPLE)
  message(FATAL_ERROR "The initial LearnSkia build currently supports macOS only.")
endif()

set(
  LEARNSKIA_SKIA_DIR
  "${CMAKE_SOURCE_DIR}/third_party/skia"
  CACHE PATH
  "Path to the pinned Skia source checkout"
)
set(
  LEARNSKIA_SKIA_OUT_DIR
  "${LEARNSKIA_SKIA_DIR}/out/LearnSkia"
  CACHE PATH
  "Path to the compatible Skia GN output directory"
)

set(LEARNSKIA_SKIA_LIBRARY "${LEARNSKIA_SKIA_OUT_DIR}/libskia.a")
if(NOT EXISTS "${LEARNSKIA_SKIA_DIR}/include/core/SkCanvas.h")
  message(FATAL_ERROR "Skia headers were not found. Run scripts/bootstrap_macos.sh first.")
endif()
if(NOT EXISTS "${LEARNSKIA_SKIA_LIBRARY}")
  message(FATAL_ERROR "The pinned Skia library was not found. Run scripts/bootstrap_macos.sh first.")
endif()

find_library(APPLICATION_SERVICES_FRAMEWORK ApplicationServices REQUIRED)
find_library(OPENGL_FRAMEWORK OpenGL REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
set(SDL_DISABLE_INSTALL_DOCS ON CACHE BOOL "" FORCE)
set(SDL_AUDIO OFF CACHE BOOL "" FORCE)
set(SDL_CAMERA OFF CACHE BOOL "" FORCE)
set(SDL_DIALOG OFF CACHE BOOL "" FORCE)
set(SDL_GPU OFF CACHE BOOL "" FORCE)
set(SDL_HAPTIC OFF CACHE BOOL "" FORCE)
set(SDL_HIDAPI OFF CACHE BOOL "" FORCE)
set(SDL_JOYSTICK OFF CACHE BOOL "" FORCE)
set(SDL_POWER OFF CACHE BOOL "" FORCE)
set(SDL_SENSOR OFF CACHE BOOL "" FORCE)
set(SDL_TRAY OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG fa2c02bb6e21974a89ea9824bc53c9932abe5f9c
  GIT_PROGRESS TRUE
)
FetchContent_MakeAvailable(SDL3)

add_library(learnskia_skia INTERFACE)
target_include_directories(learnskia_skia INTERFACE "${LEARNSKIA_SKIA_DIR}")
target_link_libraries(
  learnskia_skia
  INTERFACE
    "${LEARNSKIA_SKIA_LIBRARY}"
    "${APPLICATION_SERVICES_FRAMEWORK}"
    "${OPENGL_FRAMEWORK}"
    "${CMAKE_DL_LIBS}"
)

file(
  GLOB LEARNSKIA_PATHOPS_SOURCES
  CONFIGURE_DEPENDS "${LEARNSKIA_SKIA_DIR}/src/pathops/*.cpp"
)
list(LENGTH LEARNSKIA_PATHOPS_SOURCES LEARNSKIA_PATHOPS_SOURCE_COUNT)
if(NOT LEARNSKIA_PATHOPS_SOURCE_COUNT EQUAL 32)
  message(FATAL_ERROR "The pinned Skia PathOps source set changed; review the integration.")
endif()
add_library(learnskia_pathops STATIC ${LEARNSKIA_PATHOPS_SOURCES})
target_include_directories(learnskia_pathops PRIVATE "${LEARNSKIA_SKIA_DIR}")
target_compile_definitions(learnskia_pathops PRIVATE SKIA_IMPLEMENTATION=1)
target_compile_options(learnskia_pathops PRIVATE -fno-exceptions -fno-rtti)
target_link_libraries(learnskia_pathops PUBLIC learnskia_skia)

add_executable(
  hello_skia
  chapters/01_getting_started/01_hello_skia/src/main.cpp
)
target_link_libraries(hello_skia PRIVATE learnskia_skia)

add_library(
  basic_shapes_scene
  STATIC
  chapters/01_getting_started/03_sdl_window_wsi/src/scene.cpp
)
target_include_directories(
  basic_shapes_scene
  PUBLIC chapters/01_getting_started/03_sdl_window_wsi/src
)
target_link_libraries(basic_shapes_scene PUBLIC learnskia_skia)

add_executable(
  basic_shapes
  chapters/01_getting_started/02_canvas_paint_primitives/src/main.cpp
)
target_link_libraries(basic_shapes PRIVATE learnskia_skia)

add_executable(
  basic_shapes_app
  WIN32
  MACOSX_BUNDLE
  chapters/01_getting_started/03_sdl_window_wsi/src/main.cpp
)
target_link_libraries(basic_shapes_app PRIVATE basic_shapes_scene SDL3::SDL3)
set_target_properties(
  basic_shapes_app
  PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "LearnSkia Basic Shapes"
    MACOSX_BUNDLE_GUI_IDENTIFIER "dev.learnskia.basic-shapes"
)

add_library(
  transforms_scene
  STATIC
  chapters/01_getting_started/04_coordinates_transforms_state/src/scene.cpp
)
target_include_directories(
  transforms_scene
  PUBLIC chapters/01_getting_started/04_coordinates_transforms_state/src
)
target_link_libraries(transforms_scene PUBLIC learnskia_skia)

add_executable(
  transforms_headless
  chapters/01_getting_started/04_coordinates_transforms_state/src/headless_main.cpp
)
target_link_libraries(transforms_headless PRIVATE transforms_scene)

add_executable(
  transforms_app
  WIN32
  MACOSX_BUNDLE
  chapters/01_getting_started/04_coordinates_transforms_state/src/main.cpp
)
target_link_libraries(transforms_app PRIVATE transforms_scene SDL3::SDL3)
set_target_properties(
  transforms_app
  PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "LearnSkia Transforms"
    MACOSX_BUNDLE_GUI_IDENTIFIER "dev.learnskia.transforms"
)

add_library(
  paths_scene
  STATIC
  chapters/01_getting_started/05_paths_curves_geometry/src/scene.cpp
)
target_include_directories(
  paths_scene
  PUBLIC chapters/01_getting_started/05_paths_curves_geometry/src
)
target_link_libraries(paths_scene PUBLIC learnskia_skia learnskia_pathops)

add_executable(
  paths_headless
  chapters/01_getting_started/05_paths_curves_geometry/src/headless_main.cpp
)
target_link_libraries(paths_headless PRIVATE paths_scene)

add_executable(
  paths_app
  WIN32
  MACOSX_BUNDLE
  chapters/01_getting_started/05_paths_curves_geometry/src/main.cpp
)
target_link_libraries(paths_app PRIVATE paths_scene SDL3::SDL3)
set_target_properties(
  paths_app
  PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "LearnSkia Paths"
    MACOSX_BUNDLE_GUI_IDENTIFIER "dev.learnskia.paths"
)

set(LEARNSKIA_ARTIFACT_DIR "${CMAKE_BINARY_DIR}/artifacts")
file(MAKE_DIRECTORY "${LEARNSKIA_ARTIFACT_DIR}")

include(CTest)
if(BUILD_TESTING)
  add_test(
    NAME hello_skia_generates_png
    COMMAND hello_skia "${LEARNSKIA_ARTIFACT_DIR}/hello_skia.png"
  )
  add_test(
    NAME hello_skia_png_is_valid
    COMMAND
      "${Python3_EXECUTABLE}"
      "${CMAKE_SOURCE_DIR}/scripts/verify_png.py"
      "${LEARNSKIA_ARTIFACT_DIR}/hello_skia.png"
      640
      360
  )
  set_tests_properties(
    hello_skia_png_is_valid
    PROPERTIES DEPENDS hello_skia_generates_png
  )

  add_test(
    NAME basic_shapes_generates_png
    COMMAND basic_shapes "${LEARNSKIA_ARTIFACT_DIR}/basic_shapes.png"
  )
  add_test(
    NAME basic_shapes_png_is_valid
    COMMAND
      "${Python3_EXECUTABLE}"
      "${CMAKE_SOURCE_DIR}/scripts/verify_png.py"
      "${LEARNSKIA_ARTIFACT_DIR}/basic_shapes.png"
      960
      720
  )
  set_tests_properties(
    basic_shapes_png_is_valid
    PROPERTIES DEPENDS basic_shapes_generates_png
  )

  add_test(
    NAME transforms_generates_png
    COMMAND transforms_headless "${LEARNSKIA_ARTIFACT_DIR}/transforms.png"
  )
  add_test(
    NAME transforms_png_is_valid
    COMMAND
      "${Python3_EXECUTABLE}"
      "${CMAKE_SOURCE_DIR}/scripts/verify_png.py"
      "${LEARNSKIA_ARTIFACT_DIR}/transforms.png"
      960
      720
  )
  set_tests_properties(
    transforms_png_is_valid
    PROPERTIES DEPENDS transforms_generates_png
  )

  add_test(
    NAME paths_generates_png
    COMMAND paths_headless "${LEARNSKIA_ARTIFACT_DIR}/paths.png"
  )
  add_test(
    NAME paths_png_is_valid
    COMMAND
      "${Python3_EXECUTABLE}"
      "${CMAKE_SOURCE_DIR}/scripts/verify_png.py"
      "${LEARNSKIA_ARTIFACT_DIR}/paths.png"
      960
      720
  )
  set_tests_properties(
    paths_png_is_valid
    PROPERTIES DEPENDS paths_generates_png
  )
endif()
