// linear_allocator.hpp                                               -*-C++-*-
#ifndef INCLUDED_CHIRON_LINEAR_ALLOCATOR
#define INCLUDED_CHIRON_LINEAR_ALLOCATOR

//@PURPOSE: Provide a linear (bump/arena) allocator with optional alignment.
//
//@CLASSES:
//  chiron::LinearAllocator: O(1) bump allocator freed all at once via `clear`
//
//@DESCRIPTION: This component provides `chiron::LinearAllocator`, a fixed-size
// contiguous arena that serves allocations by advancing an offset and reclaims
// all memory at once via `clear`. Suitable for per-frame scratch buffers or
// per-batch market feed decoding where individual frees are unnecessary.

// std
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

namespace chiron {

                         // =====================
                         // class LinearAllocator
                         // =====================

/// This mechanism class hands out bytes from one contiguous block by advancing
/// an offset and frees every allocation at once via `clear`.
class LinearAllocator final {
  private:
    // DATA

    std::byte*  d_pool_p;  // owned contiguous block, or null
    std::size_t d_offset;  // bytes allocated so far, at most `d_capacity`
    std::size_t
        d_capacity;  // total capacity in bytes, 0 if `d_pool_p` is null

    // NOT IMPLEMENTED

    LinearAllocator(const LinearAllocator&)            = delete;
    LinearAllocator& operator=(const LinearAllocator&) = delete;

  public:
    // CREATORS

    /// Create a `LinearAllocator` managing a single block of the specified
    /// `total_size` bytes. If `total_size` is 0 or allocation fails, every
    /// non-zero `allocate` call returns null.
    explicit LinearAllocator(std::size_t total_size) noexcept;

    /// Destroy this object and release its backing block.
    ~LinearAllocator();

    // MANIPULATORS

    /// Return an address of at least the specified `size` bytes aligned to the
    /// specified `alignment` (a power of 2, 1 by default), or null if the
    /// remaining capacity is insufficient.
    [[nodiscard]] void* allocate(std::size_t size,
                                 std::size_t alignment = 1) noexcept;

    /// Reset the offset to 0, invalidating all previously returned pointers.
    void clear() noexcept;

    // ACCESSORS

    /// Return the number of bytes currently allocated from this arena.
    [[nodiscard]] std::size_t used() const noexcept;

    /// Return the total capacity of this arena, in bytes.
    [[nodiscard]] std::size_t capacity() const noexcept;
};

// ============================================================================
//                          INLINE DEFINITIONS
// ============================================================================

                         // ---------------------
                         // class LinearAllocator
                         // ---------------------

// CREATORS

inline LinearAllocator::LinearAllocator(std::size_t total_size) noexcept
: d_pool_p(total_size == 0 ? nullptr
                           : static_cast<std::byte*>(std::malloc(total_size)))
, d_offset(0)
, d_capacity(d_pool_p == nullptr ? 0 : total_size)
{
}

inline LinearAllocator::~LinearAllocator()
{
    std::free(d_pool_p);
}

// MANIPULATORS

inline void* LinearAllocator::allocate(std::size_t size,
                                       std::size_t alignment) noexcept
{
    assert(alignment != 0 && (alignment & (alignment - 1)) == 0);

    if (d_pool_p == nullptr) {
        return nullptr;                                               // RETURN
    }

    const auto        base    = reinterpret_cast<std::uintptr_t>(d_pool_p);
    const auto        current = base + d_offset;
    const auto        aligned = (current + alignment - 1) & ~(alignment - 1);
    const std::size_t padding = static_cast<std::size_t>(aligned - current);

    if (padding > d_capacity - d_offset ||
        size > (d_capacity - d_offset) - padding) {
        return nullptr;                                               // RETURN
    }

    const std::size_t start = d_offset + padding;
    d_offset                = start + size;
    return d_pool_p + start;
}

inline void LinearAllocator::clear() noexcept
{
    d_offset = 0;
}

// ACCESSORS

inline std::size_t LinearAllocator::used() const noexcept
{
    return d_offset;
}

inline std::size_t LinearAllocator::capacity() const noexcept
{
    return d_capacity;
}

}  // close package namespace

#endif
