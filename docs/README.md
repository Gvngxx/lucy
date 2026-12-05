# Guías de desarrollo

Estas guías describen el código existente del proyecto y cómo ampliarlo sin
reemplazar el motor 3D:

- [Renderizador ASCII 3D](./ASCII_RENDERER.md): pipeline GPU, depth por celda,
  glifos, colo y controles.
- [Modelos, animaciones e interacciones](./MODELS_ANIMATIONS.md): importar
  modelos, registrar animaciones y disparar acciones al interactuar.
- [UI, menús e input](./UI_AND_INPUT.md): construir una pantalla, botones,
  menús reutilizables, pausa y conectar teclado/mouse/mando.
- [Compilar en Linux](./BUILD_LINUX.md): instalar dependencias, inicializar
  submódulos y resolver errores comunes de APT y CMake.

Compila desde la raíz con `make`; la primera compilación construye las
dependencias fijadas de `thirdparty/` y puede tardar varios minutos. El
ejecutable queda en `bin/Game` y el motor en `bin/libEngine.so`. El build usa
dos trabajos por defecto; puedes cambiarlo con `make JOBS=4`.

Para una instalación limpia o si APT no encuentra paquetes, sigue la guía de
[compilación en Linux](./BUILD_LINUX.md).

El menú de pausa se abre con Escape. El mundo y Bullet se congelan, pero la
escena se sigue dibujando bajo un filtro VHS violeta suave; Escape, Backspace,
Delete o UME vuelven al juego. Los botones de la esquina superior derecha controlan
el fondo ASCII, el grosor de glifos y el panel de diagnóstico arrastrable.

Haz clic derecho cerca de Silvia y elige **Talk to Silvia** para conversar;
**F** avanza o cierra la conversación. **F6** cambia los diálogos entre inglés
(predeterminado), español y portugués.

La versión inicial de esta automatización es `0.13.2`, almacenada en
`src//version`. Cada compilación que vuelve a enlazar `Game` incrementa el
parche y copia la nueva versión junto a los recursos; una compilación sin
cambios no aumenta el número. Consulta [CHANGELOG](../CHANGELOG.md).
