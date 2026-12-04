# 02 — Basic Linear Allocator

Classic dynamic allocations (`new`, `malloc`) are too slow and fragment memory,
which is a major flaw in the main loop of a game engine. As a result, engine
programmers often write their own custom memory allocators.

Implement a very basic `LinearAllocator` class. A linear allocator allocates
memory by simply moving a pointer (or an offset) forward in a large block of
memory allocated up front, at startup. It cannot free memory individually: it
can only reset everything at once (which is very useful for temporary
allocations that last for a single frame).

```cpp
#include <cstddef>

class LinearAllocator {
public:
    // Initializes the allocator with a total size in bytes
    LinearAllocator(std::size_t totalSize);

    // Frees the large main block of memory
    ~LinearAllocator();

    // Allocates 'size' bytes. Returns nullptr if there is no room left.
    // For this simple exercise, ignore alignment constraints.
    void* allocate(std::size_t size);

    // Resets the allocator (virtually erases everything by setting the offset back to zero)
    void clear();

private:
    // Your member variables here
};

```

**Usage example:**

```cpp
LinearAllocator alloc(1024); // Allocates a block of 1024 bytes on the heap
void* p1 = alloc.allocate(100); // Success
void* p2 = alloc.allocate(1000); // Must return nullptr (100 + 1000 > 1024)
alloc.clear();
void* p3 = alloc.allocate(500); // Success, starts again from the beginning of the block

```

```bash
xmake run graphic 02
```
