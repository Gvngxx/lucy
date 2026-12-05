# Compilar en Linux

## Requisitos del sistema

En Debian o Ubuntu, actualiza primero el índice de paquetes y luego instala las
herramientas y cabeceras que el proyecto necesita:

```sh
sudo apt-get update
sudo apt-get install build-essential cmake git pkg-config libmagick++-dev \
  libglew-dev libglm-dev xorg-dev libglu1-mesa-dev
```

`apt-get update` descarga los índices desde los repositorios configurados.
Si se omite en una instalación nueva o con índices vacíos/desactualizados,
`apt-get install` puede responder `Unable to locate package` aunque el nombre
del paquete sea válido. Si el error continúa después de actualizar, comprueba
que los repositorios de la versión de Debian/Ubuntu estén habilitados y que
haya conexión de red. En Ubuntu también puede ser necesario habilitar el
componente `universe` antes de repetir `apt-get update`.

## Obtener el código y compilar

Al clonar, usa `--recursive` para descargar los submódulos requeridos y el
submódulo noVNC:

```sh
git clone --recursive https://github.com/Tomius/LoD.git
cd LoD
make JOBS=4
./bin/Game
```

Para un clon que ya existe, inicializa sus submódulos con:

```sh
git submodule sync --recursive
git submodule update --init --recursive
```

Las bibliotecas de Assimp, Bullet, FreeType, SDL2 e ImageMagick++ se construyen
desde las fuentes versionadas en `thirdparty/`. OpenGL, GLEW, GLM y las
dependencias del sistema X11 siguen siendo requisitos del host.

## Ejecutar en navegador con noVNC

`make web` inicia el juego dentro de un display virtual y lo publica mediante
noVNC. Además de los requisitos de compilación, instala estas herramientas en
Debian o Ubuntu:

```sh
sudo apt-get update
sudo apt-get install xvfb x11vnc tigervnc-tools mesa-utils iproute2 python3
git submodule update --init --recursive
make web
```

Reenvía el puerto `6080` como privado en VS Code y abre `/vnc.html`. Si el
launcher informa que faltan comandos, instala el paquete correspondiente; por
ejemplo, `Xvfb` viene en `xvfb` y `glxinfo` en `mesa-utils`.

No escribas `make JOBS= 4`: el espacio deja `JOBS` vacío y `4` se interpreta
como otro objetivo. Usa `make JOBS=4`. Además, `&&` solo ejecuta `make` si el
comando anterior terminó correctamente; si falla `apt-get install`, la
compilación no llega a iniciarse.

## Errores de configuración

Si `.build/CMakeCache.txt` pertenece a otra ruta de checkout, el `Makefile`
detecta el conflicto y usa otro directorio (por ejemplo, `.build-lucy`) sin
borrar los artefactos anteriores. También puedes elegir uno manualmente:

```sh
make BUILD_DIR=.build-local JOBS=4
```

Para seguir usando explícitamente una ruta de build que tenga una caché vieja,
elimina primero ese directorio de build y vuelve a ejecutar `make`; esto borra
los artefactos generados allí.
