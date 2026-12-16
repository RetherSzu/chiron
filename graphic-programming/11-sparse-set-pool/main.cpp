// main.cpp                                                           -*-C++-*-

// chiron
#include <chiron/check.hpp>
#include <chiron/handle_manager.hpp>
#include <chiron/no_alloc_guard.hpp>

// std
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <span>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

                         // ===================
                         // class SparseSetPool
                         // ===================

/// This container stores components of the parameterized `Component` type in
/// dense contiguous arrays indexed by `chiron::Handle` via a sparse lookup
/// table, supporting O(1) swap-and-pop removal and O(size()) single-pass
/// stable `erase_if` with zero hot-path heap allocations.
template <class t_COMPONENT> class SparseSetPool final {
  private:
    // CLASS DATA

    static constexpr std::uint32_t k_INVALID =
        std::numeric_limits<std::uint32_t>::max();

    // DATA

    std::vector<std::uint32_t>  d_sparse;      // entity index -> dense index
    std::vector<chiron::Handle> d_entities;    // dense parallel handle array
    std::vector<t_COMPONENT>    d_components;  // dense contiguous components

  public:
    // CREATORS

    /// Create a `SparseSetPool` with pre-allocated storage for the specified
    /// `max_entities` entity slots.
    explicit SparseSetPool(std::size_t max_entities)
    : d_sparse(max_entities, k_INVALID)
    {
        d_entities.reserve(max_entities);
        d_components.reserve(max_entities);
    }

    // MANIPULATORS

    /// Construct a `t_COMPONENT` in place for the specified `entity` using the
    /// specified `args` and return a pointer to it. Return `nullptr` if
    /// `entity` is invalid, out of range, or its slot index is already
    /// occupied.
    template <class... t_ARGS>
    [[nodiscard]] t_COMPONENT* emplace(chiron::Handle entity, t_ARGS&&... args)
    {
        if (entity.raw() == 0 || entity.index() >= capacity() ||
            d_sparse[entity.index()] != k_INVALID) {
            return nullptr;                                           // RETURN
        }

        d_entities.push_back(entity);
        d_components.emplace_back(std::forward<t_ARGS>(args)...);
        d_sparse[entity.index()] = static_cast<std::uint32_t>(
            d_entities.size() - 1);

        return &d_components.back();
    }

    /// Remove the component associated with the specified `entity` in O(1)
    /// time via swap-and-pop. Return `true` if removed, `false` otherwise.
    bool remove(chiron::Handle entity) noexcept
    {
        if (!contains(entity)) {
            return false;                                             // RETURN
        }

        const auto dense_idx = d_sparse[entity.index()];
        const auto last_idx  = d_entities.size() - 1;

        if (dense_idx != last_idx) {
            const auto last_entity        = d_entities.back();
            d_entities[dense_idx]         = last_entity;
            d_components[dense_idx]       = std::move(d_components.back());
            d_sparse[last_entity.index()] = dense_idx;
        }

        d_entities.pop_back();
        d_components.pop_back();
        d_sparse[entity.index()] = k_INVALID;
        return true;
    }

    /// Remove every entry for which `pred(entity, component)` returns `true`
    /// in a single O(size()) pass, preserving the relative order of surviving
    /// elements. Return the number of erased entries.
    template <class t_PREDICATE> std::size_t erase_if(t_PREDICATE&& pred)
    {
        std::size_t write_idx = 0;

        for (std::size_t read_idx = 0; read_idx < d_entities.size();
             ++read_idx) {
            if (pred(d_entities[read_idx], d_components[read_idx])) {
                d_sparse[d_entities[read_idx].index()] = k_INVALID;
            } else {
                if (write_idx != read_idx) {
                    d_entities[write_idx]   = d_entities[read_idx];
                    d_components[write_idx] = std::move(
                        d_components[read_idx]);
                    d_sparse[d_entities[write_idx].index()] =
                        static_cast<std::uint32_t>(write_idx);
                }
                ++write_idx;
            }
        }

        const auto erased = d_entities.size() - write_idx;

        d_entities.erase(d_entities.begin() +
                             static_cast<std::ptrdiff_t>(write_idx),
                         d_entities.end());
        d_components.erase(d_components.begin() +
                               static_cast<std::ptrdiff_t>(write_idx),
                           d_components.end());

        return erased;
    }

    /// Remove all components in O(size()) time without deallocating storage.
    void clear() noexcept
    {
        for (const chiron::Handle entity : d_entities) {
            d_sparse[entity.index()] = k_INVALID;
        }

        d_entities.clear();
        d_components.clear();
    }

    /// Return a pointer to the component of the specified `entity`, or
    /// `nullptr` if not present.
    [[nodiscard]] t_COMPONENT* try_get(chiron::Handle entity) noexcept
    {
        if (!contains(entity)) {
            return nullptr;                                           // RETURN
        }

        return &d_components[d_sparse[entity.index()]];
    }

    /// Return a mutable view over the dense contiguous component array.
    [[nodiscard]] std::span<t_COMPONENT> components() noexcept
    {
        return d_components;
    }

    // ACCESSORS

    /// Return `true` if the specified `entity` (matching both index and
    /// generation) currently has a component in this pool.
    [[nodiscard]] bool contains(chiron::Handle entity) const noexcept
    {
        if (entity.raw() == 0 || entity.index() >= capacity() ||
            d_sparse[entity.index()] == k_INVALID) {
            return false;                                             // RETURN
        }

        const auto dense_idx = d_sparse[entity.index()];
        return d_entities[dense_idx] == entity;
    }

    /// Return a pointer to the component of the specified `entity`, or
    /// `nullptr` if not present.
    [[nodiscard]] const t_COMPONENT*
    try_get(chiron::Handle entity) const noexcept
    {
        if (!contains(entity)) {
            return nullptr;                                           // RETURN
        }

        return &d_components[d_sparse[entity.index()]];
    }

    /// Return a read-only view over the dense contiguous component array.
    [[nodiscard]] std::span<const t_COMPONENT> components() const noexcept
    {
        return d_components;
    }

    /// Return a read-only view over the dense owning handle array.
    [[nodiscard]] std::span<const chiron::Handle> entities() const noexcept
    {
        return d_entities;
    }

    /// Return the number of active components in this pool.
    [[nodiscard]] std::size_t size() const noexcept
    {
        return d_components.size();
    }

    /// Return the maximum number of entity slots supported by this pool.
    [[nodiscard]] std::size_t capacity() const noexcept
    {
        return d_sparse.size();
    }

    /// Return `true` if this pool holds no components.
    [[nodiscard]] bool empty() const noexcept
    {
        return d_components.empty();
    }
};

/// Non-default-constructible component used to verify that `erase_if` does not
/// require `COMPONENT` to be default-constructible.
class TagComponent final {
  private:
    // DATA

    std::uint32_t d_id;
    bool          d_alive;

  public:
    // CREATORS

    TagComponent(std::uint32_t id, bool alive) noexcept
    : d_id(id)
    , d_alive(alive)
    {
    }

    // ACCESSORS

    [[nodiscard]] std::uint32_t id() const noexcept
    {
        return d_id;
    }

    [[nodiscard]] bool alive() const noexcept
    {
        return d_alive;
    }
};

/// 32-byte gameplay transform component used for the cache-locality benchmark.
struct Transform {
    // DATA

    float d_x  = 0.0F;
    float d_y  = 0.0F;
    float d_z  = 0.0F;
    float d_vx = 1.0F;
    float d_vy = 0.5F;
    float d_vz = -0.25F;
    float d_s  = 1.0F;
    float d_w  = 0.0F;
};

/// Build a synthetic `chiron::Handle` from explicit `index` and `generation`.
[[nodiscard]] constexpr chiron::Handle
make_handle(std::uint16_t index, std::uint16_t generation) noexcept
{
    return chiron::Handle{(static_cast<std::uint32_t>(generation) << 16U) |
                          index};
}

bool test_traced_example()
{
    SparseSetPool<int>   pool(6);
    const chiron::Handle h1 = make_handle(1, 2);
    const chiron::Handle h4 = make_handle(4, 2);
    const chiron::Handle h2 = make_handle(2, 2);

    const int* p1 = pool.emplace(h1, 10);
    const int* p4 = pool.emplace(h4, 40);
    const int* p2 = pool.emplace(h2, 20);
    if (!chiron::check(p1 != nullptr && p4 != nullptr && p2 != nullptr,
                       "emplace must return non-null pointers")) {
        return false;
    }
    if (!chiron::check(pool.size() == 3, "expected size 3 after 3 emplaces")) {
        return false;
    }
    if (!chiron::check(pool.emplace(h1, 99) == nullptr,
                       "duplicate emplace must return nullptr")) {
        return false;
    }

    if (!chiron::check(pool.remove(h1), "remove(h1) must succeed")) {
        return false;
    }
    if (!chiron::check(!pool.contains(h1) && pool.try_get(h1) == nullptr,
                       "removed entity must no longer be present")) {
        return false;
    }
    if (!chiron::check(pool.size() == 2 && pool.entities()[0] == h2 &&
                           pool.entities()[1] == h4,
                       "swap-and-pop must move last element (h2) to slot 0")) {
        return false;
    }
    const int* got2 = pool.try_get(h2);
    const int* got4 = pool.try_get(h4);
    if (!chiron::check(got2 != nullptr && *got2 == 20 && got4 != nullptr &&
                           *got4 == 40,
                       "surviving components must remain accessible")) {
        return false;
    }

    const std::size_t erased = pool.erase_if([](chiron::Handle /*entity*/,
                                                int value) {
        return value == 20;
    });
    if (!chiron::check(erased == 1 && pool.size() == 1 &&
                           pool.entities()[0] == h4 &&
                           pool.components()[0] == 40,
                       "erase_if must remove 20 and keep h4")) {
        return false;
    }
    return chiron::check(!pool.contains(h2) && pool.contains(h4),
                         "sparse lookup must match post-erase_if state");
}

bool test_generational_aba_and_bounds()
{
    chiron::HandleManager hm(16);
    SparseSetPool<int>    pool(16);

    const chiron::Handle invalid{0};
    const chiron::Handle oob = make_handle(16, 1);
    if (!chiron::check(pool.emplace(invalid, 1) == nullptr &&
                           pool.emplace(oob, 1) == nullptr,
                       "invalid or out-of-range handles must be rejected")) {
        return false;
    }
    if (!chiron::check(
            !pool.contains(invalid) && !pool.contains(oob) &&
                !pool.remove(invalid) && !pool.remove(oob),
            "contains/remove on invalid or oob must return false")) {
        return false;
    }

    const chiron::Handle h1 = hm.create_object();
    if (!chiron::check(pool.emplace(h1, 111) != nullptr,
                       "emplace h1 must succeed")) {
        return false;
    }
    if (!chiron::check(pool.remove(h1), "remove h1 must succeed")) {
        return false;
    }
    hm.destroy_object(h1);

    const chiron::Handle h2 = hm.create_object();
    if (!chiron::check(h2.index() == h1.index() &&
                           h2.generation() != h1.generation(),
                       "HandleManager must reuse slot with bumped gen")) {
        return false;
    }
    if (!chiron::check(pool.emplace(h2, 222) != nullptr,
                       "emplace h2 must succeed")) {
        return false;
    }

    if (!chiron::check(!pool.contains(h1) && pool.try_get(h1) == nullptr &&
                           !pool.remove(h1),
                       "stale handle h1 must not match or remove h2")) {
        return false;
    }
    const int* got2 = pool.try_get(h2);
    return chiron::check(got2 != nullptr && *got2 == 222,
                         "h2 must remain intact after stale h1 queries");
}

bool test_remove_last_and_clear()
{
    chiron::HandleManager hm(8);
    SparseSetPool<int>    pool(8);

    const chiron::Handle a = hm.create_object();
    const chiron::Handle b = hm.create_object();
    if (!chiron::check(pool.emplace(a, 1) != nullptr &&
                           pool.emplace(b, 2) != nullptr,
                       "emplace a and b must succeed")) {
        return false;
    }
    if (!chiron::check(pool.remove(b) && !pool.contains(b) && pool.size() == 1,
                       "removing last dense element must leave a intact")) {
        return false;
    }
    if (!chiron::check(pool.remove(a) && pool.empty() && !pool.contains(a),
                       "removing final element must leave pool empty")) {
        return false;
    }
    if (!chiron::check(pool.emplace(a, 7) != nullptr &&
                           pool.emplace(b, 8) != nullptr,
                       "re-emplacing after remove must succeed")) {
        return false;
    }
    pool.clear();
    if (!chiron::check(pool.empty() && !pool.contains(a) && !pool.contains(b),
                       "clear must reset size and sparse entries")) {
        return false;
    }
    return chiron::check(pool.emplace(a, 42) != nullptr &&
                             *pool.try_get(a) == 42,
                         "pool must remain usable after clear");
}

bool test_stable_erase_if_non_default()
{
    chiron::HandleManager       hm(32);
    SparseSetPool<TagComponent> pool(32);

    std::vector<chiron::Handle> handles;
    handles.reserve(10);
    for (std::uint32_t i = 0; i < 10; ++i) {
        const chiron::Handle h = hm.create_object();
        handles.push_back(h);
        const bool alive = (i % 2 == 0);
        if (!chiron::check(pool.emplace(h, i, alive) != nullptr,
                           "emplace TagComponent must succeed")) {
            return false;
        }
    }

    const std::size_t erased_none = pool.erase_if(
        [](chiron::Handle /*h*/, const TagComponent& /*c*/) { return false; });
    if (!chiron::check(erased_none == 0 && pool.size() == 10,
                       "erase_if with false predicate must erase 0")) {
        return false;
    }

    const std::size_t erased = pool.erase_if([](chiron::Handle /*h*/,
                                                const TagComponent& c) {
        return !c.alive();
    });
    if (!chiron::check(erased == 5 && pool.size() == 5,
                       "erase_if must remove the 5 odd dead entries")) {
        return false;
    }

    const auto dense_comps    = pool.components();
    const auto dense_entities = pool.entities();
    for (std::size_t k = 0; k < 5; ++k) {
        const std::uint32_t expected_id = static_cast<std::uint32_t>(k * 2);
        if (!chiron::check(dense_comps[k].id() == expected_id &&
                               dense_entities[k] == handles[expected_id],
                           "erase_if must preserve relative survivor order")) {
            return false;
        }
        const TagComponent* looked_up = pool.try_get(handles[expected_id]);
        if (!chiron::check(looked_up != nullptr &&
                               looked_up->id() == expected_id,
                           "sparse lookup must point to compacted position")) {
            return false;
        }
        if (!chiron::check(!pool.contains(handles[expected_id + 1]),
                           "erased entity must not be contained")) {
            return false;
        }
    }

    const std::size_t erased_all = pool.erase_if(
        [](chiron::Handle /*h*/, const TagComponent& /*c*/) { return true; });
    return chiron::check(erased_all == 5 && pool.empty(),
                         "erase_if(true) must empty the pool");
}

bool test_zero_alloc_hot_path()
{
    constexpr std::size_t k_CAP = 1024;
    chiron::HandleManager hm(k_CAP);
    SparseSetPool<int>    pool(k_CAP);

    std::vector<chiron::Handle> handles;
    handles.reserve(k_CAP);
    for (std::size_t i = 0; i < k_CAP; ++i) {
        handles.push_back(hm.create_object());
    }

    const chiron::AllocScope scope;
    for (std::size_t i = 0; i < k_CAP; ++i) {
        if (pool.emplace(handles[i], static_cast<int>(i)) == nullptr) {
            return chiron::check(false, "emplace in zero-alloc test failed");
        }
    }
    for (std::size_t i = 0; i < k_CAP; i += 4) {
        if (!pool.remove(handles[i])) {
            return chiron::check(false, "remove in zero-alloc test failed");
        }
    }
    const std::size_t erased = pool.erase_if([](chiron::Handle /*h*/, int v) {
        return (v % 3) == 0;
    });
    pool.clear();

    return chiron::check(erased > 0 && pool.empty(),
                         "hot-path ops must execute expected work") &&
           chiron::check(scope.allocations() == 0,
                         "hot path must perform 0 heap allocations");
}

void run_benchmarks()
{
    constexpr std::size_t k_COUNT = 50'000;
    constexpr std::size_t k_ITERS = 200;

    chiron::HandleManager                        hm(k_COUNT);
    SparseSetPool<Transform>                     pool(k_COUNT);
    std::unordered_map<std::uint32_t, Transform> map;
    map.reserve(k_COUNT);

    std::vector<chiron::Handle> handles;
    handles.reserve(k_COUNT);
    for (std::size_t i = 0; i < k_COUNT; ++i) {
        const chiron::Handle h = hm.create_object();
        handles.push_back(h);
        Transform t;
        t.d_x = static_cast<float>(i);
        (void)pool.emplace(h, t);
        map.emplace(h.raw(), t);
    }

    float                     sink      = 0.0F;
    const chiron::BenchResult dense_res = chiron::bench(
        "sparse_set_iterate_50k", k_ITERS, [&]() {
            float acc = 0.0F;
            for (Transform& t : pool.components()) {
                t.d_x += t.d_vx * 0.016F;
                t.d_y += t.d_vy * 0.016F;
                t.d_z += t.d_vz * 0.016F;
                acc += t.d_x;
            }
            sink += acc;
        });

    const chiron::BenchResult map_res = chiron::bench(
        "unordered_map_iterate_50k", k_ITERS, [&]() {
            float acc = 0.0F;
            for (auto& [key, t] : map) {
                t.d_x += t.d_vx * 0.016F;
                t.d_y += t.d_vy * 0.016F;
                t.d_z += t.d_vz * 0.016F;
                acc += t.d_x;
            }
            sink += acc;
        });

    std::size_t               erased_total = 0;
    const chiron::BenchResult erase_res    = chiron::bench(
        "sparse_set_erase_if_50pct_50k", 50, [&]() {
            pool.clear();
            for (std::size_t i = 0; i < k_COUNT; ++i) {
                Transform t;
                t.d_x = static_cast<float>(i);
                (void)pool.emplace(handles[i], t);
            }
            erased_total += pool.erase_if([](chiron::Handle h,
                                             const Transform& /*t*/) {
                return (h.index() & 1U) == 0U;
            });
        });

    std::cout << "\n--- Summary (N=" << k_COUNT << ", sink=" << sink
              << ", erased=" << erased_total << ") ---\n"
              << "sparse_set iterate   p50=" << dense_res.d_p50_ns
              << " ns  p99=" << dense_res.d_p99_ns << " ns\n"
              << "unordered_map iter   p50=" << map_res.d_p50_ns
              << " ns  p99=" << map_res.d_p99_ns << " ns\n"
              << "erase_if (50% dead)  p50=" << erase_res.d_p50_ns
              << " ns  p99=" << erase_res.d_p99_ns << " ns\n";
}

}  // close unnamed namespace

int main()
{
    const std::array<chiron::TestCase, 5> tests = {
        {
            {"traced_example", &test_traced_example},
            {"generational_aba_and_bounds", &test_generational_aba_and_bounds},
            {"remove_last_and_clear", &test_remove_last_and_clear},
            {"stable_erase_if_non_default", &test_stable_erase_if_non_default},
            {"zero_alloc_hot_path", &test_zero_alloc_hot_path},
        },
    };

    const int rc = chiron::run_tests(tests);
    if (rc == 0) {
        run_benchmarks();
    }
    return rc;
}
