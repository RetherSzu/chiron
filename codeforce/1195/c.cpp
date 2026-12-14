// https://codeforces.com/problemset/problem/1195/C
#include <ios>
#include <iostream>
#include <cstdint>
#include <vector>
#include <algorithm>

void solve()
{
    std::uint32_t n;
    std::cin >> n;

    std::vector<std::uint32_t> a(n);

    for (std::size_t i = 0; i < n; ++i) {
        std::cin >> a[i];
    }

    std::uint64_t best_a = 0;
    std::uint64_t best_b = 0;

    for (std::size_t i = 0; i < n; ++i) {
        std::uint32_t b;
        std::cin >> b;
        std::uint64_t next_a = std::max(best_a, best_b + a[i]);
        std::uint64_t next_b = std::max(best_b, best_a + b);

        best_a = next_a;
        best_b = next_b;
    }

    std::cout << std::max(best_a, best_b) << '\n';
}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();

    return 0;
}
