// https://codeforces.com/contest/2294/problem/B
#include <ios>
#include <iostream>
#include <cstdint>

namespace {

void solve()
{
    std::uint64_t x, k;

    std::cin >> x;
    std::cin >> k;

    std::uint64_t min = ((k / 2) * 3) + (k % 2);
    std::uint64_t max = ((k / 2) * 5) + ((k % 2) * 3);

    if (min <= x && x <= max) {
        std::cout << "YES\n";
    } else {
        std::cout << "NO\n";
    }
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
