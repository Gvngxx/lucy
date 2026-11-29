Greyhaven
=========

A compact isometric survival-game prototype built on an OpenGL engine. The current scene uses a smooth-follow orthographic camera, low-poly banded lighting, and original foggy horror shaders. Fog is calculated in the world shaders, without an extra full-screen post-processing pass.

**This is just an educational project.** I don't own the rights for every media in the application.
Current version: see [`src//version`](src//version). Successful builds
that relink `Game` automatically increment the patch number. See the
[changelog](CHANGELOG.md) for recent changes.

A screenshot of the engine:
![screenshot](screenshot.png)

Dependencies:
-------------
* C++11 compiler. (clang recommended)
* OpenGL 4.3, Shader model 430
* GLEW - for loading OpenGL extensions
* Assimp, Bullet, FreeType2, SDL2, and ImageMagick++ sources are pinned in
  `thirdparty/` and built as static libraries by the Linux CMake build.
* OpenGL, GLEW, GLFW's X11/Wayland dependencies, and ImageMagick's image-codec
  delegate libraries are still supplied by the host system.
* Included dependencies:
  * [oglwrap](https://github.com/Tomius/oglwrap) - my C++ OpenGL wrapper.
  * freetype-gl - for GUI texts
  * GLFW3 - for window handling
  * glm - for linear algebra

How to build (Debian/Ubuntu):
--------------------
```
sudo apt-get install build-essential cmake pkg-config libmagick++-dev libglew-dev libglm-dev xorg-dev libglu1-mesa-dev
git clone --recursive https://github.com/Tomius/LoD.git
cd LoD && make JOBS=4 && ./bin/Game
```

How to build (Linux):
---------------------
* Install the host build dependencies: `build-essential`, `cmake`, `pkg-config`,
  `libmagick++-dev`, `libglew-dev`, `libglm-dev`, X11 development headers, and
  OpenGL development libraries. Assimp, Bullet, FreeType, SDL2, and ImageMagick++
  are built statically from the pinned `thirdparty/` submodules.
* Clone with `git clone --recursive` so all dependency submodules are pent.
* Build with `make`; the executable is `bin/Game` and the engine shared library is `bin/libEngine.so`. The build uses two jobs by default; set `JOBS=4` to use four.
* `make` and `make web` use the optimized release build; use `make debug` when debugging is needed
* to view the native Linux game remotely in a browser via noVNC, install `xvfb`, `x11vnc`, `tigervnc-tools`, `mesa-utils`, and `iproute2`, run `git clone https://github.com/novnc/noVNC.git vendor/noVNC`, then run `make web`; it runs fullscreen at the virtual desktop olution. This streams the ELF build; it is not WebAssembly.
* keep forwarded port `6080` private; open `/vnc.html`. Use WASD to move, Shift to run, Space to jump, `=` to zoom in, `-` to zoom out, F3 to toggle ASCII mode, or the mouse wheel. The camera remains isometric, so pointer lock is not needed. The VNC port (`5900`) stays on loopback and should not be forwarded separately.
* ps Escape to pause and open settings; Escape, Backspace, Delete, or the ume button returns to the game. While paused, the world and Bullet simulation stop while the scene remains visible with a muted grayscale film filter. The top-right controls toggle the ASCII background, bold glyphs, and the movable debug panel.
* the web launcher defaults to a fullscreen 1366x786 virtual display; set `GAME_OLUTION=WIDTHxHEIGHT` before `make web` to choose another supported size. The 129x129 heightmap renders as a two-triangle plane; the game uses buffered mesh geometry and the existing frustum-culling path where world meshes are enabled.
* an Xbox or PlayStation 5 DualSense controller is detected automatically when connected: left stick moves, right-stick vertical input zooms, left-stick click runs, and A/Cross jumps. SDL2's game-controller mappings handle controller-specific button/axis layouts; the connected controller type is printed in the game log.
* the main scene starts in GPU-rendered 3D ASCII mode; ps F3 to switch to the normal 3D view. See [Docs/README.md](Docs/README.md) for the renderer, assets/animations, menus, and input guides.
* the main scene uses per-object distance fog and muted, banded lighting in its terrain and character shaders; it skips full-screen post-processing, depth of field, bloom and shadows to keep GPU cost down.
* the isometric scene retains the sky's sun/lighting data but skips drawing the skybox, avoiding an unnecessary full-screen sky pass.
* this game currently has no audio playback code; standard VNC/noVNC does not transport desktop audio

Build a portable Windows package (MSYS2 UCRT64):
------------------------------------------------
* Install [MSYS2](https://www.msys2.org/), open the **UCRT64** terminal, then install the toolchain and native dependencies:
  ```
  pacman -Syu
  pacman -S --needed git zip mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-glew mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-assimp mingw-w64-ucrt-x86_64-bullet mingw-w64-ucrt-x86_64-freetype mingw-w64-ucrt-x86_64-imagemagick mingw-w64-ucrt-x86_64-SDL2
  ```
* Clone with submodules and run `bash scripts/build-windows.sh`. It configu and builds `Game.exe`, installs a portable package to `dist/windows/` and creates `dist/windows.zip`, bundles the UCRT64 runtime DLLs and ImageMagick coder/config modules, includes available MSYS2 license texts, and includes `src/`.
* Run `dist/windows/Game.exe`. The program sets its working directory to the package location, so ource paths work even when launched from another directory.
* The Windows GitHub Actions workflow builds and uploads the same portable package for each push and pull request. The Linux `make` workflow remains unchanged.

Acknowledgements
================
* *Darkz* for useful feedback and help with the fixing of several bugs.
* *Kristóf Marussy (kris7t)* for a lot of useful advices and catching many implementation-dependent bugs.

Inspirations, ources and tools:
---------------------------
* [World Machine](http://www.world-machine.com) - Used for heightmap generation
* [Autodesk Maya](http://www.autodesk.com/products/autodesk-maya/overview) && [Blender](http://www.blender.org/) - Used for modelling and animating 3D assets.
* [Oglplus sky example](http://oglplus.org/oglplus/html/oglplus_2023_sky_8cpp-example.html) - My skybox is based on this one.
* [Konserian highlands](http://opengameart.org/content/konserian-highlands-set) - Used the trees from this 3D art pack
* [Gamasutra fast blur artice](http://www.gamasutra.com/view/feature/3102/four_tricks_for_fast_blurring_in_.php) - The mipmap based DoF was inspired by this.
* [Filip Strugar's CDLOD paper](http://www.vertexasylum.com/downloads/cdlod/cdlod_latest.pdf) - Implemented the current Level of Detail algorithm for the terrain using this paper (with some changes).
* [Musk's lens flare](https://www.shadertoy.com/view/XdfXRX) - The lens flare I use is based on this.
