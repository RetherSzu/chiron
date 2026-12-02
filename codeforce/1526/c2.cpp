// https://codeforces.com/problemset/problem/1526/C2
#include <ios>
#include <iostream>
#include <queue>
#include <cstdint>
#include <functional>
#include <vector>

namespace {

void solve()
{
    std::uint32_t n;
    std::cin >> n;

    std::int64_t                                                  sum = 0;
    std::priority_queue<int, std::vector<int>, std::greater<int>> p;

    for (std::uint32_t i = 0; i < n; ++i) {
        int a;
        std::cin >> a;

        sum += a;
        p.push(a);
        if (sum < 0) {
            sum -= p.top();
            p.pop();
        }
    }

    std::cout << p.size() << '\n';
}

}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();

    return 0;
}
