// https://codeforces.com/problemset/problem/580/C
#include <ios>
#include <iostream>
#include <cstdint>
#include <vector>
#include <queue>

struct Node {
    std::uint32_t index;
    std::uint32_t parent_idx;
    std::uint32_t consec;
};

void solve()
{
    std::uint32_t n, m;
    std::cin >> n >> m;

    std::vector<std::uint8_t>               a(n + 1);
    std::vector<std::vector<std::uint32_t>> adj(n + 1);
    std::queue<Node>                        q;
    std::uint32_t                           ans = 0;


    for (std::uint32_t i = 1; i <= n; ++i) {
        std::uint32_t v;
        std::cin >> v;
        a[i] = static_cast<std::uint8_t>(v);
    }

    for (std::uint32_t i = 0; i < n - 1; ++i) {
        std::uint32_t x, y;
        std::cin >> x >> y;

        adj[x].push_back(y);
        adj[y].push_back(x);
    }

    q.push({1, 0, a[1]});

    while (!q.empty()) {
        const Node node = q.front();
        q.pop();

        if (node.index != 1 && adj[node.index].size() == 1) {
            ++ans;
        } else {
            for (std::uint32_t next : adj[node.index]) {
                if (next == node.parent_idx) {
                    continue;
                }

                std::uint32_t next_consec = (a[next] == 1) ? node.consec + 1
                                                           : 0;
                if (next_consec <= m) {
                    q.push({next, node.index, next_consec});
                }
            }
        }
    }

    std::cout << ans << '\n';
}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();

    return 0;
}
