# 06 — The Handles System (Generational Indices)

This is one of the best-kept secrets of game development. In an engine, we
avoid raw pointers (`Entity*`), because if the `std::vector` of entities is
reallocated, all the pointers become invalid (dangling pointers). We do not use
`std::shared_ptr` either, because maintaining the reference count is too slow
and causes cache misses.

The solution? **Handles**. A Handle is just a 32-bit integer (a `uint32_t`)
split in two:

- The **16 low bits** (index): the index in the array (e.g. slot 5).
- The **16 high bits** (generation): a version number that tells whether the
  object in this slot is still the one we think, or whether the slot was
  recycled for a new object.

**Goal:** Complete the `Handle` structure and the `HandleManager` class.

```cpp
#include <vector>
#include <cstdint>

// A 32-bit Handle holding: Index (16 bits) and Generation (16 bits)
struct Handle {
    std::uint32_t id;
};

// What the manager stores in its array
struct Slot {
    bool active = false;
    std::uint16_t generation = 1;
    // To keep it simple, no real data is stored here (e.g. the Entity):
    // only the lifetime of the slot is managed.
};

class HandleManager {
private:
    std::vector<Slot> slots;
    // (Naive) index to search for a free slot from
    std::uint16_t nextFreeIndex = 0;

public:
    HandleManager(size_t capacity = 1024) {
        slots.resize(capacity);
    }

    // 1. Finds an inactive slot, makes it active, increments its generation,
    // then packs the index and the generation into a 'Handle' and returns it.
    Handle createObject();

    // 2. Checks whether the handle matches the object currently in the slot.
    // You need to extract the index from the handle, check that the slot is active,
    // AND that the handle's generation matches the slot's generation.
    bool isValid(Handle handle) const;

    // 3. Destroys the object: makes the slot inactive (it can be reused).
    void destroyObject(Handle handle);
};

```

_Hint: You will need the bitwise operators (`&`, `|`, `<<`, `>>`) to pack and
unpack your `Handle`._

```bash
xmake run graphic 06
```
