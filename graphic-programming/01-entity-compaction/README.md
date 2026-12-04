# 01 — Entity Compaction (Cache-Friendly Data Compaction)

In a data-oriented architecture (such as an Entity Component System, or ECS),
CPU performance depends heavily on data being contiguous in memory, to avoid
cache misses.

You are given an array of `Entity` structures. During a game frame, some
entities were marked as "inactive" (destroyed). Write a function that removes
the inactive entities and packs the active entities at the start of the array,
**keeping their original order**.

```cpp
#include <vector>
#include <cstdint>
#include <cstddef>

struct Entity {
    std::uint32_t id;
    bool isActive;
    // ... other data (position, velocity, etc.)
};

// Returns the new number of active entities.
std::size_t compactEntities(std::vector<Entity>& entities) {
    std::size_t wi = 0;
    for (std::size_t i = 0; i < entities.size(); ++i) {
        if (entities[i].isActive) {
            if (wi != i) {
                entities[wi] = std::move(entities[i]);
            }
            wi++;
        }
    }
    entities.erase(entities.begin() + wi, entities.end());
    return wi;
}

```

**Constraints and expectations:**

- You must modify the vector in place.
- Target complexity: $O(n)$ time and $O(1)$ extra space.
- Do not create a new vector or a temporary array.

```bash
xmake run graphic 01
```
