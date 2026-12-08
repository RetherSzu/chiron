// https://codeforces.com/problemset/problem/1701/C
#include <ios>
#include <iostream>
#include <cstdint>
#include <vector>

namespace {

void solve()
{
    std::uint32_t n, m;
    std::cin >> n;
    std::cin >> m;
    std::vector<std::int64_t> cnt(n + 1);

    for (std::size_t i = 0; i < m; ++i) {
        std::uint32_t a;
        std::cin >> a;
        ++cnt[a];
    }

    auto can_finish = [n, m, cnt](std::int64_t T) {
        int64_t total_jobs = 0;
        for (std::size_t i = 1; i <= n; ++i) {
            if (cnt[i] >= T) {
                total_jobs += T;
            } else {
                total_jobs += cnt[i] + ((T - cnt[i]) / 2);
            }
        }
        return total_jobs >= m;
    };

    std::int64_t lo  = 1;
    std::int64_t hi  = 2LL * m;
    std::int64_t mid = 0;
    while (lo < hi) {
        mid = lo + ((hi - lo) / 2);
        if (can_finish(mid)) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    std::cout << lo << '\n';
}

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
