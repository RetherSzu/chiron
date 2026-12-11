// https://codeforces.com/problemset/problem/2284/A
#include <ios>
#include <iostream>
#include <cstdint>

namespace {

void solve()
{
    std::uint16_t n;
    std::cin >> n;
    std::cout << (n / 2) * ((n + 1) / 2) << '\n';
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
