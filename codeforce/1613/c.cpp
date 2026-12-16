// https://codeforces.com/problemset/problem/1613/C
#include <ios>
#include <iostream>
#include <cstdint>
#include <vector>
#include <algorithm>

void solve()
{
    std::uint16_t n;
    std::int64_t  h;
    std::cin >> n >> h;
    std::vector<std::uint32_t> a(n);

    for (std::size_t i = 0; i < n; ++i) {
        std::cin >> a[i];
    }

    const auto S = [&a, n, h](std::int64_t k) {
        std::int64_t sum = k;
        for (std::size_t i = 0; i + 1 < n; ++i) {
            if (sum >= h) {
                break;
            }
            sum += std::min(k, static_cast<std::int64_t>(a[i + 1] - a[i]));
        }
        return sum;
    };

    std::int64_t lo  = 1;
    std::int64_t hi  = h;
    std::int64_t mid = 0;
    while (lo < hi) {
        mid = lo + ((hi - lo) / 2);
        if (S(mid) >= h) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    std::cout << lo << '\n';
}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::uint32_t t;
    std::cin >> t;

    while (t > 0) {
        solve();
        t--;
    }

    return 0;
}
