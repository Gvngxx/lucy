# World building

Static environments are assembled from model instances rather than one
GameObject per prop. `engine::mesh::StaticModelBatch` loads each model path
once per batch, retains its texture and mesh buffers, and draws only instances
whose bounds intersect the camera frustum.

```cpp
auto* models =
    addComponent<engine::mesh::StaticModelBatch>("src/res/terrain");
models->addInstance(
    "src/res/terrain/neightborhood/Models/building-type-a.glb",
    glm::vec3(24.0f, ground_height, 36.0f),
    90.0f,                       // yaw in degrees
    glm::vec3(8.0f));            // world scale
```

The optional directory is searched by texture filename only when the path
stored in a model cannot be found. This supports model packs whose external
textures live in a shared directory.

Keep world layout separate from rendering code. A world/level component can
own a model batch, describe placements as data, and add collision bodies for
the models that should block movement. Position models at the terrain height;
the sample `Neighborhood` does this for every placement and adds approximate
static box collisions to houses.

The sample neighborhood is assembled in
[`src/game/world/neighborhood.cpp`](../src/game/world/neighborhood.cpp) from
the Kenney City Kit Suburban assets in
`src/res/terrain/neightborhood/Models/`. It lays out two rows of houses facing
the street, with sidewalks and individual stone walks connecting the sidewalk
to each front door. The assets are CC0; see the included `License.txt`.

`engine::graphics::GrassRenderer` adds animated low-poly grass to the terrain.
The neighborhood registers exclusion areas for houses and paved surfaces. Grass
uses layered wind motion and remains animated in the ASCII post-process, while
the player leaves trails in the snow on the ground. `engine::graphics::Snowfall`
and the weather helpers run on a repeating 24-minute game day: dawn starts
clear, snow falls through the day, the ground clears by dusk, and darkness and
fog build at night.

The two houses on the negative-X side are rotated 90 degrees with their paths
and entrance points aligned to the new orientation. The separate interior scene
is assembled from the Kenney Interior Kit in
`src/res/terrain/inside/Models/`, with matching fallback textures in `Side/`.
The neighborhood tracks front-door positions so the player can use the
contextual house action; entering requires Silvia's key and leaving returns to
the neighborhood with the player's inventory and conversation progress intact.

To extend the layout, add a placement to the neighborhood definition and use
the asset's model path, world position, yaw and scale. Add a collision body
only when the prop should physically block the player. Repeated paths and
decorative assets reuse the same loaded mesh within the batch.
