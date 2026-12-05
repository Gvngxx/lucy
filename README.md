# Greyhaven

Prototipo educativo de supervivencia isometrica, construido con C++ y OpenGL.

![Captura del juego](screenshot.png)

> El proyecto incluye recursos de terceros. Consulta sus licencias y
> atribuciones antes de redistribuirlos.

## Linux

### Compilar en Debian o Ubuntu

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake git pkg-config \
  libmagick++-dev libglew-dev xorg-dev libglu1-mesa-dev

git clone --recursive https://github.com/Gvngxx/lucy.git
cd lucy
make JOBS=4
```

Assimp, Bullet, FreeType, SDL2, GLFW e ImageMagick++ se construyen desde las
fuentes incluidas en `thirdparty/`. GLM tambien esta incluido en el repositorio.

### Ejecutar una build ya compilada en Arch Linux

En una instalacion base de Arch, instala las bibliotecas de ejecucion, los
componentes X11 y un controlador OpenGL compatible. `imagemagick` instala las
bibliotecas de codecs que necesita el motor:

```bash
sudo pacman -Syu
sudo pacman -S --needed gcc-libs glew libglvnd mesa imagemagick \
  libx11 libxrandr libxinerama libxi libxcursor libxxf86vm \
  xorg-server xorg-xinit
```

`mesa` sirve para controladores Intel/AMD y el renderizado por software. Para
NVIDIA, instala en su lugar el controlador correspondiente y `nvidia-utils`.
Si ya tienes un escritorio grafico, no necesitas iniciar X manualmente.

### Ejecutar

Desde la raiz del proyecto, dentro de una sesion grafica:

```bash
./bin/Game
```

En una instalacion sin escritorio, inicia el juego directamente en X:

```bash
startx ./bin/Game
```

La ejecucion necesita `bin/Game`, `bin/libEngine.so` y los recursos en `src/`.
Tambien requiere bibliotecas dinamicas del sistema (OpenGL/GLEW, X11, C/C++) y
las bibliotecas de codecs usadas por ImageMagick. El controlador grafico debe
soportar OpenGL 4.3. Para comprobar si faltan bibliotecas:

```bash
ldd bin/Game | grep "not found"
```

## Windows

La compilacion y el paquete portable se preparan desde la terminal **MSYS2
UCRT64**. Instala MSYS2 y ejecuta:

```bash
pacman -Syu
pacman -S --needed git zip mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja \
  mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-glew \
  mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-assimp \
  mingw-w64-ucrt-x86_64-bullet mingw-w64-ucrt-x86_64-freetype \
  mingw-w64-ucrt-x86_64-imagemagick mingw-w64-ucrt-x86_64-SDL2

git clone --recursive https://github.com/Gvngxx/lucy.git
cd lucy
bash scripts/build-windows.sh
```

El paquete queda en `dist/windows/` y el archivo comprimido en
`dist/windows.zip`. Ejecuta `.\dist\windows\Game.exe` desde PowerShell o abre
`dist/windows/Game.exe` desde el Explorador. El paquete incluye los DLL del
entorno UCRT64 y los modulos de ImageMagick; el equipo necesita un controlador
grafico compatible con OpenGL 4.3.

## Controles

- **WASD:** movimiento; **Shift:** correr; **Espacio:** saltar.
- **Rueda del raton**, `=` o `-`: zoom.
- **F3:** alternar ASCII/3D sin pixelación; **F:** iniciar/avanzar diálogo con
  Silvia; **F6:** cambiar idioma; **F9:** alternar Echo Vision.
- **Escape:** pausa y ajustes.

## Mas informacion

- [Guias del proyecto](docs/README.md)
- [Compilacion en Linux](docs/BUILD_LINUX.md)
- [Portabilidad](docs/PORTABILITY.md)
- [Cambios recientes](CHANGELOG.md)

Arboles de *Konserian Highlands* via OpenGameArt. El proyecto tambien utiliza
Blender, Maya y World Machine durante la creacion de recursos.
