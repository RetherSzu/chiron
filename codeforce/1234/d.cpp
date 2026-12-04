// https://codeforces.com/problemset/problem/1234/D
#include <ios>
#include <iostream>
#include <string>
#include <set>
#include <cstdint>
#include <array>

namespace {

void solve()
{
    std::string s;
    std::cin >> s;

    std::array<std::set<std::uint32_t>, 26> sets;
    for (std::uint32_t i = 0; i < s.size(); ++i) {
        sets[static_cast<std::uint32_t>(s[i] - 'a')].insert(i);
    }

    std::uint32_t q;
    std::cin >> q;

    for (std::uint32_t i = 0; i < q; ++i) {
        std::uint16_t t;
        std::cin >> t;

        if (t == 1) {
            std::uint32_t pos;
            std::cin >> pos;
            --pos;

            char c;
            std::cin >> c;

            sets[static_cast<std::uint32_t>(s[pos] - 'a')].erase(pos);
            s[pos] = c;
            sets[static_cast<std::uint32_t>(c - 'a')].insert(pos);
        } else {
            std::uint32_t l;
            std::uint32_t r;

            std::cin >> l;
            std::cin >> r;
            --l;
            --r;

            std::uint32_t count = 0;
            for (std::size_t ch = 0; ch < 26; ++ch) {
                auto it = sets[ch].lower_bound(l);
                if (it != sets[ch].end() && *it <= r) {
                    ++count;
                }
            }
            std::cout << count << '\n';
        }
    }
}

}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();


    return 0;
}
