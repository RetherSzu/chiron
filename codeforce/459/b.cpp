// https://codeforces.com/problemset/problem/459/B
#include <ios>
#include <iostream>
#include <cstdint>

namespace {

void solve()
{
    std::uint32_t n;
    std::cin >> n;

    std::uint32_t bmin;
    std::cin >> bmin;
    std::uint32_t bmax      = bmin;
    std::uint64_t max_count = 1;
    std::uint64_t min_count = 1;
    for (std::uint32_t i = 1; i < n; ++i) {
        std::uint32_t b;
        std::cin >> b;

        if (b > bmax) {
            bmax      = b;
            max_count = 1;
        } else if (b == bmax) {
            ++max_count;
        }

        if (b < bmin) {
            bmin      = b;
            min_count = 1;
        } else if (b == bmin) {
            ++min_count;
        }
    }

    std::cout << bmax - bmin << ' ';

    if (bmax != bmin) {
        std::cout << max_count * min_count;
    } else {
        std::cout << (max_count * (max_count - 1)) / 2;
    }

    std::cout << '\n';
}

}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();

    return 0;
}
