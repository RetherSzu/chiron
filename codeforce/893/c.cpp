// https://codeforces.com/problemset/problem/893/c
#include <ios>
#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>

namespace {

void solve()
{
    std::size_t n;
    std::size_t m;

    std::cin >> n >> m;
    std::vector<std::size_t>              c(n + 1);
    std::vector<std::vector<std::size_t>> link(n + 1);


    for (std::size_t i = 1; i <= n; ++i) {
        std::cin >> c[i];
    }

    for (std::size_t i = 0; i < m; ++i) {
        std::uint32_t x;
        std::uint32_t y;
        std::cin >> x >> y;
        link[x].push_back(y);
        link[y].push_back(x);
    }

    std::queue<std::size_t>    queue;
    std::vector<std::uint32_t> visited(n + 1);
    std::vector<std::size_t>   ans;

    for (std::size_t i = 1; i <= n; ++i) {
        if (visited[i] == 1) {
            continue;
        }

        queue.push(i);
        std::size_t minGold = INT_MAX;
        while (!queue.empty()) {
            std::size_t node = queue.front();
            queue.pop();
            if (visited[node] == 1) {
                continue;
            }
            minGold       = std::min(c[node], minGold);
            visited[node] = 1;
            for (const std::size_t next : link[node]) {
                if (visited[next] == 0) {
                    queue.push(next);
                }
            }
        }
        ans.push_back(minGold);
    }

    std::size_t sum = 0;
    for (std::size_t i = 0; i < ans.size(); ++i) {
        sum += ans[i];
    }
    std::cout << sum << '\n';
}

}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();

    return 0;
}
