// https://codeforces.com/problemset/problem/279/B
#include <ios>
#include <iostream>
#include <cstdint>
#include <vector>
#include <algorithm>

void solve()
{
    std::uint64_t n, t;
    std::cin >> n >> t;
    std::vector<std::uint16_t> a(n);

    std::size_t   left = 0;
    std::uint64_t sum  = 0;
    std::size_t   best = 0;
    for (std::size_t right = 0; right < n; ++right) {
        std::cin >> a[right];
        sum += a[right];

        while (sum > t) {
            sum -= a[left];
            ++left;
        }
        best = std::max(best, right + 1 - left);
    }

    std::cout << best << '\n';
}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();

    return 0;
}
