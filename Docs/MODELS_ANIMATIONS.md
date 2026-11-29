# Modelos, animaciones e interacciones

La pausa de la escena principal detiene los `update()` de modelos y el paso de
Bullet junto con el to del mundo. Al reanudar se sincronizan los timers, por
lo que los clips retoman desde su pose actual en vez de avanzar durante el
menú.

## Añadir un modelo

1. Prepara el modelo en Blender/Maya y expórtalo a un formato que Assimp pueda
   importar (el personaje actual usa Collada `.dae`).
2. Para un personaje animado, conserva un rig consistente: las animaciones
   externas deben tener los mismos nomb de huesos y bind pose que el modelo.
   Exporta la malla, materiales/texturas y clips a `src//models/<nombre>/`.
3. Usa `engine::MeshRenderer` para una malla estática y
   `engine::AnimatedMeshRenderer` para una malla con esqueleto. Ayumi es la
   implementación funcional de referencia en
   `src/game/characters/ayumi.cpp`: carga el modelo, conecta atributos de
   posición/UV/normal y huesos, configura texturas y actualiza la pose.
4. Crea un `GameObject` para el modelo y añádelo con
   `scene->addComponent<MiObjeto>()`. Su `Transform` controla posición, rotación
   y escala. Para que otros objetos puedan acercarse/interactuar, guarda una
   referencia al componente en la escena o implementa un componente de
   interacción común.
5. Si el activo depende de texturas, verifica rutas y mayúsculas/minúsculas en
   Linux. Los recursos se copian junto al juego bajo `src/`.

No basta con cambiar la ruta `.dae`: una clase animada debe configurar los
atributos de hueso y subir la pose al shader. Toma la configuración de Ayumi
como plantilla en vez de asumir que una malla estática reproducirá animaciones.

## Colisiones y física del jugador

`MainScene` crea un mundo Bullet, un plano estático para el terreno plano y un
collider de caja para el cubo. `BulletCharacterBody` añade al jugador una
cápsula dinámica (radio `0.4`, altura `1.8`, masa `65`), gravedad y CCD. El
componente de movimiento conserva la rotación y el root motion de las
animaciones, pero envía su velocidad horizontal a Bullet; el salto y el flip
ajustan la velocidad vertical. El cuerpo sincroniza su posición de vuelta al
`Transform` del personaje después del paso de física.

Para un obstáculo estático nuevo, añade `engine::BulletStaticBody` con una
forma Bullet (`btBoxShape`, `btSphehape`, etc.) y su posición mundial. Para
objetos que no usan Bullet, el fallback anterior usa
`GameObject::collisionBounds`/`forEachCollisionSurface` con cajas axis-aligned;
no repenta exactamente una malla irregular ni sustituye un collider Bullet.

## Crear y cargar una animación

En Blender, anima el mismo rig del modelo, aplica/valida las transformaciones y
exporta el clip. En el constructor del personaje registra la ruta y un nombre
interno estable. Ayumi ya registra `Stand`, `Walk`, `Run` y saltos con
`mesh_.addAnimation(...)`.

Ejemplo para añadir un clip de baile al personaje:

```cpp
mesh_.addAnimation("src//models/ayumi/ayumi_dance.dae", "Dance",
                   engine::AnimFlag::None);
```

`AnimFlag::None` hace que no se repita: al terminar, el callback de Ayumi vuelve
a la animación apropiada según esté caminando o quieta. Usa `AnimFlag::Repeat`
para una animación en bucle y `AnimFlag::Interruptable` si quie permitir que
otra acción la interrumpa.

La API `Ayumi::playOneShotAnimation(name, transition)` inicia una acción
registrada sin que la lógica de caminar la reemplace en el siguiente frame:

```cpp
ayumi->playOneShotAnimation("Dance", 0.18f);
```

Devuelve `false` si el nombre está vacío, el personaje está saltando o la
animación actual no permite interrupción. Registra el clip antes de llamarla.
Para una nueva clase de personaje, implementa la misma separación entre
locomoción y acción temporal en su `update()`, y vuelve a locomoción en el
callback de fin.

## Interacción “E delante del objeto”

El engine actual tiene `Transform`, callbacks de teclado y animaciones, pero
no tiene un sistema genérico de raycast/interactables. Para una primera
interacción, guarda punteros a Ayumi y al objeto en `MainScene` y comprueba
distancia horizontal más el producto punto entre el frente del jugador y la
dirección al objeto:

```cpp
void MainScene::tryInteract() {
  const glm::vec3 player = ayumi_->transform()->pos();
  const glm::vec3 target = crate_->transform()->pos();
  const glm::vec2 to_target(target.x - player.x, target.z - player.z);
  const float distance = glm::length(to_target);
  if (distance > 3.5f || distance < 0.001f) return;

  const glm::vec2 forward(ayumi_->transform()->forward().x,
                          ayumi_->transform()->forward().z);
  if (glm::dot(glm::normalize(forward), glm::normalize(to_target)) < 0.65f) {
    return;
  }
  ayumi_->playOneShotAnimation("Dance");
}
```

Llama `tryInteract()` al recibir `GLFW_KEY_E` con `action == GLFW_PS` en
`MainScene::keyAction`, después de invocar `engine::Scene::keyAction(...)`.
Esta comprobación usa alcance y cono frontal, no colisión física. Para muchos
objetos, reemplázala por componentes `Interactable` con radio, callback y
prioridad; el objeto seleccionado puede ser el más cercano que pase el cono.

Los punteros de ese ejemplo son referencias no propietarias: la escena sigue
siendo dueña de los componentes. No guardes un puntero a un componente después
de eliminarlo.
