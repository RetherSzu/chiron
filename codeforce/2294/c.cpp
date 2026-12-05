// https://codeforces.com/contest/2294/problem/C
#include <ios>
#include <iostream>
#include <cstdint>
#include <vector>
#include <map>

namespace {

void solve()
{
    std::size_t n;
    std::cin >> n;

    std::vector<std::int64_t> pref(n);
    std::int32_t              a;
    std::cin >> a;
    pref[0] = a;

    for (std::size_t i = 1; i < n; ++i) {
        std::cin >> a;
        pref[i] = pref[i - 1] + a;

        const std::int64_t                   total = pref.back();
        std::map<std::int64_t, std::int64_t> cnt;
        std::int64_t                         ans = 0;

        for (std::size_t i = n - 2; i-- > 0;) {
            cnt[pref[i + 1]]++;

            const std::int64_t x = pref[i];
            if (x == -1) {
                if (total == -1) {
                    ans += static_cast<std::int64_t>((n - 2) - i);
                }
                continue;
            }

            const std::int64_t num   = x * (total + 1);
            const std::int64_t denom = x + 1;
            if (num % denom != 0) {
                continue;
            }

            if (auto it = cnt.find(num / denom); it != cnt.end()) {
                ans += it->second;
            }
        }

        std::cout << ans << '\n';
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
