# Animaciones GLB de axel

axel se carga desde `src/res/models/axel/axel.glb`. El cargador
registra cada clip de animación incluido dentro de ese archivo; no necesita
archivos GLB separados. Los nombres internos con guiones bajos se presentan
como nombres legibles con espacios, por ejemplo `Run_Female` como `Run Female`.

Los clips quedan integrados así:

- `Idle A`: reposo automático.
- `Walk Large`: caminar por defecto; `Walk Injured`: alternar con `I`.
- `Run Female`: correr con Shift.
- `Jump 2`: saltar con Space.
- `Death A` / `Spin Death`: `K` / `X`.
- `Interact`, `Open Door`, `Pray`, `Reject`, `Salute`: `E`, `O`, `P`, `R`, `H`.
- `Sit Ground Crying`, `Sit Ground Idle`, `Sleeping`: `C`, `B`, `Z`.
- Mantener `1` reproduce `Spell Simple Enter` y despues `Spell Simple Idle`
  en bucle; al soltarlo reproduce `Spell Simple Exit`. El clip combinado
  `Spell Simple Shoot` no se usa en esta secuencia. El jugador no se desplaza ni
  salta durante el conjuro; el control se libera al terminar `Spell Simple Exit`.
- El conjuro mantiene delante de la mano derecha un sello anime low-poly:
  circulos concentricos, estrella/pentagrama, runas, destellos y particulas de
  fuego oscuro violeta/purpura. Se desvanece al soltar `1`.
  `MagicSpellEffect` se puede reutilizar en otro actor llamando a `cast()` al
  comenzar y `release()` al terminar; actualiza su ancla con la posicion de la
  mano animada para que el efecto la siga.
- `Tired Hunched`, `Yes`, `Zombie Rise`: `T`, `Y`, `U`.

Las animaciones de acción se reproducen al pulsar su tecla; los estados en bucle
se pueden interrumpir caminando o iniciando otra acción. También se pueden
activar por nombre con `axel::playOneShotAnimation`, por ejemplo
`playOneShotAnimation("Pray")`.

Los clips de caminar y correr del GLB son in-place, sin avance horizontal de
raíz. Por eso el desplazamiento del jugador se calibra a 2.4 unidades/s al
caminar y 4.1 unidades/s al correr, en proporción a los ciclos de los clips;
Space conserva el movimiento de salto existente.

Cuando se sustituya el modelo, conserva los nombres de clip que usa
`src/game/characters/player/axel.cpp`, o actualiza su tabla de registro
para que coincida con los nombres del nuevo GLB.
