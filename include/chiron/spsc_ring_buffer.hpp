// spsc_ring_buffer.hpp                                               -*-C++-*-
#ifndef INCLUDED_CHIRON_SPSC_RING_BUFFER
#define INCLUDED_CHIRON_SPSC_RING_BUFFER

//@PURPOSE: Provide a lock-free SPSC ring buffer padded against false sharing.
//
//@CLASSES:
//  chiron::SPSCRingBuffer: single-producer single-consumer bounded FIFO queue
//
//@DESCRIPTION: This component provides `chiron::SPSCRingBuffer`, a bounded
// wait-free single-producer single-consumer queue using acquire/release memory
// ordering and 128-byte cache-line alignment (Apple Silicon / ARM64 safe).

// std
#include <array>
#include <atomic>
#include <cstddef>
#include <type_traits>

namespace chiron {

/// Destructive cache-line size used to avoid false sharing (128B on Apple
/// Silicon, which also satisfies 64B x86-64 cache lines).
inline constexpr std::size_t k_CACHE_LINE = 128;

                         // ====================
                         // class SPSCRingBuffer
                         // ====================

/// This mechanism class provides a lock-free bounded FIFO queue for exactly
/// one producer thread calling `try_push` and one consumer thread calling
/// `try_pop`.
template <typename t_T, std::size_t t_CAPACITY> class SPSCRingBuffer final {
    static_assert((t_CAPACITY & (t_CAPACITY - 1)) == 0 && t_CAPACITY >= 2,
                  "Capacity must be a power of 2 and at least 2");
    static_assert(std::is_trivially_copyable_v<t_T>,
                  "T must be trivially copyable");

  private:
    // DATA

    alignas(k_CACHE_LINE) std::atomic<std::size_t> d_pushCursor{0};
    alignas(k_CACHE_LINE) std::atomic<std::size_t> d_popCursor{0};
    alignas(k_CACHE_LINE) std::array<t_T, t_CAPACITY> d_ring{};

    // NOT IMPLEMENTED

    SPSCRingBuffer(const SPSCRingBuffer&)            = delete;
    SPSCRingBuffer& operator=(const SPSCRingBuffer&) = delete;

  public:
    // CREATORS

    /// Create an empty `SPSCRingBuffer`.
    SPSCRingBuffer() = default;

    // MANIPULATORS

    /// Push the specified `item` into the ring if space is available and
    /// return `true`, or return `false` if the ring is full. Must be called by
    /// the producer thread only.
    [[nodiscard]] bool try_push(const t_T& item) noexcept;

    /// Pop the oldest item into the specified `out_item` if available and
    /// return `true`, or return `false` if the ring is empty. Must be called
    /// by the consumer thread only.
    [[nodiscard]] bool try_pop(t_T& out_item) noexcept;

    // ACCESSORS

    /// Return the fixed capacity of this ring buffer.
    [[nodiscard]] static constexpr std::size_t capacity() noexcept;
};

// ============================================================================
//                          INLINE DEFINITIONS
// ============================================================================

                         // --------------------
                         // class SPSCRingBuffer
                         // --------------------

// MANIPULATORS

template <typename t_T, std::size_t t_CAPACITY>
inline bool SPSCRingBuffer<t_T, t_CAPACITY>::try_push(const t_T& item) noexcept
{
    const std::size_t push_cursor = d_pushCursor.load(
        std::memory_order_relaxed);
    const std::size_t pop_cursor = d_popCursor.load(std::memory_order_acquire);
    if ((push_cursor - pop_cursor) == t_CAPACITY) {
        return false;                                                 // RETURN
    }
    d_ring[push_cursor & (t_CAPACITY - 1)] = item;
    d_pushCursor.store(push_cursor + 1, std::memory_order_release);
    return true;
}

template <typename t_T, std::size_t t_CAPACITY>
inline bool SPSCRingBuffer<t_T, t_CAPACITY>::try_pop(t_T& out_item) noexcept
{
    const std::size_t push_cursor = d_pushCursor.load(
        std::memory_order_acquire);
    const std::size_t pop_cursor = d_popCursor.load(std::memory_order_relaxed);
    if (push_cursor == pop_cursor) {
        return false;                                                 // RETURN
    }
    out_item = d_ring[pop_cursor & (t_CAPACITY - 1)];
    d_popCursor.store(pop_cursor + 1, std::memory_order_release);
    return true;
}

// ACCESSORS

template <typename t_T, std::size_t t_CAPACITY>
inline constexpr std::size_t
SPSCRingBuffer<t_T, t_CAPACITY>::capacity() noexcept
{
    return t_CAPACITY;
}

}  // close package namespace

#endif
