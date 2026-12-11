# 10 — Branchless Frustum Culling over SoA Spheres

## 1. Context & Where It Fits

You are building the **visibility culling** stage of a real-time 3D engine's
render thread (Unreal / Decima / Northlight style):

```text
Gameplay ECS (SoA Bounds)
   -> Double-Buffered Frame Snapshot
   -> [ HERE: Branchless Frustum Culling (SoA Spheres) ]
   -> Visible Index Stream -> Sort / Indirect Draw Submission
```

Every frame (8.3 ms budget at 120 FPS), the engine tests 100k+ bounding spheres
against the camera's 6 frustum planes and compacts the indices of visible
objects into a contiguous output buffer.

**Why the naive C++ implementation fails in production:**
- Storing `struct Entity { Mat4 transform; Mesh* mesh; Vec3 center; float r; }`
  in AoS wastes cache lines pulling cold transform/mesh data just to read 16
  bytes of bounding sphere.
- A branchy `if (visible) out.push_back(i);` with short-circuit `&&` suffers
  ~15-cycle branch misprediction penalties when visibility is unpredictable
  (~50% random), stalls out-of-order execution, and blocks SIMD
  auto-vectorization.
- Calling `std::vector::push_back` without pre-allocated storage risks heap
  allocations on the render hot path.

## 2. Input / Output Contract & Worked Example

### Public API

- **Types**:
  - `struct Mat4 { std::array<float, 16> d_m; };` *(row-major 4x4 view-projection matrix; element `(r, c)` is `d_m[r * 4 + c]`)*
  - `struct Plane { float d_nx; float d_ny; float d_nz; float d_d; };`
    - Normalized plane equation: `nx * x + ny * y + nz * z + d >= 0` is the
      **inside** half-space, with `sqrt(nx^2 + ny^2 + nz^2) == 1`.
    - A sphere `(cx, cy, cz, r)` is visible against a plane iff
      `nx * cx + ny * cy + nz * cz + d >= -r`.
  - `struct Frustum { std::array<Plane, 6> d_planes; };` *(Left, Right, Bottom, Top, Near, Far)*
  - `struct SphereSoA`:
    - `std::vector<float> d_cx, d_cy, d_cz, d_r;` *(all of equal length `N`)*
- **Operations**:
  - `Frustum extract_frustum_planes(const Mat4& vp) noexcept`
    - Extracts the 6 frustum planes from a row-major clip-space View-Projection
      matrix (`x, y, z in [-w, +w]` OpenGL NDC convention, Gribb-Hartmann
      method) and normalizes each plane so `|(nx, ny, nz)| == 1`.
  - `std::size_t cull_branchy(const SphereSoA& spheres, const Frustum& frustum, std::span<std::uint32_t> out_visible) noexcept`
    - Baseline implementation: short-circuit `&&` plane checks + conditional
      write `if (visible) { out_visible[count++] = i; }`.
    - Returns the number of visible sphere indices written to `out_visible`.
  - `std::size_t cull_branchless(const SphereSoA& spheres, const Frustum& frustum, std::span<std::uint32_t> out_visible) noexcept`
    - Branchless plane test (bitwise `&` across all 6 planes) + **store-always
      compaction** (`out_visible[write_idx] = i; write_idx += visible;`).
    - Returns the number of visible sphere indices written to `out_visible`.

### Traced Example (Identity VP -> NDC Cube `[-1, +1]^3`)

With `vp = Identity`, the 6 normalized planes are `x + 1 >= 0`, `-x + 1 >= 0`,
`y + 1 >= 0`, `-y + 1 >= 0`, `z + 1 >= 0`, `-z + 1 >= 0`.

| Index | Sphere `(cx, cy, cz, r)` | Min Plane Distance vs `-r` | Visible? | `out_visible` After Step |
|---|---|---|---|---|
| `0` | `(0.0, 0.0, 0.0, 0.5)` | `min = +1.0 >= -0.5` | Yes (`1`) | `[0]` (`write_idx = 1`) |
| `1` | `(2.0, 0.0, 0.0, 0.5)` | Right plane: `-2 + 1 = -1.0 < -0.5` | No (`0`) | `[0]` (`write_idx = 1`) |
| `2` | `(1.4, 0.0, 0.0, 0.5)` | Right plane: `-1.4 + 1 = -0.4 >= -0.5` *(straddles)* | Yes (`1`) | `[0, 2]` (`write_idx = 2`) |
| `3` | `(0.0, 0.0, -1.5, 0.5)` | Near plane: `-1.5 + 1 = -0.5 >= -0.5` *(tangent)* | Yes (`1`) | `[0, 2, 3]` (`write_idx = 3`) |
| `4` | `(0.0, -3.0, 0.0, 0.2)` | Bottom plane: `-3 + 1 = -2.0 < -0.2` | No (`0`) | `[0, 2, 3]` (`write_idx = 3`) |

### Key Edge Cases to Handle

- `N == 0` (empty `SphereSoA`): returns `0` without out-of-bounds writes.
- **Store-always overrun safety**: when `i == N - 1` and sphere `N - 1` is
  visible, `out_visible[write_idx]` writes at `N - 1`; if `out_visible.size()
  == N` and all previous spheres were visible (`write_idx == N`), writing at
  `out_visible[write_idx]` when the last sphere is NOT visible would be fine
  only because `write_idx <= i < N`! Verify this invariant (`write_idx <= i`
  always holds before incrementing) under **ASAN/UBSAN**.
- **Non-unit plane normals** from perspective/scaled VP matrices: skipping
  normalization breaks the `dist >= -r` radius comparison.
- **Exact parity**: `cull_branchy` and `cull_branchless` must produce the exact
  same count and index sequence on all scenes.

## 3. Engineering Constraints

- **Complexity**: `O(N)` single linear pass over contiguous SoA arrays, `O(1)`
  auxiliary space (caller supplies `out_visible` of size `>= N`).
- **Prove zero heap allocation**: wrap both `cull_branchy` and `cull_branchless`
  in `chiron::AllocScope` (`#include <chiron/no_alloc_guard.hpp>`) and check
  `scope.allocations() == 0`.
- **Standards**: C++23, `-Werror -fno-exceptions`, BDE style.

## 4. Validation & Benchmark

Run the full verification pipeline (`check-format`, `release`, `asan+ubsan`,
`tsan`, `clang-tidy`):

```bash
xmake verify graphic 10
```

Benchmark `cull_branchy` vs `cull_branchless` on `N = 100'000` spheres using
`chiron::bench` across **3 scenes** and compare `p50_ns` / `p99_ns` /
`p999_ns`:
1. **50% random visibility** (worst case for branch predictor — branchless
   should win clearly).
2. **50% sorted visibility** (first half visible, second half culled — branch
   predictor adapts).
3. **1% visible** (mostly culled — early-out `&&` vs full 6-plane branchless).
