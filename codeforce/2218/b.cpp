// https://codeforces.com/contest/2218/problem/B
#include <ios>
#include <iostream>
#include <cstdint>
#include <algorithm>
#include <cstddef>

namespace {

void solve()
{
    std::int16_t sum = 0;
    std::int16_t max = -67;
    for (std::size_t i = 0; i < 7; ++i) {
        std::int16_t a;
        std::cin >> a;
        sum -= a;
        max = std::max(max, a);
    }

    std::cout << sum + 2 * max << '\n';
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
