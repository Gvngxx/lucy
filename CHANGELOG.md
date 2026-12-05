# Changelog

## 0.23.44
- Nuevo npc con conversaciones y sistema de toma de deciciones
- Nuevo terreno y modelos de casas
- Sistema de dia noche y nieve 

## 0.13.7

- Corrige el desplazamiento de etiquetas GUI: sus posiciones en píxeles se
  aplican antes de la proyección, haciendo visibles el texto del HUD, botones y
  menú.

## 0.13.6

- Se reorganiza el menú de pausa en un panel centrado que reúne controles,
  ajustes ASCII y depuración.
- Se anima la entrada del panel y la puesta visual al pasar el cursor por
  los botones; el acceso externo queda como botón OPTIONS/UME.

## 0.13.5

- Escape abre un menú de pausa y configuración sin cerrar la aplicación.
- La pausa detiene las actualizaciones del juego y la simulación Bullet; el
  fondo conserva la escena con un filtro monocromo estilo película antigua.
- La pausa también limita el input al menú, evitando acciones de movimiento o
  salto mientras el juego está detenido.
- Se muestran controles, y se añaden botones rápidos para el fondo ASCII, los
  glifos bold y el panel de diagnóstico.
- Se agrega un panel de depuración arrastrable con métricas reales de la escena.
- El compositor ASCII estima normales evitando discontinuidades de profundidad
  y aplica iluminación, contraste local, niebla y color por celda.
- La escena isométrica omite el dibujo del skybox, pero conserva sus datos de
  iluminación ambiental.
- Cada recompilación exitosa de `Game` incrementa el parche de versión.
