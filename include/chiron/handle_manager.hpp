// handle_manager.hpp                                                 -*-C++-*-
#ifndef INCLUDED_CHIRON_HANDLE_MANAGER
#define INCLUDED_CHIRON_HANDLE_MANAGER

//@PURPOSE: Provide 32-bit generational handles (16-bit index + 16-bit gen).
//
//@CLASSES:
//  chiron::Handle: 32-bit packed slot index and generation
//  chiron::Slot: lifetime state of one managed slot
//  chiron::HandleManager: O(1) generational handle allocator and validator
//
//@DESCRIPTION: This component provides `chiron::Handle` and
// `chiron::HandleManager` for O(1) ABA-safe object referencing without raw
// pointers or reference counting. A generation is never 0, so `Handle{0}` is
// always invalid.

// std
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace chiron {

/// This value type is a handle to a slot of a `HandleManager`: the slot's
/// index in its 16 low bits, and the slot's generation when the handle was
/// created in its 16 high bits.
class Handle final {
  private:
    // DATA

    std::uint32_t d_id = 0;  // `generation << 16 | index`; 0 is never valid

  public:
    // CREATORS

    /// Create a `Handle` with the specified packed `id` (0 = invalid).
    constexpr explicit Handle(std::uint32_t id = 0) noexcept
    : d_id(id)
    {
    }

    // ACCESSORS

    /// Return the packed 32-bit representation of this handle.
    [[nodiscard]] constexpr std::uint32_t raw() const noexcept
    {
        return d_id;
    }

    /// Return the 16-bit slot index encoded in this handle.
    [[nodiscard]] constexpr std::uint16_t index() const noexcept
    {
        return static_cast<std::uint16_t>(d_id & 0xFFFFU);
    }

    /// Return the 16-bit generation encoded in this handle.
    [[nodiscard]] constexpr std::uint16_t generation() const noexcept
    {
        return static_cast<std::uint16_t>(d_id >> 16U);
    }

    [[nodiscard]] constexpr bool operator==(const Handle&) const = default;
};

/// This simple `struct` holds the state of one slot of a `HandleManager`.
struct Slot {
    // DATA

    bool          d_active     = false;  // `true` while an object holds it
    std::uint16_t d_generation = 1;      // incremented on reuse, never 0
};

                         // ===================
                         // class HandleManager
                         // ===================

/// This mechanism class hands out generational handles to a fixed number of
/// slots and validates handles in O(1) time.
class HandleManager final {
  private:
    // DATA

    std::vector<Slot> d_slots;  // every slot, free or active
    std::vector<std::uint16_t>
        d_free_indices;  // free slot stack, next at back

  public:
    // CREATORS

    /// Create a `HandleManager` with the specified `capacity` slots (at most
    /// 65536), all initially free.
    explicit HandleManager(std::size_t capacity = 1024);

    // MANIPULATORS

    /// Acquire a free slot, increment its generation, and return its handle.
    /// Return `Handle{0}` if no slot is free.
    [[nodiscard]] Handle create_object() noexcept;

    /// Release the slot referenced by the specified `handle` if valid; do
    /// nothing otherwise.
    void destroy_object(Handle handle);

    // ACCESSORS

    /// Return `true` if the specified `handle` refers to a currently active
    /// slot with a matching generation.
    [[nodiscard]] bool is_valid(Handle handle) const noexcept;
};

// ============================================================================
//                          INLINE DEFINITIONS
// ============================================================================

                         // -------------------
                         // class HandleManager
                         // -------------------

// CREATORS

inline HandleManager::HandleManager(std::size_t capacity)
: d_slots(capacity)
{
    assert(capacity <= 65536);

    d_free_indices.reserve(capacity);
    for (std::size_t i = capacity; i > 0; --i) {
        d_free_indices.push_back(static_cast<std::uint16_t>(i - 1));
    }
}

// MANIPULATORS

inline Handle HandleManager::create_object() noexcept
{
    if (d_free_indices.empty()) {
        return Handle{0};                                             // RETURN
    }

    const std::uint16_t index = d_free_indices.back();
    d_free_indices.pop_back();
    Slot& slot = d_slots[index];

    slot.d_active = true;
    ++slot.d_generation;
    if (slot.d_generation == 0) {
        slot.d_generation = 1;
    }

    return Handle{(static_cast<std::uint32_t>(slot.d_generation) << 16U) |
                  index};
}

inline void HandleManager::destroy_object(Handle handle)
{
    if (!is_valid(handle)) {
        return;                                                       // RETURN
    }

    const std::uint16_t index = handle.index();
    d_slots[index].d_active   = false;
    d_free_indices.push_back(index);
}

// ACCESSORS

inline bool HandleManager::is_valid(Handle handle) const noexcept
{
    const std::uint16_t generation = handle.generation();
    const std::uint16_t index      = handle.index();

    if (index >= d_slots.size()) {
        return false;                                                 // RETURN
    }

    const Slot& slot = d_slots[index];
    return slot.d_active && slot.d_generation == generation;
}

}  // close package namespace

#endif
