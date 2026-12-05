// https://codeforces.com/problemset/problem/1515/C
#include <ios>
#include <iostream>
#include <queue>
#include <cstdint>
#include <functional>
#include <vector>

namespace {

void solve()
{
    std::uint32_t n, m, x;

    std::cin >> n >> m >> x;

    using Tower = std::pair<std::uint32_t, std::uint32_t>;
    std::priority_queue<Tower, std::vector<Tower>, std::greater<Tower>> tower;
    std::vector<std::uint32_t>                                          ids(n);


    for (std::uint32_t i = 0; i < m; ++i) {
        tower.push({0, i + 1});
    }

    for (std::uint32_t i = 0; i < n; ++i) {
        std::uint32_t h;
        std::cin >> h;

        auto [sum, id] = tower.top();
        tower.pop();
        tower.push({sum + h, id});
        ids[i] = id;
    }

    std::cout << "YES\n";
    for (std::uint32_t i = 0; i < n; ++i) {
        std::cout << ids[i] << ' ';
    }
    std::cout << '\n';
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
