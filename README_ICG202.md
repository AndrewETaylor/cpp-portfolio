# ICG202 — Introduction to Computer Graphics (C++ / OpenGL)

Five programs covering the graphics pipeline from first principles. Three run
purely on the CPU (and are verified working — see `samples/`); two use modern
OpenGL 3.3 and need a display to render.

| # | File | GPU? | What it demonstrates |
|---|------|------|----------------------|
| 1 | `src/01_software_rasteriser.cpp` | No | Bresenham lines + barycentric triangle fill into a pixel buffer. The pipeline by hand. |
| 2 | `src/02_hello_triangle.cpp` | Yes | VBO/VAO, vertex+fragment shaders, a textured quad. The modern-OpenGL starting point. |
| 3 | `src/03_transform_playground.cpp` | Yes | Interactive translate/rotate/scale via GLM matrices. |
| 4 | `src/04_ray_tracer.cpp` | No | **Flagship.** Ray-sphere intersection, Phong shading, hard shadows. |
| 5 | `src/05_image_processing.cpp` | No | Greyscale, box blur, Sobel edge detection on a loaded image. |

`samples/` holds real output from #1, #4, and #5 so you can see the target result.

## 1. Install dependencies

**Linux (Debian/Ubuntu):**
```bash
sudo apt update
sudo apt install build-essential cmake libglfw3-dev libglew-dev libglm-dev
```

**macOS (Homebrew):**
```bash
brew install cmake glfw glew glm
```

**Windows (vcpkg):**
```powershell
vcpkg install glfw3 glew glm
# then configure with: -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake
```

The `stb_image` / `stb_image_write` headers are already bundled in `external/`,
so there is nothing to install for those.

## 2. Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

All five targets were confirmed to build with GCC 13 + CMake 3.28. If GLFW/GLEW
aren't found, CMake still builds the three CPU targets and warns about the rest.

## 3. Run

```bash
cd build

# CPU programs (write PNG files):
./rasteriser                                  # -> rasteriser_output.png
./raytracer                                   # -> raytracer_output.png
./imgproc raytracer_output.png edges out.png  # greyscale | blur | edges

# OpenGL programs (open a window):
./hello_triangle    # textured quad; drop a texture.png in assets/ to customise
./transform         # arrows=move  Q/E=rotate  W/S=scale  Space=reset  Esc=quit
```

## Notes

- The CPU trio was compiled, run, and visually verified. The two OpenGL programs
  were compiled and linked against real GLFW/GLEW/GLM but can only render on a
  machine with a display/GPU.
- `02_hello_triangle` loads `assets/texture.png` if present, otherwise it
  generates a procedural checkerboard so it always has something to show.
