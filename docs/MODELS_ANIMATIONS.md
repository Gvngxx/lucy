# Modelos, animaciones e interacciones

La pausa de la escena principal detiene los `update()` de modelos y el paso de
Bullet junto con el to del mundo. Al reanudar se sincronizan los timers, por
lo que los clips retoman desde su pose actual en vez de avanzar durante el
menú.

## Añadir un modelo

1. Prepara el modelo en Blender/Maya y expórtalo a un formato que Assimp pueda
   importar, como Collada `.dae` o glTF binario `.glb`.
2. Para un personaje animado, conserva un rig consistente: las animaciones
   externas deben tener los mismos nombres de huesos y bind pose que el modelo.
   Exporta la malla, materiales/texturas y clips a `src/res/models/<nombre>/`.
3. Usa `engine::MeshRenderer` para una malla estática y
   `engine::AnimatedMeshRenderer` para una malla con esqueleto. Ayumi es la
   implementación funcional de referencia en
   `src/game/characters/player/axel.cpp`:
   carga el modelo, conecta atributos de posición/UV/normal y huesos, configura
   texturas y actualiza la pose. Ayumi se usa temporalmente por defecto; cambia
   `kUseaxelGlb` a `true` para cargar el modelo GLB y sus animaciones GLB.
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
interno estable. `AnimatedMeshRenderer` importa los clips aceptados por Assimp,
incluidos archivos `.glb`; el modelo base y los clips deben compartir el mismo
esqueleto. El perfil GLB de axel, activado con `kUseaxelGlb`, registra
`Stand`, `Walk`, `Run` y saltos desde los archivos GLB de
`src/res/models/axel/`.

Ejemplo para añadir un clip de baile al personaje:

```cpp
mesh_.addAnimation("src/res/models/ayumi/ayumi_dance.dae", "Dance",
                   engine::AnimFlag::None);
```

`AnimFlag::None` hace que no se repita: al terminar, el callback de axel vuelve
a la animación apropiada según esté caminando o quieta. Usa `AnimFlag::Repeat`
para una animación en bucle y `AnimFlag::Interruptable` si quieres permitir que
otra acción la interrumpa.

## NPC Silvia

`MainScene` carga `src/res/models/npc/Silvia.glb` como un NPC junto al jugador.
El modelo incluye sus clips en el mismo GLB: `Clapping`, `Confused`, `Consume`,
`Consume Item`, `Death A`, `Idle Listening`, `Idle ShakeOff`, `Idle Talking`,
`Idle TalkingPhone`, `Reject`, `Walk Female`, `Yes` y `Zombie Rise`. Silvia
empieza en `Idle Listening`; los clips están registrados en
`src/game/characters/npc/silvia.cpp` con los nombres internos de glTF (guiones
bajos donde corresponde).

Para reproducir uno desde la lógica de una escena, conserva el puntero devuelto
por `addComponent<Silvia>()` y llama `playAnimation` con el nombre legible.
`setDefaultAnimation` cambia el idle de retorno; acepta clips en bucle y
`Idle Listening` es el valor inicial:

```cpp
silvia->setDefaultAnimation("Idle Talking");
silvia->playAnimation("Idle Talking");
silvia->playAnimation("Yes");
```

`playDefaultAnimation()` devuelve el personaje al idle configurado. Los clips
de idle y `Walk Female` se repiten; las demás acciones regresan al idle
configurado al terminar. El modelo y las animaciones comparten el mismo
esqueleto porque están dentro del mismo archivo GLB.

## Conversación y localización

Haz clic derecho cerca de Silvia y elige **Talk to Silvia** para iniciar una
charla; cada pulsación de **F** avanza al siguiente turno y la última cierra la
conversación. Durante una pregunta, elige con las teclas **Y/N**. El jugador ejecuta
`Interact`, Silvia mantiene `Idle Talking`, ambos siguen con la cabeza al otro
y el movimiento del jugador se bloquea hasta cerrar el diálogo. Las burbujas
siguen la cabeza del personaje que habla.

`DialogueSystem` guarda la lista de turnos y sus textos en portugués, inglés y
español. El idioma inicial es inglés; **F6** alterna entre inglés, español y
portugués. La lista se puede reemplazar desde código mientras el diálogo está
inactivo:

La conversación con Silvia depende de si el jugador lleva la llave: sin ella
se activa el diálogo de búsqueda con elección **Y/N**; con ella, la primera
charla es una presentación y las siguientes usan un saludo breve.

```cpp
dialogue->setConversation({
    {DialogueSystem::Speaker::Player, L"Bem-vinda.", L"Welcome.",
     L"Bienvenida."},
    {DialogueSystem::Speaker::Silvia, L"Obrigada.", L"Thank you.",
     L"Gracias."},
});
dialogue->setLanguage(DialogueSystem::Language::Português);
```

Cada `Line` indica quién habla y contiene las tres traducciones.
`setConversation` devuelve `false` si el diálogo está activo o la lista está
vacía.

`Line::Choice` define una pregunta con ramas separadas para sí y no. La rama
elegida se inserta en la conversación como un `if/else`. Las teclas **Y/N**
eligen la rama y no inician las animaciones `Yes` o `Reject`.

```cpp
using Line = DialogueSystem::Line;
dialogue->setConversation({
    Line::Choice(
        Line(DialogueSystem::Speaker::Player, L"Sim?", L"Yes?", L"¿Sí?"),
        {Line(DialogueSystem::Speaker::Silvia, L"Sim.", L"Yes.", L"Sí.")},
        {Line(DialogueSystem::Speaker::Silvia, L"Não.", L"No.", L"No.")}),
});
```

La API `axel::playOneShotAnimation(name, transition)` inicia una acción
registrada sin que la lógica de caminar la reemplace en el siguiente frame:

```cpp
axel->playOneShotAnimation("Dance", 0.18f);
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
