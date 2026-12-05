# UI, menús e input

## UI que ya existe

Los componentes viven en `src/engine/gui/`:

- `Label`: texto FreeType, posición, alineación, tamaño y color.
- `Box`: panel con fondo, borde y etiqueta opcional.
- `Button`: `Box` con hover de mouse y callbacks al hacer clic izquierdo.

La escena recorre sus componentes con `render2DAll()` después de la escena 3D
y del compositor retro (modo ASCII o 3D/VHS). Por eso los menús/HUD quedan
encima del mundo.

## Crear un botón con acción

Un `Button` se añade como hijo de un `GameObject` (por ejemplo, la escena o un
componente menú). `addPsCallback` acepta una función:

```cpp
auto* emotes = addComponent<engine::gui::Button>(
    glm::vec2(0.0f, -0.55f), glm::vec2(0.22f, 0.07f), L"Emotes",
    glm::vec4(0.20f, 0.32f, 0.25f, 1.0f),
    glm::vec4(1.0f));
emotes->addPsCallback([this]() {
  openEmoteMenu();
});
```

El botón obtiene hover y clic del sistema de eventos existente. Para teclado,
añade un `keyAction` al componente dueño y comprueba `action == GLFW_PS` para
evitar repetir la acción mientras se mantiene la tecla. Llama al método base
si también debe conservar atajos generales de la escena.

## Crear un menú reutilizable

Implementa el menú como un `GameObject` y compónlo con `Box`, `Label` y
`Button`. El constructor crea el panel y sus opciones; callbacks comunican la
selección al personaje/escena. Mantén en la escena un puntero al componente
menú para abrirlo/cerrarlo.

El recorrido base de `GameObject` visita a todos sus hijos; `set_enabled()` no
filtra actualmente el recorrido de render/input. Para ocultar una UI de forma
segura hoy, implementa un componente menú que delegue explícitamente los
eventos solo cuando sea visible (sobcribiendo `render2DAll`,
`mouseMovedAll` y `mouseButtonPsedAll`), o crea/elimina el componente al
abrir/cerrar. Si se implementa una política general de `enabled`, debe cubrir
de forma consistente update, render, input y ize; no asumas que el flag ya
oculta los componentes.

Un menú de emotes puede mostrar un botón por animación registrada. Su callback
llama `Ayumi::playOneShotAnimation("Dance")`, `"Wave"`, etc. El mismo patrón
sirve para pausa, inventario, diálogo o ajustes sin acoplar la GUI al rig.

## Pausa y opciones de Greyhaven

En la escena principal, **Escape** abre/cierra el menú de pausa. Al abrirlo se
detienen las actualizaciones de juego y los pasos de Bullet, mientras el frame
3D ya existente permanece visible detrás de un filtro VHS suave con tinte
violeta, viñeta, scanlines y tracking. Los timers se sincronizan al reanudar
para evitar un salto de tiempo. **Backspace**, **Delete** o el botón **UME**
también cierran el menú;
ninguna de esas teclas termina el proceso.

Las opciones aparecen en un panel centrado con una entrada animada. Los botones
ponden con una transición gradual al pasar el cursor y agrupan los controles,
los ajustes ASCII y la depuración en un solo lugar. La esquina superior derecha
solo conserva el acceso **OPTIONS/UME**.

El panel muestra el mapeo actual:

| Entrada | Acción |
| --- | --- |
| WASD | Mover al jugador |
| Shift | Correr |
| Space | Saltar |
| `=` / `-` o rueda del mouse | Acercar / alejar la cámara isométrica |
| F3 | Alternar ASCII y vista 3D/VHS sin pixelación |
| F | Avanzar o cerrar una conversación activa |
| Y / N | Elegir sí o no durante una pregunta del diálogo |
| Mantener Alt izquierdo | Mostrar el inventario; al soltarlo se oculta |
| Alt izquierdo + 1 / 2 | Mover el objeto entre bolsillos |
| Alt izquierdo + Q | Soltar en el suelo el objeto del bolsillo derecho |
| F6 | Cambiar el idioma de los diálogos (inglés/español/portugués) |
| Clic derecho | Abrir acciones del terreno y de objetos cercanos (incluye hablar con Silvia si está a rango) |
| F9 | Alternar Echo Vision |
| Escape | Abrir/cerrar pausa |
| Backspace / Delete | Reanudar desde el menú |

Mantén **Alt izquierdo** para mostrar el inventario de dos bolsillos; el juego
se pausa mientras lo mantienes y se reanuda al soltarlo. Recoger la llave con
**Get key** ocupa un bolsillo disponible. Si ambos están llenos, la llave
permanece en el mundo.

Los botones del panel centrado controlan estos ajustes:

- **BG ON/OFF** conserva o elimina el color del escenario que sirve de fondo
  para cada celda ASCII.
- **BOLD ON/OFF** aumenta la cobertura de los trazos del glifo.
- **DBG ON/OFF** muestra el panel de diagnóstico del motor; arrástralo desde
  su encabezado y muévelo por la pantalla.
- **OPTIONS/UME** abre o cierra la pausa.

El panel de depuración muestra FPS medidos, versión, versión OpenGL, posición
del jugador y cámara, timers, tamaño del buffer ASCII y estado de las opciones.
Los valo de posición se capturan durante el update principal para no leer
el estado de Bullet mientras su hilo está ejecutándose; el texto se actualiza
también durante la pausa.

## Teclado, mouse y mando

`engine::GameObject` expone callbacks virtuales como `keyAction`,
`mouseButtonPsed`, `mouseMoved` y `mouseScrolled`; `Scene` los distribuye
recursivamente. Sobcribe solo los que necesita tu componente. Ejemplo:

```cpp
void MainScene::keyAction(int key, int scancode, int action, int mods) {
  engine::Scene::keyAction(key, scancode, action, mods);
  if (key == GLFW_KEY_LEFT_ALT && action == GLFW_PRESS) {
    setInventoryOpen(true);
  } else if (key == GLFW_KEY_LEFT_ALT && action == GLFW_RELEASE) {
    setInventoryOpen(false);
  }
}
```

`engine::InputManager` ya centraliza el mando SDL: `movement()` (stick
izquierdo), `camera()` (stick derecho), `runPsed()` y `jumpPsed()`.
Detecta automáticamente mandos compatibles Xbox y PlayStation. No existe aún
un mapeo genérico de botones de mando para “interactuar/confirmar/cancelar”; si
se necesita, añade esas acciones a `InputManager` con estados de flanco de
subida, como `jumpPsed()`, y define una asignación SDL documentada.

No consultes `glfwGetKey` para una acción que deba ser portable a mando: usa o
extiende `InputManager`. Para UI de mouse, reutiliza `Button`; para navegación
de menú con mando/teclado, el menú debe mantener índice seleccionado y
consumir acciones semánticas.
