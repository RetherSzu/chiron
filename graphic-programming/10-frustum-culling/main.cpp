// main.cpp                                                           -*-C++-*-

// chiron
#include <chiron/check.hpp>
#include <chiron/frustum_culling.hpp>
#include <chiron/no_alloc_guard.hpp>

// std
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <random>
#include <span>
#include <vector>

namespace {

using chiron::extract_frustum_planes;
using chiron::Frustum;
using chiron::Mat4;
using chiron::push_sphere;
using chiron::SphereSoA;

/// Return the 4x4 identity matrix.
[[nodiscard]] Mat4 make_identity() noexcept
{
    return Mat4{
        {
            1.0F,
            0.0F,
            0.0F,
            0.0F,
            0.0F,
            1.0F,
            0.0F,
            0.0F,
            0.0F,
            0.0F,
            1.0F,
            0.0F,
            0.0F,
            0.0F,
            0.0F,
            1.0F,
        },
    };
}

/// Baseline branchy frustum culling over the specified `spheres` against
/// `frustum`, writing visible indices into `out_visible`. Return the count of
/// visible spheres.
[[nodiscard]] std::size_t
cull_branchy(const SphereSoA&         spheres,
             const Frustum&           frustum,
             std::span<std::uint32_t> out_visible) noexcept
{
    const auto is_visibility_branch = [&spheres, &frustum](std::size_t i) {
        const auto sphere_radius = spheres.d_r[i];
        const auto sphere_x      = spheres.d_cx[i];
        const auto sphere_y      = spheres.d_cy[i];
        const auto sphere_z      = spheres.d_cz[i];
        for (std::size_t j = 0; j < frustum.d_planes.size(); ++j) {
            const auto& plane = frustum.d_planes[j];
            const float dist  = (plane.d_nx * sphere_x) +
                                (plane.d_ny * sphere_y) +
                                (plane.d_nz * sphere_z) + plane.d_d;
            if (dist < -sphere_radius) {
                return false;
            }
        }
        return true;
    };

    std::size_t idx = 0;
    for (std::uint32_t i = 0; i < spheres.d_cx.size(); ++i) {
        if (is_visibility_branch(i)) {
            out_visible[idx] = i;
            ++idx;
        }
    }
    return idx;
}

/// Branchless frustum culling delegated to `chiron::cull_spheres_branchless`.
[[nodiscard]] std::size_t
cull_branchless(const SphereSoA&         spheres,
                const Frustum&           frustum,
                std::span<std::uint32_t> out_visible) noexcept
{
    return chiron::cull_spheres_branchless(spheres, frustum, out_visible);
}

bool test_traced_example()
{
    const Frustum frustum = extract_frustum_planes(make_identity());
    SphereSoA     spheres;
    push_sphere(spheres, 0.0F, 0.0F, 0.0F, 0.5F);   // 0: inside
    push_sphere(spheres, 2.0F, 0.0F, 0.0F, 0.5F);   // 1: outside right
    push_sphere(spheres, 1.4F, 0.0F, 0.0F, 0.5F);   // 2: straddling right
    push_sphere(spheres, 0.0F, 0.0F, -1.5F, 0.5F);  // 3: tangent near
    push_sphere(spheres, 0.0F, -3.0F, 0.0F, 0.2F);  // 4: outside bottom

    std::vector<std::uint32_t> out_branchy(spheres.d_cx.size());
    std::vector<std::uint32_t> out_branchless(spheres.d_cx.size());

    const std::size_t nb = cull_branchy(spheres, frustum, out_branchy);
    const std::size_t nl = cull_branchless(spheres, frustum, out_branchless);

    if (!chiron::check(nb == 3 && nl == 3, "expected 3 visible spheres")) {
        return false;
    }
    const std::array<std::uint32_t, 3> expected = {0, 2, 3};
    for (std::size_t i = 0; i < expected.size(); ++i) {
        if (!chiron::check(out_branchy[i] == expected[i] &&
                               out_branchless[i] == expected[i],
                           "visible index mismatch")) {
            return false;
        }
    }
    return true;
}

bool test_zero_alloc_and_empty()
{
    const Frustum   frustum = extract_frustum_planes(make_identity());
    const SphereSoA empty;
    std::vector<std::uint32_t> out;

    const chiron::AllocScope scope;
    const std::size_t        nb = cull_branchy(empty, frustum, out);
    const std::size_t        nl = cull_branchless(empty, frustum, out);
    return chiron::check(nb == 0 && nl == 0, "empty scene returns 0") &&
           chiron::check(scope.allocations() == 0,
                         "culling must not allocate on the heap");
}

[[nodiscard]] SphereSoA
make_random_scene(std::size_t count, double visible_prob, std::uint32_t seed)
{
    SphereSoA spheres;
    spheres.d_cx.reserve(count);
    spheres.d_cy.reserve(count);
    spheres.d_cz.reserve(count);
    spheres.d_r.reserve(count);

    std::mt19937                rng(seed);
    std::bernoulli_distribution is_vis(visible_prob);
    for (std::size_t i = 0; i < count; ++i) {
        if (is_vis(rng)) {
            push_sphere(spheres, 0.0F, 0.0F, 0.0F, 0.1F);
        } else {
            push_sphere(spheres, 5.0F, 0.0F, 0.0F, 0.1F);
        }
    }
    return spheres;
}

[[nodiscard]] SphereSoA make_sorted_scene(std::size_t count)
{
    SphereSoA spheres;
    spheres.d_cx.reserve(count);
    spheres.d_cy.reserve(count);
    spheres.d_cz.reserve(count);
    spheres.d_r.reserve(count);

    const std::size_t half = count / 2;
    for (std::size_t i = 0; i < count; ++i) {
        if (i < half) {
            push_sphere(spheres, 0.0F, 0.0F, 0.0F, 0.1F);
        } else {
            push_sphere(spheres, 5.0F, 0.0F, 0.0F, 0.1F);
        }
    }
    return spheres;
}

[[nodiscard]] SphereSoA
make_uniform_scene(std::size_t count, float extent, std::uint32_t seed)
{
    SphereSoA spheres;
    spheres.d_cx.reserve(count);
    spheres.d_cy.reserve(count);
    spheres.d_cz.reserve(count);
    spheres.d_r.reserve(count);

    std::mt19937                          rng(seed);
    std::uniform_real_distribution<float> pos(-extent, extent);
    for (std::size_t i = 0; i < count; ++i) {
        push_sphere(spheres, pos(rng), pos(rng), pos(rng), 0.5F);
    }
    return spheres;
}

bool test_scaled_vp_parity()
{
    const Mat4 scaled_vp = {
        {
            0.1F,
            0.0F,
            0.0F,
            0.0F,
            0.0F,
            0.1F,
            0.0F,
            0.0F,
            0.0F,
            0.0F,
            0.1F,
            0.0F,
            0.0F,
            0.0F,
            0.0F,
            1.0F,
        },
    };
    const Frustum frustum = extract_frustum_planes(scaled_vp);

    constexpr std::size_t k_N     = 1000;
    const SphereSoA       spheres = make_uniform_scene(k_N, 15.0F, 42);

    std::vector<std::uint32_t> out_branchy(k_N);
    std::vector<std::uint32_t> out_branchless(k_N);
    const std::size_t nb = cull_branchy(spheres, frustum, out_branchy);
    const std::size_t nl = cull_branchless(spheres, frustum, out_branchless);

    if (!chiron::check(nb == nl && nb > 0 && nb < k_N,
                       "scaled VP parity count mismatch")) {
        return false;
    }
    for (std::size_t i = 0; i < nb; ++i) {
        if (!chiron::check(out_branchy[i] == out_branchless[i],
                           "scaled VP visible index mismatch")) {
            return false;
        }
    }
    return true;
}

bool test_zero_alloc_large()
{
    constexpr std::size_t k_N     = 100'000;
    const Frustum         frustum = extract_frustum_planes(make_identity());
    const SphereSoA       spheres = make_random_scene(k_N, 0.5, 1337);
    std::vector<std::uint32_t> out_branchy(k_N);
    std::vector<std::uint32_t> out_branchless(k_N);

    const chiron::AllocScope scope;
    const std::size_t        nb = cull_branchy(spheres, frustum, out_branchy);
    const std::size_t nl = cull_branchless(spheres, frustum, out_branchless);

    return chiron::check(nb == nl, "large scene parity mismatch") &&
           chiron::check(scope.allocations() == 0,
                         "hot path must not allocate on 100k spheres");
}

}  // close unnamed namespace

int main()
{
    const std::array<chiron::TestCase, 4> tests = {
        {
            {"traced_example", &test_traced_example},
            {"zero_alloc_and_empty", &test_zero_alloc_and_empty},
            {"scaled_vp_parity", &test_scaled_vp_parity},
            {"zero_alloc_large", &test_zero_alloc_large},
        },
    };
    const int rc = chiron::run_tests(tests);
    if (rc != 0) {
        return rc;
    }

    constexpr std::size_t k_N     = 100'000;
    constexpr std::size_t k_ITERS = 50;
    const Frustum         frustum = extract_frustum_planes(make_identity());
    std::vector<std::uint32_t> out(k_N);

    const SphereSoA scene_random = make_random_scene(k_N, 0.5, 42);
    const SphereSoA scene_sorted = make_sorted_scene(k_N);
    const SphereSoA scene_sparse = make_random_scene(k_N, 0.01, 99);

    std::size_t sink     = 0;
    const auto  run_pair = [&](const char*      name_branchy,
                               const char*      name_branchless,
                               const SphereSoA& scene) {
        (void)chiron::bench(name_branchy, k_ITERS, [&] {
            sink += cull_branchy(scene, frustum, out);
        });
        (void)chiron::bench(name_branchless, k_ITERS, [&] {
            sink += cull_branchless(scene, frustum, out);
        });
    };

    run_pair("50pct_random_branchy", "50pct_random_branchless", scene_random);
    run_pair("50pct_sorted_branchy", "50pct_sorted_branchless", scene_sorted);
    run_pair("1pct_visible_branchy", "1pct_visible_branchless", scene_sparse);

    std::cout << "sink=" << sink << "\n";
    return 0;
}
