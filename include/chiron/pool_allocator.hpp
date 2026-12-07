// pool_allocator.hpp                                                 -*-C++-*-
#ifndef INCLUDED_CHIRON_POOL_ALLOCATOR
#define INCLUDED_CHIRON_POOL_ALLOCATOR

//@PURPOSE: Provide an O(1) fixed-size pool allocator using an intrusive list.
//
//@CLASSES:
//  chiron::PoolAllocator: fixed-size aligned block allocator with O(1) reuse
//
//@DESCRIPTION: This component provides `chiron::PoolAllocator`, which
// pre-allocates one contiguous aligned buffer and chains free blocks through
// an intrusive free list so `allocate` and `deallocate` run in O(1) with zero
// per-block metadata overhead.

// std
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <new>

namespace chiron {

                         // ===================
                         // class PoolAllocator
                         // ===================

/// This mechanism class allocates a fixed number of equally sized, aligned
/// blocks from a single contiguous buffer and hands them out or reclaims them
/// one at a time in O(1) time via an intrusive free list.
class PoolAllocator final {
  private:
    // PRIVATE TYPES

    struct FreeNode {
        FreeNode* d_next_p;  // next free block in the list, or null
    };

    // DATA

    std::byte*  d_memory_p       = nullptr;  // contiguous pool buffer, owned
    FreeNode*   d_freeListHead_p = nullptr;  // head of intrusive free list
    std::size_t d_blockSize      = 0;        // stride per block, in bytes
    std::size_t d_blockCount     = 0;        // total number of blocks in pool

    // NOT IMPLEMENTED

    PoolAllocator(const PoolAllocator&)            = delete;
    PoolAllocator& operator=(const PoolAllocator&) = delete;

  public:
    // CREATORS

    /// Create a `PoolAllocator` managing the specified `count` blocks of at
    /// least the specified `size` bytes, each aligned to the specified
    /// `alignment` (a power of 2). If `size` or `count` is 0, or if memory
    /// allocation fails, the pool is empty and every `allocate` returns null.
    PoolAllocator(std::size_t size,
                  std::size_t count,
                  std::size_t alignment = alignof(std::max_align_t)) noexcept;

    /// Destroy this object and release its backing buffer.
    ~PoolAllocator();

    // MANIPULATORS

    /// Return the address of an aligned free block in O(1) time, or null if
    /// the pool is exhausted.
    [[nodiscard]] void* allocate() noexcept;

    /// Return the block at the specified `ptr` to the head of the free list
    /// in O(1) time. Passing null is a no-op.
    void deallocate(void* ptr) noexcept;

    // ACCESSORS

    /// Return the aligned stride per block, in bytes.
    [[nodiscard]] std::size_t block_size() const noexcept;

    /// Return the total number of blocks managed by this pool.
    [[nodiscard]] std::size_t block_count() const noexcept;
};

// ============================================================================
//                          INLINE DEFINITIONS
// ============================================================================

                         // -------------------
                         // class PoolAllocator
                         // -------------------

// CREATORS

inline PoolAllocator::PoolAllocator(std::size_t size,
                                    std::size_t count,
                                    std::size_t alignment) noexcept
: d_blockCount(count)
{
    assert(alignment != 0 && (alignment & (alignment - 1)) == 0);

    if (size == 0 || count == 0) {
        d_blockCount = 0;
        return;                                                       // RETURN
    }

    const std::size_t effective_alignment = std::max(alignment,
                                                     alignof(FreeNode));
    d_blockSize                           = std::max(size, sizeof(FreeNode));
    d_blockSize = (d_blockSize + effective_alignment - 1) &
                  ~(effective_alignment - 1);

    d_memory_p = static_cast<std::byte*>(
        std::aligned_alloc(effective_alignment, d_blockSize * count));
    if (d_memory_p == nullptr) {
        d_blockSize  = 0;
        d_blockCount = 0;
        return;                                                       // RETURN
    }

    FreeNode* head   = new (d_memory_p) FreeNode{nullptr};
    d_freeListHead_p = head;

    FreeNode* prev = head;
    for (std::size_t i = 1; i < d_blockCount; ++i) {
        FreeNode* node = new (d_memory_p + (d_blockSize * i))
            FreeNode{nullptr};
        prev->d_next_p = node;
        prev           = node;
    }
}

inline PoolAllocator::~PoolAllocator()
{
    std::free(d_memory_p);
}

// MANIPULATORS

inline void* PoolAllocator::allocate() noexcept
{
    if (d_freeListHead_p == nullptr) {
        return nullptr;                                               // RETURN
    }

    void* const block = d_freeListHead_p;
    d_freeListHead_p  = d_freeListHead_p->d_next_p;
    return block;
}

inline void PoolAllocator::deallocate(void* ptr) noexcept
{
    if (ptr == nullptr) {
        return;                                                       // RETURN
    }

    FreeNode* node   = new (ptr) FreeNode{d_freeListHead_p};
    d_freeListHead_p = node;
}

// ACCESSORS

inline std::size_t PoolAllocator::block_size() const noexcept
{
    return d_blockSize;
}

inline std::size_t PoolAllocator::block_count() const noexcept
{
    return d_blockCount;
}

}  // close package namespace

#endif
