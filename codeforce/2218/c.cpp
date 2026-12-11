// https://codeforces.com/contest/2218/problem/C
#include <ios>
#include <iostream>
#include <cstdint>
#include <cstddef>

void solve()
{
    std::uint32_t n;
    std::cin >> n;

    for (std::size_t i = 1; i <= n; ++i) {
        std::cout << i << ' ';
        std::cout << (3 * n - 2 * i + 1) << ' ';
        std::cout << (3 * n - 2 * i + 2) << ' ';
    }

    std::cout << '\n';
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
