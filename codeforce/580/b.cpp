// https://codeforces.com/problemset/problem/580/B
#include <ios>
#include <iostream>
#include <cstdint>
#include <vector>
#include <algorithm>

namespace {

void solve()
{
    std::uint32_t n, d;
    std::cin >> n >> d;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> x(n);

    for (std::size_t i = 0; i < n; ++i) {
        std::uint32_t m, s;
        std::cin >> m >> s;
        x[i] = {m, s};
    }

    std::sort(x.begin(), x.end(), [](const auto& left, const auto& right) {
        return left.first < right.first;
    });

    std::uint32_t l           = 0;
    std::int64_t  current_sum = 0;
    std::int64_t  best        = 0;

    for (std::uint32_t r = 0; r < n; ++r) {
        current_sum += x[r].second;
        while (x[r].first - x[l].first >= d) {
            current_sum -= x[l].second;
            ++l;
        }
        best = std::max(best, current_sum);
    }

    std::cout << best << '\n';
}

}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();

    return 0;
}
