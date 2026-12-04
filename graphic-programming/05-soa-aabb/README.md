# 05 — Structure of Arrays (SoA) and Collisions (AABB)

In the classic object-oriented approach (AoS - _Array of Structures_), you
declare a `Box` class with its coordinates `minX, minY, maxX, maxY`, then make
a `std::vector<Box>`. It is readable, but bad for the CPU cache if all you want
is to test collisions on a massive scale, because you may load data of the
structure that you do not need into the cache.

AAA engines use the **SoA (Structure of Arrays)** approach: each attribute goes
into its own array. This lets the processor load only what is needed, and
prepares the code for SIMD (vector computations).

**Goal:** Write a function that finds which bounding boxes (AABB -
_Axis-Aligned Bounding Box_) collide with a target box.

```cpp
#include <vector>
#include <cstdint>

// The data is stored as SoA: all the minX together, all the minY together, etc.
// All the vectors are guaranteed to have exactly the same size.
struct AABB_SoA_Registry {
    std::vector<float> minX;
    std::vector<float> minY;
    std::vector<float> maxX;
    std::vector<float> maxY;
};

struct AABB_Target {
    float minX, minY, maxX, maxY;
};

// Returns a std::vector holding the indices (0, 1, 2...) of all the boxes
// of the registry that intersect the 'target' box.
std::vector<std::uint32_t> findCollisions(
    const AABB_SoA_Registry& registry,
    const AABB_Target& target
);

```

_Math reminder:_ Two boxes A and B intersect on the X axis if
`(A.minX <= B.maxX) && (A.maxX >= B.minX)`. They collide if they intersect on
the X axis **AND** on the Y axis.

**Constraints:**

- Your loop must be as simple and linear as possible, to suit the CPU's
  hardware prefetcher.
- _Engine note:_ Returning a `std::vector` allocates memory, but we accept it
  here to keep the exercise simple (in a real engine, you would pass a
  pre-allocated buffer as an output parameter).

```bash
xmake run graphic 05
```
