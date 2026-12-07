// no_alloc_guard.hpp                                                 -*-C++-*-
#ifndef INCLUDED_CHIRON_NO_ALLOC_GUARD
#define INCLUDED_CHIRON_NO_ALLOC_GUARD

//@PURPOSE: Provide a scoped guard that counts global `operator new` calls.
//
//@CLASSES:
//  chiron::AllocScope: RAII scope measuring heap allocations made inside it
//
//@DESCRIPTION: Use `chiron::AllocScope` to verify that a hot path performs
// zero heap allocations via global `operator new`:
// ```
//  const chiron::AllocScope scope;
//  book.add_order(1, Side::e_BID, 100, 10);
//  chiron::check(scope.allocations() == 0, "hot path must not allocate");
// ```
// Under AddressSanitizer or ThreadSanitizer, global `operator new` is left to
// the sanitizer runtime and `AllocScope::allocations()` reports 0 (check
// `AllocScope::k_ENABLED` if needed).

// std
#include <atomic>
#include <cstddef>

#ifdef __has_feature
#if __has_feature(address_sanitizer) || __has_feature(thread_sanitizer)
#define CHIRON_SANITIZER_ACTIVE 1
#endif
#endif
#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
#define CHIRON_SANITIZER_ACTIVE 1
#endif

namespace chiron {

namespace alloc_detail {

/// Return the global counter incremented by `chiron`'s `operator new` hooks.
std::atomic<std::size_t>& global_alloc_count() noexcept;

}  // close namespace alloc_detail

                         // ================
                         // class AllocScope
                         // ================

/// This scoped guard records the global `operator new` count on construction
/// and reports how many allocations happened since then.
class AllocScope final {
  private:
    // DATA

    std::size_t d_start;  // global allocation count at scope entry

    // NOT IMPLEMENTED

    AllocScope(const AllocScope&)            = delete;
    AllocScope& operator=(const AllocScope&) = delete;

  public:
    // CLASS DATA

#ifdef CHIRON_SANITIZER_ACTIVE
    static constexpr bool k_ENABLED = false;
#else
    static constexpr bool k_ENABLED = true;
#endif

    // CREATORS

    /// Capture the current global allocation count.
    AllocScope() noexcept
    : d_start(
          alloc_detail::global_alloc_count().load(std::memory_order_relaxed))
    {
    }

    // ACCESSORS

    /// Return the number of global `operator new` calls since this scope was
    /// constructed.
    [[nodiscard]] std::size_t allocations() const noexcept
    {
        return alloc_detail::global_alloc_count().load(
                   std::memory_order_relaxed) -
               d_start;
    }
};

}  // close package namespace

#endif
