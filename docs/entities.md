# Entities

Every entity in a scene's World tree is a field of the scene struct. Every entity has a
`transform` and a `pose`; an entity without other components is a `SceneEntity`:

```c
typedef struct SceneEntity {
    SceneTransform transform;
    ScenePose pose; /* from the last _update_poses or _draw */
} SceneEntity;
```

An entity with more components has a struct type with only the fields those components
need, named after them. `scene_common.h` has one for each combination the project uses:

| Type name has | Fields | From |
|---|---|---|
| `Sprite` | `sprite`, `visible` | a sprite (with **Export** ticked) |
| `Collider` | `collider` | a collider |
| `Body` | `body` | a rigidbody or a collider, with physics on |
| `Platformer` | `platformer` | a platformer controller (see [Physics](physics.md)) |

For example, a sprite with a collider, with physics on:

```c
typedef struct SceneSpriteColliderBodyEntity {
    union {
        SceneEntity entity;
        struct {
            SceneTransform transform;
            ScenePose pose;
        };
    };
    SceneSprite sprite;
    SceneCollider collider;
    b2BodyId body;
    bool visible; /* false: its sprite isn't drawn */
} SceneSpriteColliderBodyEntity;
```

The C11 anonymous union lets you use `e.transform` and `e.pose` directly, and gives you
`e.entity`, the same two fields as a `SceneEntity`. Use it for code that takes any entity:

```c
static void nudge(SceneEntity *e, Vector2 by) {
    e->transform.position.x += by.x;
    e->transform.position.y += by.y;
}

nudge(&level.player.entity, (Vector2){4.0f, 0.0f});
```

## Transforms and poses

**`transform`** is what you set in the editor, relative to the entity's parent:

```c
typedef struct SceneTransform {
    Vector2 position;
    float rotation;              /* degrees */
    Vector2 scale;
    bool ignore_parent_rotation; /* e.g. a health bar that shouldn't spin with its character */
    bool ignore_parent_scale;
} SceneTransform;
```

**`pose`** is where the entity ends up in the scene, after its parents and the World
transform: `position`, `rotation` and `scale`.

- **When poses update:** `scene_<name>_draw` recomputes every pose before drawing. After
  changing transforms, call `scene_<name>_update_poses` if you read poses before the next
  draw.
- **The World root:** the scene's `world` transform moves, rotates and zooms the whole
  scene, e.g. for camera movement or screen shake.
- **Scale and sizes:** `scale` multiplies the sizes of the entity's components without
  changing them: `sprite.size` and `collider.size` (and `offset`) stay as set in the editor,
  and are multiplied by `pose.scale` when drawn or placed. A circle collider's `radius` is
  multiplied by the larger of the two scales. Children multiply their scale by their
  parent's, unless `ignore_parent_scale` is set.
- **Scale and physics:** a Box2D body's shape is made from the entity's scale once, in
  `scene_<name>_init`. Changing `transform.scale` later resizes the drawn sprite but not the
  body's shape. See [Physics](physics.md#moving-bodies).

```c
level.platform.transform.position.x += 60.0f * GetFrameTime(); /* children follow */
level.world.position = (Vector2){(float)GetRandomValue(-4, 4), 0.0f}; /* screen shake */
```

## Drawing your own things

Between `scene_begin()` and `scene_end()`, raylib draws in scene coordinates, so
anything drawn at an entity's pose lands where the editor shows it, at any window size:

```c
scene_begin();
scene_level_draw(&level);
scene_draw_entity_texture(background, level.bg, WHITE);
scene_draw_entity_texture_rec(sheet, frames[frame], level.player, WHITE);
scene_end();
```

`scene_draw_entity_texture` stretches a texture over an entity's sprite: it moves, rotates
and scales with the entity, and a negative scale mirrors it. The `_rec` version draws part of
a texture, e.g. a frame of a sprite sheet. They work with any entity that has a sprite.
`scene_draw_texture(texture, pose, size, tint)` and `scene_draw_texture_rec` do the same for
any pose and size, e.g. a collider's box or an entity without a sprite. raylib's own `DrawTexture` calls place a texture's top-left corner at the
point you give, while a pose's position is the entity's centre.

**The World transform** moves entities' poses, not your own draw calls: with the World moved
or zoomed (camera movement, screen shake), `DrawCircle(0, 0, ...)` stays at the window's
centre. To follow the World, draw at an entity's pose, or place your point with
`scene_child_pose()` from the World's pose:

```c
const ScenePose world = scene_child_pose(SCENE_POSE_IDENTITY, level.world);
const ScenePose p = scene_child_pose(world, (SceneTransform){.position = {100.0f, 0.0f}, .scale = {1.0f, 1.0f}});
DrawCircleV(p.position, 10.0f * p.scale.x, RED); /* 100 units right of the origin, moving with the World */
```

**Hiding the placeholder:** set `visible = false` (e.g. right after `init`) to draw your own
art instead of the sprite; its size stays available for `scene_draw_entity_texture`. To leave
an entity out of the export altogether, untick its checkbox under its name in the editor
("Preview only"): it stays in the editor and Play's preview, and so does everything that
follows it.

**A point attached to an entity**, e.g. a muzzle 20 units in front of a turret:

```c
const ScenePose muzzle = scene_child_pose(level.turret.pose, (SceneTransform){.position = {20.0f, 0.0f}, .scale = {1.0f, 1.0f}});
```

## Sprites

`sprite` has a `size` (before scaling) and a `tint`; its shape (rectangle, circle or
triangle) is fixed at export. It's centred on the entity's position and scaled with it.
`scene_draw_rectangle`, `scene_draw_circle` and `scene_draw_triangle` draw any sprite at any
pose.

## Colliders

A collider is a box, a circle or a triangle, centred at `offset` from the entity's
position (before scaling). Its `shape` says which:

| `shape` | Uses | Placed |
|---|---|---|
| `SCENE_COLLIDER_BOX` | `size` | scaled with the entity |
| `SCENE_COLLIDER_TRIANGLE` | `size` | in that box, its tip at the top centre (like a triangle sprite) |
| `SCENE_COLLIDER_CIRCLE` | `radius` | times the larger of the entity's scales, so it stays round |

`scene_box()` places a box collider (or the box around a triangle) in the scene:

```c
typedef struct SceneBox {
    Vector2 center;
    Vector2 size;   /* scaled */
    float rotation; /* degrees */
} SceneBox;

SceneBox scene_box(ScenePose pose, Vector2 offset, Vector2 size);
```

```c
/* Grass tiles along the top of the ground's collider. */
const SceneBox ground = scene_box(level.ground.pose, level.ground.collider.offset, level.ground.collider.size);
float x;
for (x = ground.center.x - ground.size.x / 2.0f; x < ground.center.x + ground.size.x / 2.0f; x += 32.0f) {
    DrawTextureV(grass, (Vector2){x, ground.center.y - ground.size.y / 2.0f - 32.0f}, WHITE);
}

/* Any box, rotated, with raylib: */
DrawRectanglePro((Rectangle){ground.center.x, ground.center.y, ground.size.x, ground.size.y},
                 (Vector2){ground.size.x / 2.0f, ground.size.y / 2.0f}, ground.rotation, BROWN);

/* Or a texture stretched over it: */
scene_draw_texture_box(dirt_tex, ground, WHITE);
```

- **Without physics:** colliders are exported with physics off too, so they work as plain
  level geometry: platforms, trigger areas, spawn zones.
- **With physics:** the collider is also the shape of the entity's Box2D body. See
  [Physics](physics.md).
- **A sprite's area:** `scene_box(e.pose, (Vector2){0, 0}, e.sprite.size)`.
