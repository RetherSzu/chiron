// https://codeforces.com/problemset/problem/1365/C
#include <ios>
#include <iostream>
#include <cstdint>
#include <vector>
#include <algorithm>

namespace {

void solve()
{
    std::uint32_t n;
    std::cin >> n;
    std::vector<std::size_t>   pos_a(n + 1);
    std::vector<std::uint32_t> freq(n);

    for (std::size_t i = 0; i < n; ++i) {
        std::uint32_t a;
        std::cin >> a;
        pos_a[a] = i;
    }

    for (std::size_t i = 0; i < n; ++i) {
        std::uint32_t b;
        std::cin >> b;
        std::uint32_t k = (i + n - pos_a[b]) % n;
        freq[k]++;
    }

    std::uint32_t max_freq = 0;
    for (std::size_t i = 0; i < n; ++i) {
        max_freq = std::max(max_freq, freq[i]);
    }

    std::cout << max_freq << '\n';
}

}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();

    return 0;
}
