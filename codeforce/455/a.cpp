// https://codeforces.com/problemset/problem/455/A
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
    std::vector<std::uint64_t> freq(100'000uz + 1);

    for (std::size_t i = 0; i < n; ++i) {
        std::uint32_t a;
        std::cin >> a;
        freq[a]++;
    }

    std::uint64_t prev2 = 0;
    std::uint64_t prev1 = 0;
    std::uint64_t curr  = 0;
    for (std::size_t i = 1; i < freq.size(); ++i) {
        curr  = std::max(prev1, prev2 + (freq[i] * i));
        prev2 = prev1;
        prev1 = curr;
    }

    std::cout << curr << '\n';
}

}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();

    return 0;
}
