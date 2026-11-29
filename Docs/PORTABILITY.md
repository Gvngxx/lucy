# Portabilidad y versiones ligeras

## Ejecutar fuera de Codespaces

`bin/Game` es una aplicación Linux nativa, no una página web. Para mover el
juego a otra computadora se necesita una build para el sistema operativo y la
arquitectura de destino, junto con `src/`, `libEngine.so`, las dependencias
dinámicas y un controlador compatible con OpenGL. No depende de una conexión a
Codespaces una vez que ese paquete está instalado.

El navegador no puede ejecutar un `.exe` o ELF local desde un archivo HTML:
esa tricción evita que una página web lance programas arbitrarios. noVNC es
solo un cliente remoto para una sesión gráfica que ya corre en un host. El
lanzador `scripts/run-game-novnc.sh` usa la página oficial incluida en
`vendor/noVNC`; sirve la UI con noVNC y no requiere archivos locales en
`web/novnc/`.

El repositorio todavía no produce una build WebAssembly. Para tener una página
que ejecute el juego sin un host remoto habría que portar el backend gráfico a
WebGL 2, adaptar GLFW/input y sustituir o portar las dependencias nativas de
Assimp, ImageMagick, Bullet y SDL. Un HTML suelto no puede reemplazar ese
trabajo ni hacer que el juego funcione offline.

## Geometría y rendimiento

Las esferas procedurales usan 8 anillos y 12 segmentos por defecto (192
triángulos en vez de 432); se pueden especificar otros valo al construirlas.
El generador del bosque crea menos instancias y limita el render a 700 unidades;
las sombras de árboles solo se generan dentro de 80 unidades.

La escena principal usa una caja de depuración de 12 triángulos, que ya es una
repentación mínima de un cubo. Ayumi usa una malla esquelética; reducirla de
forma agiva o simplificarla como una malla estática puede romper pesos,
huesos y animaciones, así que requiere una versión LOD preparada desde el
proyecto 3D y validada con todos los clips.

## Versionado de builds

La versión del juego está en `src//version` como `MAJOR.MINOR.PATCH`,
inicializada en `0.13.2`. Después de enlazar correctamente el ejecutable `Game`,
CMake incrementa PATCH y copia los recursos (incluida la versión nueva) a
`bin/src/`. Una compilación que no vuelve a enlazar `Game` no modifica la
versión;

## PSP y consolas antiguas

No se genera un ejecutable PSP desde la build actual. Esta depende de OpenGL de
escritorio y GLFW; PSP requiere su SDK y un backend distinto basado en GU,
además de adaptar entrada, memoria y recursos. No hay un toolchain PSP
configurado en este repositorio. La build tampoco es compatible con PS1; esa
plataforma tiene límites de memoria y hardware incompatibles con este motor y
requeriría un port y contenido diseñados específicamente para ella.
