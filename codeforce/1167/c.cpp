// https://codeforces.com/problemset/problem/1167/C
#include <ios>
#include <iostream>
#include <cstdint>
#include <vector>
#include <cstddef>

namespace {

void solve()
{
    std::uint32_t n, m;
    std::cin >> n >> m;

    std::vector<std::vector<std::uint32_t>> adj(n + 1);

    for (std::uint32_t s = 0; s < m; ++s) {
        std::uint32_t k;
        std::cin >> k;
        if (k == 0)
            continue;

        std::uint32_t prev;
        std::cin >> prev;

        for (std::uint32_t j = 1; j < k; ++j) {
            std::uint32_t curr;
            std::cin >> curr;
            adj[prev].push_back(curr);
            adj[curr].push_back(prev);
            prev = curr;
        }
    }

    std::vector<std::uint8_t>  visited(n + 1, 0);
    std::vector<std::uint32_t> ans(n + 1, 0);
    std::vector<std::uint32_t> comp;
    comp.reserve(n);

    for (std::uint32_t x = 1; x <= n; ++x) {
        if (visited[x]) {
            continue;
        }

        comp.clear();
        visited[x] = 1;
        comp.push_back(x);

        for (std::size_t head = 0; head < comp.size(); ++head) {
            const std::uint32_t u = comp[head];
            for (const std::uint32_t v : adj[u]) {
                if (!visited[v]) {
                    visited[v] = 1;
                    comp.push_back(v);
                }
            }
        }

        const auto size = static_cast<std::uint32_t>(comp.size());
        for (const std::uint32_t u : comp) {
            ans[u] = size;
        }
    }

    for (std::uint32_t u = 1; u <= n; ++u) {
        std::cout << ans[u] << (u == n ? '\n' : ' ');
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
