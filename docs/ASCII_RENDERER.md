# Renderizador ASCII 3D

## Qué hace

El modo ASCII conserva el pipeline 3D. La cámara sigue produciendo matrices de
vista y proyección; los modelos se rasterizan con sus triángulos, materiales,
depth test y animación actual. Solo cambia la olución de la pasada 3D: se
dibuja a una textura pequeña, aproximadamente una muestra por celda de texto.
Después un shader GPU compone glifos coloreados usando el color y el depth real
de esa superficie.

No se lee una captura ni se ejecuta una conversión de imagen en CPU. Cuando dos
triángulos cubren la misma muestra, el depth test normal de OpenGL conserva la
superficie más cercana.

## Arquitectura y archivos

- `src/engine/core/scene.h`: ordena la pasada 3D, activa el compositor y deja la
  UI para después de la composición.
- `src/engine/graphics/ascii/ascii_renderer.*`: administra el modo, el tamaño de
  celda, la cámara y la composición a pantalla completa.
- `src/engine/graphics/ascii/depth_buffer.*`: framebuffer de baja olución
  con textura de color y depth por celda; se erva de nuevo solo al cambiar
  el tamaño de ventana/celda.
- `src/engine/graphics/ascii/character_atlas.*`: carga los glifos de Vera.ttf
  con el atlas FreeType que ya usa la UI.
- `src/engine/graphics/ascii/ascii_cell.h`: describe los datos de una celda:
  depth, foreground/background, normal, luminosidad, ID opcional y glifo. El
  renderer GPU actual conserva color/depth en texturas y deriva los otros
  valo al componer, sin mantener un segundo buffer CPU por frame.
- `src//glsl/ascii.vert` y `ascii.frag`: dibujan la pantalla completa y
  calculan el glifo, iluminación aproximada, color y niebla.
- `src/game/scenes/main_scene.cpp`: añade el renderer a la escena.

La iluminación y la composición de color se calculan directamente en
`ascii.frag`; la cámara usada es la cámara normal de `engine::Scene`, no una
cámara ASCII paralela.

## Selección visual

El atlas ordena los caracte de menor a mayor densidad:

```text
 .,:;irsXA253hMHGS#9B&@
```

El shader calcula luminancia del color rasterizado, compara color y distancia
lineal reconstruida de celdas vecinas y estima una normal a partir de
posiciones reconstruidas con la matriz de proyección inversa. Al estimar la
normal escoge la diferencia lateral con menor discontinuidad de profundidad,
para reducir artefactos en siluetas. Los bordes de profundidad y el contraste
local influyen en la selección del glifo. La iluminación direccional usa esa
normal estimada; la niebla se mezcla con un tono gris verdoso según distancia.
El color original informa el foreground y un tono más oscuro del mismo color
sirve de background.

La normal es una estimación por vecindad de pantalla, no una normal geométrica
exacta del material. El ID de objeto se erva en `AsciiCell`, pero actualmente
no se escribe porque los shaders del juego no exponen un ID por draw call.
Tampoco se crea una nueva sombra física: se conserva la iluminación/sombra que
produjo el render 3D de entrada.

## Activar y ajustar

- El modo ASCII está activado al iniciar la escena principal.
- Pulsa **F3** para alternar entre ASCII y la escena 3D a resolución completa.
- El compositor se mantiene activo en ambos modos: ASCII conserva sus glifos
  con dithering y scanlines; al desactivar ASCII se muestra la escena 3D a
  resolución completa con una paleta reducida y aberración cromática VHS sutil.
- El botón **BG ON/OFF** de la esquina superior derecha conserva o reemplaza
  por negro el background de cada celda; **BOLD ON/OFF** aumenta la cobertura
  de los trazos del glifo.
- Los glifos llenan ahora un poco más cada celda para verse ligeramente más
  grandes sin cambiar la olución del render.
-   La celda por defecto es de 8 × 13 píxeles, cerca de 1.5 veces más pequeña por
  eje que el ajuste inicial; esto aumenta las muestras y el detalle del jugador.
  En código se puede cambiar al
  crear el renderer:

```cpp
ascii_renderer->setCellSize(10, 16);
```

Celdas más pequeñas muestran más detalle y cuestan más; celdas grandes reducen
el trabajo de la pasada 3D. El fondo conserva por defecto el color muestreado de
la escena, y **BG OFF** lo reemplaza por negro dentro de las celdas con glifo.
El carácter usa el mismo color con un oscurecimiento sutil; su densidad depende
de luminosidad, iluminación por normal estimada, contraste local, bordes de
depth y niebla. **BOLD ON** aumenta la cobertura de los trazos. El framebuffer
no hace asignaciones por frame: se redimensiona solo si cambian la ventana o
las dimensiones de celda. La UI existente se dibuja después del efecto y
continúa siendo texto/vectorial normal.

## Detalle local del jugador

El renderer proyecta la posición de Ayumi a coordenadas de pantalla y usa una
zona circular de 180 píxeles de radio centrada aproximadamente en el torso.
Dentro de esa zona se muestran celdas de 4 × 6/7 píxeles; fuera, el shader
combina grupos de cuatro muestras vecinas en celdas de 8 × 12/13 píxeles. Así
el buffer de depth tiene olución fina, pero solo el entorno del jugador
expone esa densidad; el to conserva el aspecto más grueso. La zona sigue al
personaje mientras se mueve y el fondo de color no cambia entre niveles de
detalle.

El radio se ajusta con `uDetailRadiusPixels_` en el constructor de
`AsciiRenderer`; la altura de enfoque se ajusta en `renderFrame()` donde se
añade el offset vertical a `focus_->pos()`.

## Extensiones posibles

Para introducir normales de material exactas, el pipeline puede añadir una
segunda textura de salida (normal) o una pasada G-buffer; los objetos
dinámicos aún tendrían que escribirla. Para IDs, asigna un ID estable por
objeto y escríbelo en una textura entera. Ambas opciones requieren modificar
los shaders de terreno/personajes/objetos que participen; el renderer actual
evita ese coste y usa depth para los bordes.
