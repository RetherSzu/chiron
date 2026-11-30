// https://codeforces.com/problemset/problem/478/b
#include <ios>
#include <iostream>
#include <cstdint>

namespace {

void solve()
{
    std::int64_t n;
    std::int64_t m;
    std::cin >> n >> m;

    auto pairs = [](std::int64_t x) { return x * (x - 1) / 2; };

    std::int64_t base  = n / m;
    std::int64_t rem   = n % m;
    std::int64_t k_min = (rem * pairs(base + 1)) + ((m - rem) * pairs(base));
    std::int64_t k_max = pairs(n - m + 1);

    std::cout << k_min << ' ' << k_max << '\n';
}

}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();
    return 0;
}
