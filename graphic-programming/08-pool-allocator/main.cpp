// main.cpp                                                           -*-C++-*-

//@PURPOSE: Provide a fixed-size pool allocator using an intrusive free list.
//
//@CLASSES:
//  PoolAllocator: O(1) fixed-size block allocator with an intrusive free list
//
//@DESCRIPTION: `new` and `malloc` are too slow to call in the main loop of a
// game engine, and they fragment memory, so engine programmers often write
// allocators of their own. A `PoolAllocator` allocates one contiguous,
// aligned buffer divided into a fixed number of blocks when it is created,
// then serves and reclaims individual blocks in O(1) time without extra
// metadata: each free block stores the pointer to the next free block inside
// its own memory (an intrusive free list). This suits fixed-size objects that
// are spawned and destroyed in arbitrary order, such as particles,
// projectiles, or scene graph nodes.
//
// Each block is aligned to the requested `alignment` (a power of 2), and its
// stride is at least `sizeof(void*)` rounded up to a multiple of `alignment`.
//
///Usage
///-----
// This section illustrates intended use of this component.
//
///Example 1: Allocating and Deallocating Blocks
///- - - - - - - - - - - - - - - - - - - - - - -
// ```
//  PoolAllocator allocator(1024, 2, 16);  // 2 blocks of 1024 bytes,
//  16B-aligned
//
//  void* p1 = allocator.allocate();  // succeeds
//  void* p2 = allocator.allocate();  // succeeds
//  void* p3 = allocator.allocate();  // null: all 2 blocks are in use
//
//  allocator.deallocate(p1);
//  p3 = allocator.allocate();  // succeeds: reuses `p1` (LIFO)
//  assert(p3 == p1);
// ```
// `main` runs the test suite:
// ```
//  xmake run graphic 08
// ```

// chiron
#include <chiron/check.hpp>

// std
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>
#include <set>
#include <utility>
#include <vector>

namespace {
                         // ===================
                         // class PoolAllocator
                         // ===================

/// This mechanism class allocates a fixed number of equally sized, aligned
/// blocks from a single contiguous buffer and hands them out or reclaims them
/// one at a time in O(1) time via an intrusive free list.
class PoolAllocator {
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

    /// Create a `PoolAllocator` object managing the specified `count` blocks
    /// of at least the specified `size` bytes, each aligned to the specified
    /// `alignment`. If `size` or `count` is 0, or if memory allocation fails,
    /// the pool is empty and every `allocate` call returns null. The behavior
    /// is undefined unless `alignment` is a power of 2.
    PoolAllocator(std::size_t size,
                  std::size_t count,
                  std::size_t alignment = alignof(std::max_align_t));

    /// Destroy this object and release its backing buffer. Any pointers
    /// previously returned by `allocate` are invalidated.
    ~PoolAllocator();

    // MANIPULATORS

    /// Return the address of an aligned free block in O(1) time, or null if
    /// the pool is exhausted. The returned memory remains valid until passed
    /// to `deallocate` or until this object is destroyed.
    void* allocate();

    /// Return the block at the specified `ptr` to the head of the free list
    /// in O(1) time. If `ptr` is null, this method has no effect. The
    /// behavior is undefined unless `ptr` is null or was returned by a prior
    /// call to `allocate` on this object and has not already been
    /// deallocated.
    void deallocate(void* ptr);
};

                         // -------------------
                         // class PoolAllocator
                         // -------------------

// CREATORS

PoolAllocator::PoolAllocator(std::size_t size,
                             std::size_t count,
                             std::size_t alignment)
: d_memory_p()
, d_blockSize()
, d_blockCount{count}
{
    if (size == 0 || count == 0) {
        return;
    }

    std::size_t const effectiveAlignment = std::max(alignment,
                                                    alignof(FreeNode));
    d_blockSize                          = std::max(size, sizeof(FreeNode));

    d_blockSize = (d_blockSize + effectiveAlignment - 1) &
                  ~(effectiveAlignment - 1);

    d_memory_p = static_cast<std::byte*>(
        std::aligned_alloc(effectiveAlignment, d_blockSize * count));

    if (d_memory_p == nullptr) {
        return;
    }

    FreeNode* head   = new (d_memory_p) FreeNode{};
    d_freeListHead_p = head;

    FreeNode* prev = head;
    for (std::size_t i = 1; i < d_blockCount; ++i) {
        FreeNode* node = new (d_memory_p + (d_blockSize * i)) FreeNode{};
        prev->d_next_p = node;
        prev           = node;
    }
}

PoolAllocator::~PoolAllocator()
{
    std::free(d_memory_p);
}

// MANIPULATORS

void* PoolAllocator::allocate()
{
    if (d_blockSize == 0 || d_blockCount == 0 || d_freeListHead_p == nullptr) {
        return nullptr;                                               // RETURN
    }

    FreeNode const* node = d_freeListHead_p;
    d_freeListHead_p     = node->d_next_p;

    return static_cast<void*>(node);
}

void PoolAllocator::deallocate(void* ptr)
{
    if (ptr == nullptr) {
        return;                                                       // RETURN
    }

    FreeNode* node   = new (ptr) FreeNode{.d_next_p = d_freeListHead_p};
    d_freeListHead_p = node;
}

// ============================================================================
//                                 TEST SUITE
// ============================================================================

// Each test returns `false` at its first failed `check`, which records the
// failure for `chiron::run_tests` to print.
using chiron::check;

bool bytes_equal(const void* ptr, std::size_t size, unsigned char expected)
{
    const auto* bytes = static_cast<const unsigned char*>(ptr);
    for (std::size_t i = 0; i < size; ++i) {
        if (bytes[i] != expected) {
            return false;                                             // RETURN
        }
    }
    return true;
}

std::uint64_t next_random(std::uint64_t& state)
{
    state ^= state << 13U;
    state ^= state >> 7U;
    state ^= state << 17U;
    return state;
}

bool test_basic_allocation_and_exhaustion()
{
    constexpr std::size_t count = 4;
    PoolAllocator         allocator(64, count, 16);

    std::set<void*> seen;
    for (std::size_t i = 0; i < count; ++i) {
        void const* ptr = allocator.allocate();
        if (!check(ptr != nullptr, "expected non-null block")) {
            return false;                                             // RETURN
        }
        if (!check(seen.insert(ptr).second, "blocks must be distinct")) {
            return false;                                             // RETURN
        }
    }

    if (!check(allocator.allocate() == nullptr,
               "exhausted pool must return nullptr")) {
        return false;                                                 // RETURN
    }

    for (void* ptr : seen) {
        allocator.deallocate(ptr);
    }
    return true;
}

bool test_deallocate_and_lifo_reuse()
{
    PoolAllocator allocator(128, 3, 16);

    void* p1 = allocator.allocate();
    void* p2 = allocator.allocate();
    void* p3 = allocator.allocate();
    if (!check(p1 != nullptr && p2 != nullptr && p3 != nullptr,
               "initial 3 allocations must succeed")) {
        return false;                                                 // RETURN
    }
    if (!check(allocator.allocate() == nullptr,
               "4th allocation must fail when pool has 3 blocks")) {
        return false;                                                 // RETURN
    }

    // Deallocating nullptr must be a no-op.
    allocator.deallocate(nullptr);
    if (!check(allocator.allocate() == nullptr,
               "deallocate(nullptr) must not free a block")) {
        return false;                                                 // RETURN
    }

    // LIFO reuse: freeing p1 then allocating returns p1.
    allocator.deallocate(p1);
    void* reused = allocator.allocate();
    if (!check(reused == p1, "reallocation must reuse freed block (LIFO)")) {
        return false;                                                 // RETURN
    }

    // Free p2 then p3: next two allocations must return p3, then p2.
    allocator.deallocate(p2);
    allocator.deallocate(p3);
    void* first  = allocator.allocate();
    void* second = allocator.allocate();
    if (!check(first == p3 && second == p2,
               "free list must pop in LIFO order")) {
        return false;                                                 // RETURN
    }
    if (!check(allocator.allocate() == nullptr,
               "pool must be exhausted again")) {
        return false;                                                 // RETURN
    }

    allocator.deallocate(reused);
    allocator.deallocate(first);
    allocator.deallocate(second);
    return true;
}

bool test_alignment()
{
    constexpr std::array<std::size_t, 5> alignments = {8, 16, 32, 64, 128};
    constexpr std::array<std::size_t, 6> sizes      = {1, 7, 13, 33, 65, 100};
    constexpr std::size_t                count      = 8;

    for (const std::size_t alignment : alignments) {
        for (const std::size_t size : sizes) {
            PoolAllocator               allocator(size, count, alignment);
            std::vector<std::uintptr_t> addresses;
            addresses.reserve(count);

            for (std::size_t i = 0; i < count; ++i) {
                void const* ptr = allocator.allocate();
                if (!check(ptr != nullptr,
                           "aligned allocation must not return nullptr")) {
                    return false;                                     // RETURN
                }
                const auto addr = reinterpret_cast<std::uintptr_t>(ptr);
                if (!check((addr % alignment) == 0,
                           "block address must satisfy requested alignment")) {
                    return false;                                     // RETURN
                }
                addresses.push_back(addr);
            }

            if (!check(allocator.allocate() == nullptr,
                       "pool must be exhausted after count allocations")) {
                return false;                                         // RETURN
            }

            std::ranges::sort(addresses);
            const std::size_t min_stride = std::max(size, sizeof(void*));
            for (std::size_t i = 1; i < addresses.size(); ++i) {
                if (!check((addresses[i] - addresses[i - 1]) >= min_stride,
                           "adjacent blocks must not overlap")) {
                    return false;                                     // RETURN
                }
            }
        }
    }
    return true;
}

bool test_small_blocks()
{
    constexpr std::array<std::size_t, 3> small_sizes = {1, 4, 7};
    constexpr std::size_t                count       = 16;

    for (const std::size_t size : small_sizes) {
        PoolAllocator      allocator(size, count, 8);
        std::vector<void*> blocks;
        blocks.reserve(count);

        for (std::size_t i = 0; i < count; ++i) {
            void* ptr = allocator.allocate();
            if (!check(ptr != nullptr, "small block allocation failed")) {
                return false;                                         // RETURN
            }
            std::memset(ptr, static_cast<int>(0x20U + i), size);
            blocks.push_back(ptr);
        }

        for (std::size_t i = 0; i < count; ++i) {
            const auto expected = static_cast<unsigned char>(0x20U + i);
            if (!check(bytes_equal(blocks[i], size, expected),
                       "small block contents were overwritten")) {
                return false;                                         // RETURN
            }
        }

        for (void* ptr : blocks) {
            allocator.deallocate(ptr);
        }

        for (std::size_t i = 0; i < count; ++i) {
            void* ptr = allocator.allocate();
            if (!check(ptr != nullptr, "small block reallocation failed")) {
                return false;                                         // RETURN
            }
            std::memset(ptr, static_cast<int>(0x80U + i), size);
        }
    }
    return true;
}

bool test_memory_integrity()
{
    constexpr std::size_t block_size = 37;
    constexpr std::size_t count      = 16;
    PoolAllocator         allocator(block_size, count, 16);

    std::vector<void*> blocks;
    blocks.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        void* ptr = allocator.allocate();
        if (!check(ptr != nullptr, "allocation failed")) {
            return false;                                             // RETURN
        }
        std::memset(ptr, static_cast<int>(0x10U + i), block_size);
        blocks.push_back(ptr);
    }

    for (std::size_t i = 0; i < count; ++i) {
        const auto expected = static_cast<unsigned char>(0x10U + i);
        if (!check(bytes_equal(blocks[i], block_size, expected),
                   "block corrupted before deallocation")) {
            return false;                                             // RETURN
        }
    }

    // Free even blocks; intrusive FreeNode writes must not touch odd blocks.
    for (std::size_t i = 0; i < count; i += 2) {
        allocator.deallocate(blocks[i]);
        blocks[i] = nullptr;
    }

    for (std::size_t i = 1; i < count; i += 2) {
        const auto expected = static_cast<unsigned char>(0x10U + i);
        if (!check(bytes_equal(blocks[i], block_size, expected),
                   "live block corrupted when neighbor was freed")) {
            return false;                                             // RETURN
        }
    }

    // Reallocate freed slots and verify all 16 blocks remain independent.
    for (std::size_t i = 0; i < count; i += 2) {
        blocks[i] = allocator.allocate();
        if (!check(blocks[i] != nullptr, "reallocation of even slot failed")) {
            return false;                                             // RETURN
        }
        std::memset(blocks[i], static_cast<int>(0xA0U + i), block_size);
    }

    for (std::size_t i = 0; i < count; ++i) {
        const auto expected = static_cast<unsigned char>(
            ((i % 2) == 0 ? 0xA0U : 0x10U) + i);
        if (!check(bytes_equal(blocks[i], block_size, expected),
                   "block corrupted after partial reallocation")) {
            return false;                                             // RETURN
        }
    }

    return true;
}

bool test_edge_cases()
{
    // Single-block pool.
    {
        PoolAllocator single(32, 1, 16);
        void*         p1 = single.allocate();
        if (!check(p1 != nullptr, "count=1 first allocation must succeed")) {
            return false;                                             // RETURN
        }
        if (!check(single.allocate() == nullptr,
                   "count=1 second allocation must return nullptr")) {
            return false;                                             // RETURN
        }
        single.deallocate(p1);
        void const* p2 = single.allocate();
        if (!check(p2 == p1, "count=1 reallocation must return same block")) {
            return false;                                             // RETURN
        }
    }

    // Zero count.
    {
        PoolAllocator empty_count(32, 0, 16);
        if (!check(empty_count.allocate() == nullptr,
                   "count=0 must return nullptr")) {
            return false;                                             // RETURN
        }
        empty_count.deallocate(nullptr);
    }

    // Zero size.
    {
        PoolAllocator empty_size(0, 4, 16);
        if (!check(empty_size.allocate() == nullptr,
                   "size=0 must return nullptr")) {
            return false;                                             // RETURN
        }
        empty_size.deallocate(nullptr);
    }

    // Default alignment.
    {
        PoolAllocator default_aligned(24, 4);
        for (std::size_t i = 0; i < 4; ++i) {
            void const* ptr = default_aligned.allocate();
            if (!check(ptr != nullptr,
                       "default alignment allocation failed")) {
                return false;                                         // RETURN
            }
            const auto addr = reinterpret_cast<std::uintptr_t>(ptr);
            if (!check((addr % alignof(std::max_align_t)) == 0,
                       "default alignment must match max_align_t")) {
                return false;                                         // RETURN
            }
        }
        if (!check(default_aligned.allocate() == nullptr,
                   "default-aligned pool must exhaust after 4 blocks")) {
            return false;                                             // RETURN
        }
    }

    return true;
}

bool test_churn()
{
    constexpr std::size_t block_size = 48;
    constexpr std::size_t count      = 32;
    constexpr std::size_t alignment  = 64;
    PoolAllocator         allocator(block_size, count, alignment);

    std::vector<std::pair<void*, unsigned char>> live;
    live.reserve(count);

    std::uint64_t rng = 0xC0FFEE123456789ULL;
    for (std::size_t step = 0; step < 2000; ++step) {
        const bool want_alloc = live.empty() ||
                                ((live.size() < count) &&
                                 ((next_random(rng) & 1U) == 0));

        if (want_alloc) {
            void* ptr = allocator.allocate();
            if (!check(ptr != nullptr, "churn allocation failed")) {
                return false;                                         // RETURN
            }
            const auto addr = reinterpret_cast<std::uintptr_t>(ptr);
            if (!check((addr % alignment) == 0,
                       "churn block failed alignment check")) {
                return false;                                         // RETURN
            }
            const auto tag = static_cast<unsigned char>((step % 251U) + 1U);
            std::memset(ptr, tag, block_size);
            live.emplace_back(ptr, tag);

            if (live.size() == count &&
                !check(allocator.allocate() == nullptr,
                       "churn full pool must return nullptr")) {
                return false;                                         // RETURN
            }
        } else {
            const std::size_t idx = static_cast<std::size_t>(next_random(rng) %
                                                             live.size());
            const auto [ptr, tag] = live[idx];
            if (!check(bytes_equal(ptr, block_size, tag),
                       "churn block data corrupted")) {
                return false;                                         // RETURN
            }
            allocator.deallocate(ptr);
            live[idx] = live.back();
            live.pop_back();
        }
    }

    for (const auto& [ptr, tag] : live) {
        if (!check(bytes_equal(ptr, block_size, tag),
                   "churn final live block corrupted")) {
            return false;                                             // RETURN
        }
        allocator.deallocate(ptr);
    }

    for (std::size_t i = 0; i < count; ++i) {
        if (!check(allocator.allocate() != nullptr,
                   "pool must recover all blocks after churn")) {
            return false;                                             // RETURN
        }
    }
    return check(allocator.allocate() == nullptr,
                 "pool must exhaust after full recovery");
}

}  // close unnamed namespace

int main()
{
    const std::array<chiron::TestCase, 7> tests = {{
        {"basic_allocation_and_exhaustion",
         &test_basic_allocation_and_exhaustion},
        {"deallocate_and_lifo_reuse", &test_deallocate_and_lifo_reuse},
        {"alignment", &test_alignment},
        {"small_blocks", &test_small_blocks},
        {"memory_integrity", &test_memory_integrity},
        {"edge_cases", &test_edge_cases},
        {"churn", &test_churn},
    }};

    return chiron::run_tests(tests);
}
