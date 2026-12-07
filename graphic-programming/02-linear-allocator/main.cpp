// main.cpp                                                           -*-C++-*-

//@PURPOSE: Test `chiron::LinearAllocator` (bump allocation, alignment, clear).
//
//@DESCRIPTION: Exercises `chiron::LinearAllocator` from
// `<chiron/linear_allocator.hpp>`: sequential allocation, capacity exhaustion,
// power-of-2 alignment, `clear()` reuse, and zero heap allocation on the hot
// path.
// ```
//  xmake run graphic 02
// ```

// chiron
#include <chiron/check.hpp>
#include <chiron/linear_allocator.hpp>
#include <chiron/no_alloc_guard.hpp>

// std
#include <array>
#include <cstdint>
#include <iostream>

namespace {

bool test_allocates_then_clears()
{
    chiron::LinearAllocator allocator(1024);

    const chiron::AllocScope scope;
    const void* const        p1 = allocator.allocate(100);
    const void* const        p2 = allocator.allocate(1000);
    allocator.clear();
    const void* const p3 = allocator.allocate(500);

    std::cout << std::boolalpha << "p1 = allocate(100)  : allocated "
              << (p1 != nullptr) << '\n'
              << "p2 = allocate(1000) : allocated " << (p2 != nullptr) << '\n'
              << "clear()\n"
              << "p3 = allocate(500)  : allocated " << (p3 != nullptr)
              << ", same address as p1 " << (p3 == p1) << '\n';

    return chiron::check(scope.allocations() == 0,
                         "allocate/clear must not hit global operator new") &&
           chiron::check(p1 != nullptr, "100 of 1024 free bytes fit") &&
           chiron::check(p2 == nullptr, "1000 more bytes do not fit") &&
           chiron::check(p3 == p1,
                         "after clear, allocation restarts at the start");
}

bool test_aligned_allocations()
{
    chiron::LinearAllocator allocator(512);

    const void* const p1 = allocator.allocate(3, 1);
    const void* const p2 = allocator.allocate(16, 64);
    const void* const p3 = allocator.allocate(8, 128);

    if (!chiron::check(p1 != nullptr && p2 != nullptr && p3 != nullptr,
                       "aligned allocations fit in 512 bytes")) {
        return false;                                                 // RETURN
    }

    const auto addr2 = reinterpret_cast<std::uintptr_t>(p2);
    const auto addr3 = reinterpret_cast<std::uintptr_t>(p3);
    return chiron::check((addr2 % 64U) == 0, "p2 must be 64-byte aligned") &&
           chiron::check((addr3 % 128U) == 0, "p3 must be 128-byte aligned");
}

}  // close unnamed namespace

int main()
{
    const std::array<chiron::TestCase, 2> tests = {{
        {"allocates_then_clears", &test_allocates_then_clears},
        {"aligned_allocations", &test_aligned_allocations},
    }};
    return chiron::run_tests(tests);
}
