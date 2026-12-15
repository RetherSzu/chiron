// https://codeforces.com/problemset/problem/797/C
#include <ios>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

void solve()
{
    std::string s, t, u;
    std::cin >> s;
    std::size_t       n = s.length();
    std::vector<char> suf_min(n + 1, static_cast<char>('z' + 1));

    for (std::size_t i = n; i-- > 0;) {
        suf_min[i] = std::min(s[i], suf_min[i + 1]);
    }

    for (std::size_t i = 0; i < n; ++i) {
        t.push_back(s[i]);
        while (!t.empty() && t.back() <= suf_min[i + 1]) {
            u += t.back();
            t.pop_back();
        }
    }

    std::cout << u << '\n';
}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();

    return 0;
}
