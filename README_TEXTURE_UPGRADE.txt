# BACKROOMS – Level 0 Texture Upgrade

This package contains the existing BACKROOMS project with a texture-mapping upgrade.

## Added
- `assets/textures/wallpaper.bmp` – aged yellow wallpaper
- `assets/textures/carpet.bmp` – dirty beige carpet
- `assets/textures/ceiling.bmp` – off-white ceiling panels
- `assets/textures/light.bmp` – fluorescent diffuser

## Updated
- `src/main.cpp`: added a small uncompressed 24-bit BMP texture loader, UV coordinates, texture setup, and textured maze surfaces.
- `assets/shaders/basic.vert`: passes texture coordinates to the fragment shader.
- `assets/shaders/basic.frag`: samples the selected environment texture while retaining room lighting and the player flashlight.
- `include/Maze.h`: removed an unused private declaration.

No additional library is required. The loader uses the existing OpenGL/GLAD setup.

## Build on Windows (PowerShell)
Open PowerShell in your BACKROOMS project folder and run:

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\BACKROOMS.exe
```

Keep the `assets` folder beside the executable's source project as before. CMake defines `BACKROOMS_ASSET_DIR` to the project's `assets` directory.

## Notes
- The generated BMP textures are 256x256, uncompressed 24-bit BMP files.
- Textures are loaded once during startup, not every frame.
- Existing maze generation, movement, sprinting, mouse look, collision, and flashlight controls are retained.
- The uploaded build directory was intentionally excluded from this source package. CMake will regenerate it on the user's computer.
