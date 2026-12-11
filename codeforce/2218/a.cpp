// https://codeforces.com/contest/2218/problem/A
#include <ios>
#include <iostream>
#include <cstdint>

namespace {

void solve()
{
    std::int16_t x;
    std::cin >> x;
    std::cout << x << '\n';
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
