# API reference

`scene_manager.h` includes everything: `scene_common.h` and every scene's header.

## Per scene: `generated/<name>.h`

For a scene `<name>` with struct type `<Name>Scene` (e.g. `hud` → `HudScene`):

| Member | |
|---|---|
| `SceneTransform world` | the World root |
| `Scene...Entity <entity>` | one per entity, in drawing order; its type has the fields of its components |
| `SceneUIElement <element>` | one per UI element, parents first |
| `Rectangle ui_canvas`, `float ui_scale` | scenes with UI: the Canvas in window pixels and pixels per canvas unit, from the last `_update_ui` |
| `const Font *ui_font` | scenes with labels or text boxes: their font, NULL for raylib's default |
| `b2WorldId physics_world`, `float physics_time` | scenes with physics bodies |

| Function | When the scene has it |
|---|---|
| `void scene_<name>_init(<Name>Scene *s)` | always |
| `void scene_<name>_update_poses(<Name>Scene *s)` | entities |
| `void scene_<name>_draw(<Name>Scene *s)` | entities |
| `void scene_<name>_update_ui(<Name>Scene *s)` | UI elements |
| `void scene_<name>_draw_ui(<Name>Scene *s)` | UI elements |
| `void scene_<name>_step(<Name>Scene *s, float dt)` | physics bodies |
| `void scene_<name>_deinit(<Name>Scene *s)` | physics bodies |

## SceneManager: `generated/scene_manager.h`

| | |
|---|---|
| `SceneId` | `SCENE_ID_<NAME>` per scene, then `SCENE_ID_COUNT` |
| `SceneManager` | one member per scene (named after it), and `int current` |
| `SCENE_ID_START` | the scene to start in: the first scene |
| `scene_manager_init(m, first)` | initialises every scene, shows `first` |
| `scene_manager_update(m, dt)` | the current scene's physics |
| `scene_manager_draw(m)` | the current scene |
| `scene_manager_draw_ui(m)` | the current scene's UI |
| `scene_manager_deinit(m)` | frees what the scenes' init created |

## Screen scaling: `generated/scene_common.h`

| | |
|---|---|
| `SCENE_DESIGN_WIDTH`, `SCENE_DESIGN_HEIGHT` | the design resolution |
| `Camera2D scene_camera(void)` | the camera `scene_begin` uses, for the project's scale mode |
| `void scene_begin(void)`, `void scene_end(void)` | draw in scene coordinates in between |
| `Rectangle scene_ui_canvas(void)` | the Canvas in window pixels |
| `float scene_ui_scale(Rectangle canvas)` | window pixels per canvas unit |

## Entities

| Type | Fields |
|---|---|
| `SceneTransform` | `position`, `rotation` (degrees), `scale`, `ignore_parent_rotation`, `ignore_parent_scale` |
| `ScenePose` | `position`, `rotation`, `scale` |
| `SceneSprite` | `size` (before scaling), `tint` |
| `SceneColliderShape` | `SCENE_COLLIDER_BOX`, `SCENE_COLLIDER_CIRCLE`, `SCENE_COLLIDER_TRIANGLE` |
| `SceneCollider` | `shape`, `offset`, `size` (box and triangle, before scaling), `radius` (circle), `is_trigger`, `density`, `friction`, `restitution` |
| `SceneEntity` | `transform`, `pose`: an entity without other components |
| `Scene[Sprite][Collider][Body][Platformer]Entity` | `transform`, `pose`, `entity` (both as a `SceneEntity`), then `sprite` and `visible`, `collider`, `body`, `platformer` as named; one type for each combination the project uses |
| `SceneBox` | `center`, `size`, `rotation` |

| | |
|---|---|
| `SCENE_POSE_IDENTITY` | position 0, rotation 0, scale 1 |
| `ScenePose scene_child_pose(ScenePose parent, SceneTransform t)` | where a child with local transform `t` ends up |
| `SceneBox scene_box(ScenePose pose, Vector2 offset, Vector2 size)` | a box at an entity, in the scene |
| `void scene_draw_rectangle(SceneSprite sprite, ScenePose pose)` | also `scene_draw_circle`, `scene_draw_triangle` |
| `void scene_draw_texture(Texture2D texture, ScenePose pose, Vector2 size, Color tint)` | a texture stretched over a box of `size` centred on the pose, e.g. an entity's sprite |
| `void scene_draw_texture_rec(Texture2D texture, Rectangle source, ScenePose pose, Vector2 size, Color tint)` | the same with part of a texture (a sprite sheet frame) |
| `void scene_draw_texture_box(Texture2D texture, SceneBox box, Color tint)` | a texture stretched over a box, e.g. a collider's from `scene_box`; also `scene_draw_texture_box_rec` with a source rectangle |
| `scene_draw_entity_texture(texture, entity, tint)` | macro: `scene_draw_texture` over an entity's sprite (any entity type with a sprite) |
| `scene_draw_entity_texture_rec(texture, source, entity, tint)` | macro: the same with part of a texture; put a `(Rectangle){...}` source in parentheses |

## UI

| Type | Fields |
|---|---|
| `SceneUIRectTransform` | `anchor_min`, `anchor_max`, `pivot`, `position`, `size` |
| `SceneTextAlign` | `SCENE_ALIGN_START`, `SCENE_ALIGN_CENTER`, `SCENE_ALIGN_END` |
| `SceneUILabel` | `text`, `font_size`, `spacing`, `align_h`, `align_v`, `color` |
| `SceneUITextBox` | `text`, `font_size`, `letter_spacing`, `word_spacing`, `line_spacing` (canvas units), `align_h`, `align_v`, `color` |
| `SceneUIElement` | `layout`, `rect` (window pixels), `color`, `label`, `text_box`, `visible` |
| `SceneUIDirection` | `SCENE_UI_HORIZONTAL`, `SCENE_UI_VERTICAL` |
| `SceneUILinearLayout` | `direction`, `spacing`, `padding` (canvas units), `align` |

| | |
|---|---|
| `Rectangle scene_ui_layout(Rectangle parent, SceneUIRectTransform layout, float scale)` | the layout rule |
| `void scene_draw_ui_label(SceneUILabel label, Rectangle rect, float ui_scale, Font font)` | |
| `void scene_draw_ui_text(Font font, const char *text, Rectangle rect, float font_size, float spacing, SceneTextAlign align_h, SceneTextAlign align_v, Color color)` | aligned text, pixel sizes |
| `void scene_draw_ui_text_box(SceneUITextBox text_box, Rectangle rect, float ui_scale, Font font)` | a text box wrapped to `rect` |
| `void scene_draw_ui_wrapped_text(Font font, const char *text, Rectangle rect, float font_size, float letter_spacing, float word_spacing, float line_spacing, SceneTextAlign align_h, SceneTextAlign align_v, Color color)` | text wrapped to `rect`'s width and aligned in it, pixel sizes |
| `void scene_ui_linear_layout(Rectangle parent, SceneUILinearLayout layout, float scale, SceneUIElement *const children[], int count)` | lines `children` up along the layout's axis; hidden ones take no room |

## Physics (when `SCENE_PHYSICS` is 1)

| | |
|---|---|
| `SCENE_PIXELS_PER_METER` | scene units per metre |
| `SCENE_GRAVITY_X`, `SCENE_GRAVITY_Y` | m/s², y down |
| `b2Vec2 scene_to_meters(Vector2 v)`, `Vector2 scene_to_scene_units(b2Vec2 m)` | unit conversion |
| `b2BodyId scene_create_static_box(b2WorldId physics_world, SceneTransform world, Rectangle rect, float friction)` | a static box body covering `rect` (top-left corner and size, scene units) with surface friction `friction`, placed through the World transform `world` |
| `void scene_physics_draw_debug(b2WorldId physics_world, SceneTransform world)` | outlines every shape and joint, coloured by state (Box2D's `b2World_Draw`); between `scene_begin` and `scene_end` |
| `ScenePlatformer` | a platformer controller: `move_speed`, `acceleration`, `air_control`, `jump_height`, `coyote_time`, `jump_buffer`, `jump_cut`, `max_fall_speed`; input `manual_input`, `move`, `jump_pressed`, `jump_held`; state `grounded`, `coyote_left`, `buffer_left`, `rising` |
| `void scene_platformer_update(ScenePlatformer *p, b2BodyId body, float dt)` | moves a platformer character for one frame; called by the scene's `_step` |

`scene_physics_create_world`, `scene_body_def`, `scene_add_collider`,
`scene_physics_advance` and `scene_body_to_entity` are used by the generated scenes.

## Examples

These use a scene `level` (`LevelScene`) with an entity `player` that has a sprite. Poses
are from the last `_draw` or `_update_poses`, so call `scene_level_update_poses(&level)`
first if you read them before drawing.

Two small helpers turn a `SceneBox` into a whole raylib `Rectangle` (top-left corner and
size), first in the scene, then in window pixels, where the UI is drawn:

```c
/* A box as a Rectangle: top-left corner and size, in the scene. Rotation is dropped. */
static Rectangle box_rect(SceneBox b) {
    return (Rectangle){b.center.x - b.size.x / 2.0f, b.center.y - b.size.y / 2.0f, b.size.x, b.size.y};
}

/* A Rectangle in the scene, in window pixels. The camera only moves and zooms, so a
   rectangle stays a rectangle: its corner goes through the camera, its size is zoomed. */
static Rectangle scene_rect_to_window(Rectangle r) {
    const Camera2D camera = scene_camera();
    const Vector2 corner = GetWorldToScreen2D((Vector2){r.x, r.y}, camera);
    return (Rectangle){corner.x, corner.y, r.width * camera.zoom, r.height * camera.zoom};
}
```

### Drawing the scene as it is

The scene's entities, then its UI on top:

```c
BeginDrawing();
ClearBackground(BLACK);
scene_begin();              /* scene coordinates */
scene_level_draw(&level);   /* every entity's sprite, at its pose */
scene_end();
scene_level_draw_ui(&level); /* the UI, in window pixels */
EndDrawing();
```

### Drawing at an entity's place, in the World

Between `scene_begin` and `scene_end`, in scene coordinates. The rectangle is the
entity's sprite area: its pose, with the size scaled by it.

```c
scene_begin();
scene_level_draw(&level);
const SceneBox box = scene_box(level.player.pose, (Vector2){0.0f, 0.0f}, level.player.sprite.size);
const Rectangle rect = box_rect(box); /* x, y, width, height in the scene */
DrawRectangleLinesEx(rect, 2.0f, YELLOW);
scene_end();
```

`rect` leaves out the entity's rotation. To turn with it, draw from the box's centre:

```c
DrawRectanglePro((Rectangle){box.center.x, box.center.y, box.size.x, box.size.y},
                 (Vector2){box.size.x / 2.0f, box.size.y / 2.0f}, box.rotation, YELLOW);
```

For a collider's area instead, pass `level.player.collider.offset` and
`level.player.collider.size`.

### Drawing at an entity's place, on the Canvas

After `scene_end`, raylib draws in window pixels, like the UI. The same rectangle, in window
pixels, e.g. for a UI frame around the player:

```c
scene_end();
scene_level_draw_ui(&level);
const SceneBox box = scene_box(level.player.pose, (Vector2){0.0f, 0.0f}, level.player.sprite.size);
const Rectangle on_window = scene_rect_to_window(box_rect(box)); /* x, y, width, height in pixels */
DrawRectangleLinesEx(on_window, 2.0f, YELLOW);
```

In canvas units (the units of the editor's UI layouts), relative to the Canvas's top-left
corner:

```c
const Rectangle in_canvas = {(on_window.x - level.ui_canvas.x) / level.ui_scale,
                             (on_window.y - level.ui_canvas.y) / level.ui_scale,
                             on_window.width / level.ui_scale, on_window.height / level.ui_scale};
```

`ui_canvas` and `ui_scale` are from the last `_update_ui` or `_draw_ui`.

### A rectangle relative to an entity, in the World

A place attached to an entity, e.g. a 60 × 8 health bar 40 units above the player. It moves
and scales with the player, but stays level when the player turns:

```c
const ScenePose above = scene_child_pose(level.player.pose, (SceneTransform){
    .position = {0.0f, -40.0f}, .scale = {1.0f, 1.0f}, .ignore_parent_rotation = true});
const SceneBox bar = scene_box(above, (Vector2){0.0f, 0.0f}, (Vector2){60.0f, 8.0f});
const Rectangle bar_rect = box_rect(bar); /* in the scene */

scene_begin();
scene_level_draw(&level);
DrawRectangleRec(bar_rect, RED);
scene_end();
```

Without `.ignore_parent_rotation`, the offset turns with the player too; then draw it with
`DrawRectanglePro` from `bar.center` and `bar.rotation`, as above.

### A rectangle relative to an entity, on the Canvas

The same bar in window pixels, e.g. to draw it over the UI, at a size that doesn't grow with
the World's zoom (the position still follows it):

```c
const ScenePose above = scene_child_pose(level.player.pose, (SceneTransform){
    .position = {0.0f, -40.0f}, .scale = {1.0f, 1.0f}, .ignore_parent_rotation = true});
const Vector2 center = GetWorldToScreen2D(above.position, scene_camera());
const float w = 60.0f * level.ui_scale; /* canvas units to pixels */
const float h = 8.0f * level.ui_scale;
const Rectangle bar_on_window = {center.x - w / 2.0f, center.y - h / 2.0f, w, h};

scene_end();
scene_level_draw_ui(&level);
DrawRectangleRec(bar_on_window, RED);
```

To keep it the size it has in the World instead, use
`scene_rect_to_window(box_rect(bar))` from the example before.
