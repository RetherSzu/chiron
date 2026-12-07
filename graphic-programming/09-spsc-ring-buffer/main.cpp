// main.cpp                                                           -*-C++-*-

//@PURPOSE: Test `chiron::SPSCRingBuffer` boundary wrap-around and concurrency.
//
//@DESCRIPTION: Exercises `chiron::SPSCRingBuffer` from
// `<chiron/spsc_ring_buffer.hpp>` using `chiron::check` (active in both Debug
// and Release builds) and a 1M-item producer/consumer stress test.
// ```
//  xmake run graphic 09
// ```

// chiron
#include <chiron/check.hpp>
#include <chiron/spsc_ring_buffer.hpp>

// std
#include <array>
#include <cstddef>
#include <thread>

namespace {

using chiron::check;
using chiron::SPSCRingBuffer;

bool test_single_threaded_wrap_around()
{
    SPSCRingBuffer<int, 4> ring;
    int                    out = -1;

    if (!check(!ring.try_pop(out), "pop on empty ring returns false")) {
        return false;                                                 // RETURN
    }

    if (!check(ring.try_push(10) && ring.try_push(20) && ring.try_push(30) &&
                   ring.try_push(40),
               "push 4 items into capacity-4 ring")) {
        return false;                                                 // RETURN
    }
    if (!check(!ring.try_push(50), "push on full ring returns false")) {
        return false;                                                 // RETURN
    }

    if (!check(ring.try_pop(out) && out == 10, "first pop returns 10") ||
        !check(ring.try_pop(out) && out == 20, "second pop returns 20")) {
        return false;                                                 // RETURN
    }

    if (!check(ring.try_push(50) && ring.try_push(60),
               "wrap-around pushes succeed") ||
        !check(!ring.try_push(70), "ring is full again after wrap-around")) {
        return false;                                                 // RETURN
    }

    return check(ring.try_pop(out) && out == 30, "pop 30") &&
           check(ring.try_pop(out) && out == 40, "pop 40") &&
           check(ring.try_pop(out) && out == 50, "pop 50") &&
           check(ring.try_pop(out) && out == 60, "pop 60") &&
           check(!ring.try_pop(out), "ring is empty after draining");
}

bool test_spsc_multithreaded_stress()
{
    constexpr std::size_t             num_items = 1'000'000;
    SPSCRingBuffer<std::size_t, 1024> ring;
    bool                              ok = true;

    std::thread producer([&]() {
        for (std::size_t i = 0; i < num_items; ++i) {
            while (!ring.try_push(i)) {
            }
        }
    });

    std::thread consumer([&]() {
        std::size_t value = 0;
        for (std::size_t expected = 0; expected < num_items; ++expected) {
            while (!ring.try_pop(value)) {
            }
            if (value != expected) {
                check(false, "out-of-order or corrupted value from SPSC ring");
                ok = false;
                return;                                               // RETURN
            }
        }
    });

    producer.join();
    consumer.join();
    return ok;
}

}  // close unnamed namespace

int main()
{
    const std::array<chiron::TestCase, 2> tests = {{
        {"single_threaded_wrap_around", &test_single_threaded_wrap_around},
        {"spsc_multithreaded_stress", &test_spsc_multithreaded_stress},
    }};
    return chiron::run_tests(tests);
}
