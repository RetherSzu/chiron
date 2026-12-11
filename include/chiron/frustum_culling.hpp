// frustum_culling.hpp                                                -*-C++-*-
#ifndef INCLUDED_CHIRON_FRUSTUM_CULLING
#define INCLUDED_CHIRON_FRUSTUM_CULLING

//@PURPOSE: Provide Gribb-Hartmann frustum extraction and branchless SoA
// sphere culling.
//
//@CLASSES:
//  chiron::Mat4: row-major 4x4 floating-point matrix
//  chiron::Plane: normalized 3D plane (`nx*x + ny*y + nz*z + d >= 0` inside)
//  chiron::Frustum: 6 frustum planes (Left, Right, Bottom, Top, Near, Far)
//  chiron::SphereSoA: contiguous Structure-of-Arrays bounding spheres
//
//@DESCRIPTION: This component provides zero-allocation, branchless frustum
// culling over SoA bounding spheres using Gribb-Hartmann plane extraction
// (OpenGL NDC `[-w, +w]`), bitwise plane combination, and store-always stream
// compaction into a caller-supplied index span.

// std
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace chiron {

                         // ===========
                         // struct Mat4
                         // ===========

/// This simple `struct` holds a row-major 4x4 matrix where element `(r, c)` is
/// stored at `d_m[r * 4 + c]`.
struct Mat4 {
    // DATA

    std::array<float, 16> d_m;
};

                         // ============
                         // struct Plane
                         // ============

/// This simple `struct` represents a plane `d_nx*x + d_ny*y + d_nz*z + d_d =
/// 0` whose inward-pointing normal `(d_nx, d_ny, d_nz)` has unit length.
struct Plane {
    // DATA

    float d_nx;
    float d_ny;
    float d_nz;
    float d_d;
};

                         // ==============
                         // struct Frustum
                         // ==============

/// This simple `struct` holds the 6 clip planes of a view frustum in order:
/// Left, Right, Bottom, Top, Near, Far.
struct Frustum {
    // DATA

    std::array<Plane, 6> d_planes;
};

                         // ================
                         // struct SphereSoA
                         // ================

/// This simple `struct` stores bounding spheres in Structure-of-Arrays layout
/// for cache-friendly linear scanning.
struct SphereSoA {
    // DATA

    std::vector<float> d_cx;
    std::vector<float> d_cy;
    std::vector<float> d_cz;
    std::vector<float> d_r;
};

// FREE FUNCTIONS

/// Append a sphere centered at `(cx, cy, cz)` with radius `r` to `spheres`.
inline void
push_sphere(SphereSoA& spheres, float cx, float cy, float cz, float r)
{
    spheres.d_cx.push_back(cx);
    spheres.d_cy.push_back(cy);
    spheres.d_cz.push_back(cz);
    spheres.d_r.push_back(r);
}

/// Normalize the specified `plane` so its normal `(d_nx, d_ny, d_nz)` has unit
/// length. A degenerate zero-length normal is left unchanged.
inline void normalize_plane(Plane& plane) noexcept
{
    const float mag = std::sqrt((plane.d_nx * plane.d_nx) +
                                (plane.d_ny * plane.d_ny) +
                                (plane.d_nz * plane.d_nz));
    if (mag > 0.0F) {
        const float inv_mag = 1.0F / mag;
        plane.d_nx *= inv_mag;
        plane.d_ny *= inv_mag;
        plane.d_nz *= inv_mag;
        plane.d_d *= inv_mag;
    }
}

/// Extract and normalize the 6 frustum planes from the specified row-major
/// view-projection matrix `vp` using the Gribb-Hartmann method (OpenGL NDC:
/// `x, y, z in [-w, +w]`).
[[nodiscard]] inline Frustum extract_frustum_planes(const Mat4& vp) noexcept
{
    Plane left = {
        vp.d_m[12] + vp.d_m[0],
        vp.d_m[13] + vp.d_m[1],
        vp.d_m[14] + vp.d_m[2],
        vp.d_m[15] + vp.d_m[3],
    };
    Plane right = {
        vp.d_m[12] - vp.d_m[0],
        vp.d_m[13] - vp.d_m[1],
        vp.d_m[14] - vp.d_m[2],
        vp.d_m[15] - vp.d_m[3],
    };
    Plane bottom = {
        vp.d_m[12] + vp.d_m[4],
        vp.d_m[13] + vp.d_m[5],
        vp.d_m[14] + vp.d_m[6],
        vp.d_m[15] + vp.d_m[7],
    };
    Plane top = {
        vp.d_m[12] - vp.d_m[4],
        vp.d_m[13] - vp.d_m[5],
        vp.d_m[14] - vp.d_m[6],
        vp.d_m[15] - vp.d_m[7],
    };
    Plane near = {
        vp.d_m[12] + vp.d_m[8],
        vp.d_m[13] + vp.d_m[9],
        vp.d_m[14] + vp.d_m[10],
        vp.d_m[15] + vp.d_m[11],
    };
    Plane far = {
        vp.d_m[12] - vp.d_m[8],
        vp.d_m[13] - vp.d_m[9],
        vp.d_m[14] - vp.d_m[10],
        vp.d_m[15] - vp.d_m[11],
    };

    normalize_plane(left);
    normalize_plane(right);
    normalize_plane(bottom);
    normalize_plane(top);
    normalize_plane(near);
    normalize_plane(far);

    return Frustum{{left, right, bottom, top, near, far}};
}

/// Cull `spheres` against `frustum` without data-dependent branches, using
/// bitwise plane combination and store-always compaction into `out_visible`.
/// Return the number of visible sphere indices written to `out_visible`.
[[nodiscard]] inline std::size_t
cull_spheres_branchless(const SphereSoA&         spheres,
                        const Frustum&           frustum,
                        std::span<std::uint32_t> out_visible) noexcept
{
    const std::size_t count = std::min(spheres.d_cx.size(),
                                       out_visible.size());
    std::size_t       idx   = 0;

    for (std::size_t i = 0; i < count; ++i) {
        const float neg_radius = -spheres.d_r[i];
        const float sphere_x   = spheres.d_cx[i];
        const float sphere_y   = spheres.d_cy[i];
        const float sphere_z   = spheres.d_cz[i];

        const auto inside0 = static_cast<std::uint32_t>(
            ((frustum.d_planes[0].d_nx * sphere_x) +
             (frustum.d_planes[0].d_ny * sphere_y) +
             (frustum.d_planes[0].d_nz * sphere_z) +
             frustum.d_planes[0].d_d) >= neg_radius);
        const auto inside1 = static_cast<std::uint32_t>(
            ((frustum.d_planes[1].d_nx * sphere_x) +
             (frustum.d_planes[1].d_ny * sphere_y) +
             (frustum.d_planes[1].d_nz * sphere_z) +
             frustum.d_planes[1].d_d) >= neg_radius);
        const auto inside2 = static_cast<std::uint32_t>(
            ((frustum.d_planes[2].d_nx * sphere_x) +
             (frustum.d_planes[2].d_ny * sphere_y) +
             (frustum.d_planes[2].d_nz * sphere_z) +
             frustum.d_planes[2].d_d) >= neg_radius);
        const auto inside3 = static_cast<std::uint32_t>(
            ((frustum.d_planes[3].d_nx * sphere_x) +
             (frustum.d_planes[3].d_ny * sphere_y) +
             (frustum.d_planes[3].d_nz * sphere_z) +
             frustum.d_planes[3].d_d) >= neg_radius);
        const auto inside4 = static_cast<std::uint32_t>(
            ((frustum.d_planes[4].d_nx * sphere_x) +
             (frustum.d_planes[4].d_ny * sphere_y) +
             (frustum.d_planes[4].d_nz * sphere_z) +
             frustum.d_planes[4].d_d) >= neg_radius);
        const auto inside5 = static_cast<std::uint32_t>(
            ((frustum.d_planes[5].d_nx * sphere_x) +
             (frustum.d_planes[5].d_ny * sphere_y) +
             (frustum.d_planes[5].d_nz * sphere_z) +
             frustum.d_planes[5].d_d) >= neg_radius);

        const std::uint32_t is_visible = inside0 & inside1 & inside2 &
                                         inside3 & inside4 & inside5;
        out_visible[idx]               = static_cast<std::uint32_t>(i);
        idx += is_visible;
    }
    return idx;
}

}  // close package namespace

#endif
