// https://codeforces.com/contest/2294/problem/A
#include <ios>
#include <iostream>
#include <string>
#include <cstdint>

namespace {

void solve()
{
    std::uint16_t n;
    std::cin >> n;

    std::string s;
    std::cin >> s;

    std::uint16_t c = 1;

    for (std::uint16_t i = 1; i < n; ++i) {
        if (s[i] != s[i - 1]) {
            break;
        }
        c++;
    }
    std::cout << c << '\n';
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
