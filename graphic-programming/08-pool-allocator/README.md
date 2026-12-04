# 08 — Intrusive Free-List Pool Allocator

In Training 01, `LinearAllocator` could only free memory all at once. In a real
game, fixed-size objects that are spawned and destroyed in arbitrary order
(particles, projectiles, scene graph nodes) require a **Pool Allocator**.

The key to a production-grade Pool Allocator is **zero memory overhead** for
the free list. Instead of maintaining an external `std::vector` of free indices
(as in Training 02), you store the pointer to the next free block **directly
inside the memory of the free blocks themselves** (an intrusive free list).

**Objective:** Implement the `PoolAllocator` class.

```cpp
#include <cstddef>
#include <cstdint>

class PoolAllocator {
private:
    struct FreeNode {
        FreeNode* next;
    };

    std::byte* memory = nullptr;
    FreeNode* freeListHead = nullptr;
    std::size_t blockSize = 0;
    std::size_t blockCount = 0;

public:
    // Allocates a contiguous buffer large enough to hold 'count' blocks of 'size' bytes,
    // each properly aligned to 'alignment' (a power of 2).
    // Initializes the intrusive free list by linking all blocks together.
    PoolAllocator(std::size_t size, std::size_t count, std::size_t alignment = alignof(std::max_align_t));

    ~PoolAllocator();

    PoolAllocator(const PoolAllocator&) = delete;
    PoolAllocator& operator=(const PoolAllocator&) = delete;

    // Returns a free block in O(1), or nullptr if the pool is exhausted.
    void* allocate();

    // Pushes the block back to the head of the free list in O(1).
    // Ignores nullptr.
    void deallocate(void* ptr);
};

```

**Constraints and edge cases:**

- **Minimum block size:** If the caller requests 4-byte blocks, you cannot fit
  a `FreeNode*` (8 bytes on 64-bit) inside them. The actual stride
  (`blockSize`) must be at least `sizeof(FreeNode)` **and** rounded up to a
  multiple of `alignment`.
- **Base buffer alignment:** `malloc` does not guarantee alignment stricter
  than `alignof(std::max_align_t)` (typically 16 bytes). To support 64-byte or
  128-byte alignment (for SIMD or cache-line padding), use `std::aligned_alloc`
  or `::operator new(totalSize, std::align_val_t{alignment})`.
- **Complexity:** Both `allocate()` and `deallocate()` must run in strict
  $O(1)$ time with zero dynamic allocations.

```bash
xmake run graphic 08
```
