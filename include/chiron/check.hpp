// check.hpp                                                          -*-C++-*-
#ifndef INCLUDED_CHIRON_CHECK
#define INCLUDED_CHIRON_CHECK

//@PURPOSE: Provide test and benchmark helpers that print chiron's protocol.
//
//@CLASSES:
//  chiron::TestCase: a named test function, for `run_tests`
//  chiron::BenchResult: the timing distribution `bench` measured
//
//@DESCRIPTION: This component provides what the `main` of an exercise needs
// to tell chiron-mentor how it went, in lines that a program reads without
// guessing:
// ```
//  CHIRON-TEST ok   <test>
//  CHIRON-TEST fail <test> <file>:<line> <message>
//  CHIRON-BENCH <name> p50_ns=<n> p99_ns=<n> p999_ns=<n> mean_ns=<n> iters=<n>
// ```
// `check` records the first failed condition of the current test, `report`
// prints the line of that test and starts the next one, and `run_tests` runs
// a list of test functions. Both return the exit code `main` returns: 0 if
// every test passed, 1 otherwise. A test that failed without a failed
// `check` prints its `fail` line without a location. `bench` times each call
// of a function and prints the distribution. Every other line an exercise
// prints is ignored, so its output stays readable by hand.
//
// `check` may be called from any thread, but a test must join its threads
// before it reports.
//
///Usage
///-----
// This section illustrates intended use of this component.
//
///Example 1: One Test in `main`
///- - - - - - - - - - - - - - -
// ```
//  int main()
//  {
//      std::vector<int> values = {3, 1, 2};
//      std::sort(values.begin(), values.end());
//
//      chiron::check(values.front() == 1, "the smallest value comes first");
//      return chiron::report("sorts_ascending");
//  }
// ```
//
///Example 2: A List of Tests
/// - - - - - - - - - - - - -
// A test function returns `false` as soon as one of its checks fails:
// ```
//  bool test_pop_after_push()
//  {
//      Queue queue;
//      int   value = 0;
//      if (!chiron::check(queue.try_push(42), "push into an empty queue")) {
//          return false;                                             // RETURN
//      }
//      return chiron::check(queue.try_pop(value) && value == 42,
//                           "pop returns what was pushed");
//  }
//
//  int main()
//  {
//      const std::array<chiron::TestCase, 1> tests = {{
//          {"pop_after_push", &test_pop_after_push},
//      }};
//      return chiron::run_tests(tests);
//  }
// ```
//
///Example 3: Timing a Loop
/// - - - - - - - - - - - -
// ```
//  const chiron::BenchResult result = chiron::bench(
//      "update_objects", 100, [&] { update_objects(objects); });
//
//  std::cout << "mean : " << result.d_mean_ns / 1e6 << " ms\n";
// ```

// std
#include <algorithm>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <source_location>
#include <span>
#include <string_view>
#include <vector>

namespace chiron {

/// This simple `struct` names one test function for `run_tests`.
struct TestCase {
    // DATA

    const char* d_name_p;    // name in the protocol line, without whitespace
    bool (*d_function_p)();  // runs the test, `false` if it failed
};

/// This simple `struct` holds the distribution of the times `bench`
/// measured, in nanoseconds per call.
struct BenchResult {
    // DATA

    std::int64_t d_p50_ns;      // median
    std::int64_t d_p99_ns;      // 99th percentile
    std::int64_t d_p999_ns;     // 99.9th percentile
    double       d_mean_ns;     // mean
    std::size_t  d_iterations;  // number of calls timed
};

// FREE FUNCTIONS

/// Return the specified `condition`. If it is `false` and no earlier check
/// of the current test failed, record the specified `message` and the
/// specified `where` as the failure of the test, for `report` to print. The
/// behavior is undefined unless `message` is a null-terminated string that
/// lives until the test reports, such as a string literal.
bool check(bool                 condition,
           const char*          message,
           std::source_location where = std::source_location::current());

/// Print the protocol line of the current test under the specified `name`,
/// and start the next test. The test failed if one of its checks failed, or
/// if the optionally specified `passed` is `false`. Return 0 if the test
/// passed, and 1 otherwise. The behavior is undefined unless `name` holds no
/// whitespace.
int report(const char* name, bool passed = true);

/// Run each of the specified `tests` in order and report it, then print how
/// many passed and failed. Return 0 if every test passed, and 1 otherwise.
int run_tests(std::span<const TestCase> tests);

/// Prevent the compiler from optimizing away the specified `value`.
template <class t_T> void do_not_optimize(const t_T& value) noexcept;

/// Prevent the compiler from reordering or eliminating memory operations
/// across this call.
void clobber_memory() noexcept;

/// Call the specified `body` for `warmup` unmeasured iterations, then time
/// `iterations` calls, print the `CHIRON-BENCH` line of the specified `name`,
/// and return the distribution of the times. The behavior is undefined unless
/// `0 < iterations` and `name` holds no whitespace.
template <class t_BODY>
BenchResult bench(const char*   name,
                  std::size_t   iterations,
                  const t_BODY& body,
                  std::size_t   warmup);

/// Same as the 4-argument `bench`, choosing an automatic warmup count
/// (`min(5, max(1, iterations / 10))`).
template <class t_BODY>
BenchResult
bench(const char* name, std::size_t iterations, const t_BODY& body);

// ============================================================================
//                          INLINE DEFINITIONS
// ============================================================================

namespace check_detail {

/// This simple `struct` holds the first failed check of the current test.
struct Failure {
    // DATA

    std::atomic<bool>    d_failed{false};        // a check of the test failed
    const char*          d_message_p = nullptr;  // message of the first one
    std::source_location d_where;                // location of the first one
};

/// Return the record of the first failed check of the current test.
inline Failure& current_failure()
{
    static Failure s_failure;
    return s_failure;
}

/// Return the specified `path` without its directories.
inline std::string_view file_name(std::string_view path)
{
    const std::size_t slash = path.find_last_of('/');
    return slash == std::string_view::npos ? path : path.substr(slash + 1);
}

/// Return the element of the specified `sorted` samples that the specified
/// `per_mille` thousandths of them do not exceed. The behavior is undefined
/// unless `sorted` is not empty.
inline std::int64_t percentile(const std::vector<std::int64_t>& sorted,
                               std::size_t                      per_mille)
{
    const std::size_t index = std::min(sorted.size() * per_mille / 1000,
                                       sorted.size() - 1);
    return sorted[index];
}

}  // close namespace check_detail

// FREE FUNCTIONS

inline bool
check(bool condition, const char* message, std::source_location where)
{
    if (!condition) {
        check_detail::Failure& failure = check_detail::current_failure();
        if (!failure.d_failed.exchange(true)) {
            failure.d_message_p = message;
            failure.d_where     = where;
        }
    }
    return condition;
}

inline int report(const char* name, bool passed)
{
    check_detail::Failure& failure = check_detail::current_failure();
    const bool             failed  = failure.d_failed.exchange(false);
    if (!failed && passed) {
        std::cout << "CHIRON-TEST ok   " << name << '\n';
        return 0;                                                     // RETURN
    }

    std::cout << "CHIRON-TEST fail " << name;
    if (failed) {
        std::cout << ' '
                  << check_detail::file_name(failure.d_where.file_name())
                  << ':' << failure.d_where.line() << ' '
                  << failure.d_message_p;
    }
    std::cout << '\n';
    return 1;
}

inline int run_tests(std::span<const TestCase> tests)
{
    std::size_t failed = 0;
    for (const TestCase& test : tests) {
        const bool passed = test.d_function_p();
        if (report(test.d_name_p, passed) != 0) {
            ++failed;
        }
    }

    std::cout << '\n'
              << tests.size() - failed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}

template <class t_T> inline void do_not_optimize(const t_T& value) noexcept
{
#if defined(__clang__) || defined(__GNUC__)
    // NOLINTNEXTLINE(hicpp-no-assembler)
    asm volatile("" : : "r,m"(value) : "memory");
#else
    volatile const t_T* sink = &value;
    (void)sink;
#endif
}

inline void clobber_memory() noexcept
{
#if defined(__clang__) || defined(__GNUC__)
    // NOLINTNEXTLINE(hicpp-no-assembler)
    asm volatile("" : : : "memory");
#endif
}

template <class t_BODY>
BenchResult bench(const char*   name,
                  std::size_t   iterations,
                  const t_BODY& body,
                  std::size_t   warmup)
{
    assert(0 < iterations);

#ifndef NDEBUG
    static bool s_warned_debug = false;
    if (!s_warned_debug) {
        s_warned_debug = true;
        std::cerr << "[chiron::bench] WARNING: running without NDEBUG "
                     "(debug build?)\n";
    }
#endif

    for (std::size_t i = 0; i < warmup; ++i) {
        body();
        clobber_memory();
    }

    std::vector<std::int64_t> samples(iterations);
    for (std::int64_t& sample : samples) {
        using std::chrono::nanoseconds;
        using std::chrono::steady_clock;

        clobber_memory();
        const steady_clock::time_point start = steady_clock::now();
        body();
        clobber_memory();
        const steady_clock::time_point end = steady_clock::now();
        sample = std::chrono::duration_cast<nanoseconds>(end - start).count();
    }
    std::sort(samples.begin(), samples.end());

    double total = 0.0;
    for (const std::int64_t sample : samples) {
        total += static_cast<double>(sample);
    }

    const BenchResult result = {check_detail::percentile(samples, 500),
                                check_detail::percentile(samples, 990),
                                check_detail::percentile(samples, 999),
                                total / static_cast<double>(samples.size()),
                                samples.size()};

    std::cout << "CHIRON-BENCH " << name << " p50_ns=" << result.d_p50_ns
              << " p99_ns=" << result.d_p99_ns
              << " p999_ns=" << result.d_p999_ns
              << " mean_ns=" << static_cast<std::int64_t>(result.d_mean_ns)
              << " iters=" << result.d_iterations << '\n';
    return result;
}

template <class t_BODY>
BenchResult bench(const char* name, std::size_t iterations, const t_BODY& body)
{
    const std::size_t auto_warmup = std::min<std::size_t>(
        5, std::max<std::size_t>(1, iterations / 10));
    return bench(name, iterations, body, auto_warmup);
}

}  // close package namespace

#endif
