# 11 — Sparse-Set Component Pool (O(1) Swap-and-Pop & Stable `erase_if`)

## 1. Context & Where It Fits

You are building the **component storage layer** of a data-oriented Entity
Component System (EnTT / Flecs / custom C++ engine style):

```text
HandleManager (16-bit index + 16-bit generation)
   -> [ HERE: SparseSetPool<Component> (Sparse -> Dense + Swap-and-Pop + Stable erase_if) ]
   -> Double-Buffered Frame Snapshot -> Branchless Frustum Culling -> Render Graph
```

Every frame, gameplay and physics systems iterate linearly over tens of
thousands of active components (`Transform`, `Velocity`, `RigidBody`) while
spawning, destroying, and bulk-culling dead entities without invalidating
external `chiron::Handle` references.

**Why the naive C++ approaches fail in production:**
- `std::unordered_map<Handle, Component>` allocates per-node heap blocks,
  chases pointers across cache lines during every frame tick, and triggers
  heap allocations on insert/rehash.
- A flat `std::vector<std::optional<Component>>` indexed by entity wastes
  memory and bandwidth scanning empty holes when only 5% of entities own a
  given component.
- Compacting a dense array without a sparse indirection breaks external entity
  handles or forces `O(N)` shifts on every single `remove`.

## 2. Input / Output Contract & Worked Example

### Public API (`SparseSetPool<Component>`)

Backed by `chiron::Handle` (`<chiron/handle_manager.hpp>`):
- `d_sparse`: `std::vector<std::uint32_t>` of size `max_entities`, initialized
  to `k_INVALID` (`std::numeric_limits<std::uint32_t>::max()`). Maps
  `entity.index()` -> dense index.
- `d_entities`: `std::vector<chiron::Handle>` (dense parallel array of owning
  handles, reserved to `max_entities`).
- `d_components`: `std::vector<Component>` (dense contiguous array of
  components, reserved to `max_entities`).

**Operations:**
- `explicit SparseSetPool(std::size_t max_entities)`
  - Pre-allocates `d_sparse` (`max_entities` entries set to `k_INVALID`) and
    reserves `d_entities` and `d_components` for `max_entities`.
- `template <class... Args> Component* emplace(chiron::Handle entity, Args&&... args)`
  - Inserts a component for `entity` at the back of the dense arrays in `O(1)`.
  - Returns a pointer to the inserted component, or `nullptr` if
    `entity.raw() == 0`, `entity.index() >= capacity()`, or
    `d_sparse[entity.index()] != k_INVALID`.
- `bool remove(chiron::Handle entity) noexcept`
  - Removes `entity`'s component in `O(1)` using **swap-and-pop** (moves the
    last dense element into the vacated slot and patches its `d_sparse` entry).
  - Returns `true` if removed, `false` if `!contains(entity)`.
- `template <class Predicate> std::size_t erase_if(Predicate&& pred)`
  - **Single-pass stable compaction** in `O(size())` time and `O(1)` extra
    space.
  - Evaluates `pred(entity, component)` in dense order; removes matching
    entries, preserves the **relative order** of surviving entries, patches
    `d_sparse` for moved survivors, and returns the count of erased elements.
- `void clear() noexcept`
  - Resets `d_sparse` for all active entities to `k_INVALID` in `O(size())`
    (not `O(capacity())`) and clears the dense arrays.
- **Accessors (`O(1)`):**
  - `bool contains(chiron::Handle entity) const noexcept`
  - `Component* try_get(chiron::Handle entity) noexcept`
  - `const Component* try_get(chiron::Handle entity) const noexcept`
  - `std::span<Component> components() noexcept`
  - `std::span<const Component> components() const noexcept`
  - `std::span<const chiron::Handle> entities() const noexcept`
  - `std::size_t size() const noexcept`
  - `std::size_t capacity() const noexcept`
  - `bool empty() const noexcept`

### Traced Example (`max_entities = 6`)

Handles are written as `H(idx, gen)`. `_` denotes `k_INVALID`.

| Step | Operation | `d_sparse[0..5]` | `d_entities` (dense) | `d_components` (dense) | Return |
|---|---|---|---|---|---|
| 1 | `emplace(H(1,2), 10)` | `[_, 0, _, _, _, _]` | `[H(1,2)]` | `[10]` | `&10` |
| 2 | `emplace(H(4,2), 40)` | `[_, 0, _, _, 1, _]` | `[H(1,2), H(4,2)]` | `[10, 40]` | `&40` |
| 3 | `emplace(H(2,2), 20)` | `[_, 0, 2, _, 1, _]` | `[H(1,2), H(4,2), H(2,2)]` | `[10, 40, 20]` | `&20` |
| 4 | `remove(H(1,2))` *(swap-and-pop)* | `[_, _, 0, _, 1, _]` | `[H(2,2), H(4,2)]` | `[20, 40]` | `true` |
| 5 | `contains(H(1,2))` / `try_get(H(2,2))` | `[_, _, 0, _, 1, _]` | `[H(2,2), H(4,2)]` | `[20, 40]` | `false` / `&20` |
| 6 | `erase_if(val == 20)` *(stable)* | `[_, _, _, _, 0, _]` | `[H(4,2)]` | `[40]` | `1` |

### Key Edge Cases to Handle

- **Stale generational handle (ABA)**: destroying `H(idx, 2)` and creating
  `H(idx, 3)` reuses `idx`. `contains(H(idx, 2))`, `try_get(H(idx, 2))`, and
  `remove(H(idx, 2))` must all reject the stale handle and never touch
  `H(idx, 3)`.
- **Invalid / out-of-range handle**: `Handle{0}` or `index() >= capacity()`
  must never read/write out of bounds.
- **Removing the last dense element**: `dense_idx == last_idx` must not
  self-move or leave `d_sparse[entity.index()]` pointing to a popped slot.
- **Non-default-constructible `Component`**: `erase_if` must shrink the dense
  vectors without requiring `Component` to be default-constructible (use
  `erase`, not `resize`).
- **Empty pool / erase-all / erase-none**: `erase_if` and `clear` must handle
  `0`, `size()`, and all-false predicates cleanly.

## 3. Engineering Constraints

- **Complexity**: `emplace`, `remove`, `contains`, `try_get` in `O(1)`;
  `erase_if` and `clear` in `O(size())`, `O(1)` auxiliary space.
- **Zero heap allocations on hot path**: after construction, all `emplace`,
  `remove`, `try_get`, `contains`, `erase_if`, and `clear` calls must pass
  `chiron::AllocScope::allocations() == 0` (`<chiron/no_alloc_guard.hpp>`).
- **Reuse**: `<chiron/handle_manager.hpp>` for `chiron::Handle` and
  `chiron::HandleManager`.
- **Standards**: C++23, `-Werror -fno-exceptions`, BDE style.

## 4. Validation & Benchmark

Run the full verification pipeline (`check-format`, `release`, `asan+ubsan`,
`tsan`, `clang-tidy`):

```bash
xmake verify graphic 11
```

The harness benchmarks on `N = 50'000` active components using `chiron::bench`
and reports `p50_ns` / `p99_ns` / `p999_ns`:
1. **Dense iteration (`SparseSetPool::components()`)** vs
   **`std::unordered_map<std::uint32_t, Transform>`** iteration.
2. **Single-pass stable `erase_if` (50% removed)** over `50'000` components.
