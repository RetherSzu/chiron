// main.cpp                                                           -*-C++-*-

#include <atomic>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <thread>
#include <type_traits>

namespace {

constexpr std::size_t k_CACHE_LINE = 128;

template <typename t_T, std::size_t t_Capacity> class SPSCRingBuffer {
    static_assert((t_Capacity & (t_Capacity - 1)) == 0 && t_Capacity >= 2,
                  "Capacity must be a power of 2 and at least 2");
    static_assert(std::is_trivially_copyable_v<t_T>,
                  "T must be trivially copyable for this exercise");

  private:
    // DATA

    alignas(k_CACHE_LINE) std::atomic<std::size_t> d_pushCursor{0};
    alignas(k_CACHE_LINE) std::atomic<std::size_t> d_popCursor{0};

    alignas(k_CACHE_LINE) t_T d_ring[t_Capacity];

  public:
    // MANIPULATORS

    bool try_push(const t_T& item);

    bool try_pop(t_T& outItem);
};


// --------------------
// class SPSCRingBuffer
// --------------------

template <typename t_T, std::size_t t_Capacity>
bool SPSCRingBuffer<t_T, t_Capacity>::try_push(const t_T& item)
{
    auto pushCursor = d_pushCursor.load(std::memory_order_relaxed);
    auto popCursor  = d_popCursor.load(std::memory_order_acquire);
    if ((pushCursor - popCursor) == t_Capacity) {
        return false;
    }
    d_ring[pushCursor & (t_Capacity - 1)] = item;
    d_pushCursor.store(pushCursor + 1, std::memory_order_release);
    return true;
}

template <typename t_T, std::size_t t_Capacity>
bool SPSCRingBuffer<t_T, t_Capacity>::try_pop(t_T& outItem)
{
    auto pushCursor = d_pushCursor.load(std::memory_order_acquire);
    auto popCursor  = d_popCursor.load(std::memory_order_relaxed);
    if (pushCursor == popCursor) {
        return false;
    }
    outItem = d_ring[popCursor & (t_Capacity - 1)];
    d_popCursor.store(popCursor + 1, std::memory_order_release);
    return true;
}

}  // close unnamed space

int main()
{
    // 1. Single-threaded boundary & wrap-around tests
    {
        SPSCRingBuffer<int, 4> ring;
        int                    out = -1;

        assert(!ring.try_pop(out));

        assert(ring.try_push(10));
        assert(ring.try_push(20));
        assert(ring.try_push(30));
        assert(ring.try_push(40));
        assert(!ring.try_push(50));  // Full

        assert(ring.try_pop(out) && out == 10);
        assert(ring.try_pop(out) && out == 20);

        assert(ring.try_push(50));  // Wrap around
        assert(ring.try_push(60));
        assert(!ring.try_push(70));  // Full again

        assert(ring.try_pop(out) && out == 30);
        assert(ring.try_pop(out) && out == 40);
        assert(ring.try_pop(out) && out == 50);
        assert(ring.try_pop(out) && out == 60);
        assert(!ring.try_pop(out));  // Empty
    }

    // 2. Multi-threaded SPSC stress test
    {
        constexpr std::size_t             k_NUM_ITEMS = 1'000'000;
        SPSCRingBuffer<std::size_t, 1024> ring;

        std::thread producer([&]() {
            for (std::size_t i = 0; i < k_NUM_ITEMS; ++i) {
                while (!ring.try_push(i)) {
                }
            }
        });

        std::thread consumer([&]() {
            std::size_t value = 0;
            for (std::size_t expected = 0; expected < k_NUM_ITEMS;
                 ++expected) {
                while (!ring.try_pop(value)) {
                }
                assert(value == expected);
            }
        });

        producer.join();
        consumer.join();
    }

    std::cout << "All SPSCRingBuffer tests passed!\n";
    return 0;
}
