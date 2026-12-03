// https://codeforces.com/problemset/problem/550/C
#include <ios>
#include <iostream>
#include <string>
#include <cstdint>
#include <cstddef>

namespace {

void solve()
{
    std::string n;
    std::cin >> n;

    for (std::uint16_t x = 0; x < 1000; x += 8) {
        std::string m = std::to_string(x);

        std::size_t pos = 0;
        for (std::size_t i = 0; i < n.size(); ++i) {
            if (n[i] == m[pos]) {
                pos++;

                if (pos >= m.size()) {
                    std::cout << "YES\n";
                    std::cout << m << '\n';
                    return;
                }
            }
        }
    }
    std::cout << "NO\n";
}

}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();

    return 0;
}
