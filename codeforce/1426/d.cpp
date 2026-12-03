// https://codeforces.com/problemset/problem/1426/D
#include <ios>
#include <iostream>
#include <set>
#include <cstdint>

namespace {

void solve()
{
    std::uint32_t n;
    std::cin >> n;
    std::set<std::int64_t> seen = {0};
    std::int64_t           sum  = 0;

    std::uint32_t nb_inserted = 0;

    for (std::uint32_t i = 0; i < n; ++i) {
        std::int32_t a;
        std::cin >> a;
        sum += a;

        if (seen.contains(sum)) {
            nb_inserted++;
            seen = {0, a};
            sum  = a;
        } else {
            seen.emplace(sum);
        }
    }

    std::cout << nb_inserted << '\n';
}

}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();

    return 0;
}
