// https://codeforces.com/problemset/problem/1420/B
#include <ios>
#include <iostream>
#include <cstdint>
#include <vector>
#include <bit>

namespace {

void solve()
{
    std::uint32_t n;
    std::cin >> n;
    std::vector<std::uint64_t> c(32);

    for (std::size_t i = 0; i < n; ++i) {
        std::uint32_t a;
        std::cin >> a;
        std::size_t index = static_cast<std::size_t>(std::bit_width(a) - 1);
        c[index] += 1;
    }

    std::uint64_t ans = 0;
    for (std::size_t i = 0; i < c.size(); ++i) {
        if (c[i] >= 2) {
            ans += (c[i] * (c[i] - 1)) / 2;
        }
    }

    std::cout << ans << '\n';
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
