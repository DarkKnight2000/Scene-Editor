#pragma once

#include <nlohmann/json_fwd.hpp>

#include <cstddef>
#include <span>
#include <vector>

#include "Components.h"

class Scene;
struct Entity;

namespace ui {
class PropertyGrid;
}

// Which tree a component belongs to: scene entities (World) or UI elements (Canvas).
enum class ComponentScope { World, UI };

// Runtime description of a component type, so editor code can list, add, remove
// and draw components without knowing their C++ types.
struct ComponentType {
    const char* name;
    const char* key; // stable identifier used in scene files
    int icon;        // raygui icon id
    bool removable;  // core components (Transform, UIRectTransform) can't be removed or added
    ComponentScope scope;

    bool (*has)(const Entity&);
    void (*add)(Entity&);
    void (*remove)(Entity&);
    void (*drawFields)(Scene&, Entity&, ui::PropertyGrid&);

    // Scene file I/O. `load` adds the component if missing; absent fields keep their defaults.
    void (*save)(const Entity&, nlohmann::ordered_json&);
    void (*load)(Entity&, const nlohmann::ordered_json&);
};

// All component types shown in the Details panel, in display order.
std::span<const ComponentType> componentTypes();

// Adds component type `index` (into componentTypes()) to `e`, as Add Component does: a
// Collider is fitted to the entity's sprite, and a Rigidbody brings a Collider along (a body
// needs a shape to touch anything). Returns the indices of the components it added.
std::vector<std::size_t> addComponent(Entity& e, std::size_t index);

// Icon for an entity in the Entities and Details panels: World, Canvas, UI element or entity.
int entityIcon(const Scene& scene, EntityId entity);
