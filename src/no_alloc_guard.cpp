// no_alloc_guard.cpp                                                 -*-C++-*-

// chiron
#include <chiron/no_alloc_guard.hpp>

// std
#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <new>

namespace chiron::alloc_detail {

std::atomic<std::size_t>& global_alloc_count() noexcept
{
    static std::atomic<std::size_t> s_count{0};
    return s_count;
}

}  // close namespace chiron::alloc_detail

#ifndef CHIRON_SANITIZER_ACTIVE

namespace {

void* alloc_bytes(std::size_t size) noexcept
{
    chiron::alloc_detail::global_alloc_count().fetch_add(
        1, std::memory_order_relaxed);
    void* ptr = std::malloc(size == 0 ? 1 : size);
    if (ptr == nullptr) {
        std::abort();
    }
    return ptr;
}

void* alloc_aligned_bytes(std::size_t      size,
                          std::align_val_t alignment) noexcept
{
    chiron::alloc_detail::global_alloc_count().fetch_add(
        1, std::memory_order_relaxed);
    const std::size_t align   = static_cast<std::size_t>(alignment);
    const std::size_t eff_sz  = size == 0 ? align : size;
    const std::size_t rounded = (eff_sz + align - 1) & ~(align - 1);
    void*             ptr     = std::aligned_alloc(align, rounded);
    if (ptr == nullptr) {
        std::abort();
    }
    return ptr;
}

}  // close unnamed namespace

// NOLINTBEGIN(readability-inconsistent-declaration-parameter-name)
void* operator new(std::size_t count)
{
    return alloc_bytes(count);
}

void* operator new[](std::size_t count)
{
    return alloc_bytes(count);
}

void* operator new(std::size_t count, std::align_val_t alignment)
{
    return alloc_aligned_bytes(count, alignment);
}

void* operator new[](std::size_t count, std::align_val_t alignment)
{
    return alloc_aligned_bytes(count, alignment);
}

void operator delete(void* ptr) noexcept
{
    std::free(ptr);
}

void operator delete[](void* ptr) noexcept
{
    std::free(ptr);
}

void operator delete(void* ptr, std::size_t size) noexcept
{
    (void)size;
    std::free(ptr);
}

void operator delete[](void* ptr, std::size_t size) noexcept
{
    (void)size;
    std::free(ptr);
}

void operator delete(void* ptr, std::align_val_t alignment) noexcept
{
    (void)alignment;
    std::free(ptr);
}

void operator delete[](void* ptr, std::align_val_t alignment) noexcept
{
    (void)alignment;
    std::free(ptr);
}

void operator delete(void*            ptr,
                     std::size_t      size,
                     std::align_val_t alignment) noexcept
{
    (void)size;
    (void)alignment;
    std::free(ptr);
}

void operator delete[](void*            ptr,
                       std::size_t      size,
                       std::align_val_t alignment) noexcept
{
    (void)size;
    (void)alignment;
    std::free(ptr);
}
// NOLINTEND(readability-inconsistent-declaration-parameter-name)

#endif  // CHIRON_SANITIZER_ACTIVE
