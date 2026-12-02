// https://codeforces.com/problemset/problem/1468/C
#include <ios>
#include <iostream>
#include <vector>
#include <queue>
#include <cstdint>

namespace {

struct Customer {
    std::uint32_t id;
    std::uint32_t money;

    constexpr bool operator<(Customer const& other) const noexcept
    {
        if (money == other.money) {
            return id > other.id;
        }
        return money < other.money;
    }
};

void solve()
{
    std::uint32_t q;
    std::cin >> q;

    std::vector<bool>             monocarp(q);
    std::priority_queue<Customer> polycarp;

    std::uint32_t next_monocarp  = 0;
    std::uint32_t customer_count = 0;
    for (std::uint32_t i = 0; i < q; ++i) {
        std::uint32_t t;
        std::cin >> t;

        if (t == 1) {
            std::uint32_t m;
            std::cin >> m;

            polycarp.push({customer_count, m});
            ++customer_count;
        } else if (t == 2) {
            while (monocarp[next_monocarp]) {
                ++next_monocarp;
            }

            monocarp[next_monocarp] = true;
            next_monocarp += 1;
            std::cout << next_monocarp << ' ';
        } else {
            while (monocarp[polycarp.top().id]) {
                polycarp.pop();
            }

            Customer c = polycarp.top();
            polycarp.pop();

            monocarp[c.id] = true;
            std::cout << c.id + 1 << ' ';
        }
    }

    std::cout << '\n';
}

}

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    solve();

    return 0;
}
