// 問題: https://atcoder.jp/contests/abc412/tasks/abc412_d
#include <algorithm>
#include <iostream>
#include <vector>

#include "../utility/TernaryMask.hpp"

int main() {
    int n, m;
    std::cin >> n >> m;
    std::vector graph(n, std::vector<int>(n));
    for (int e = 0; e < m; ++e) {
        int a, b;
        std::cin >> a >> b;
        graph[a - 1][b - 1] = graph[b - 1][a - 1] = 1;
    }

    const sora::TernaryMask degrees(n);
    constexpr int inf = 1'000'000'000;
    std::vector<int> dp(degrees.size(), inf);
    dp[0] = m;  // 最初に既存の辺をすべて削除したと考える。
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            const auto mask = (1u << i) | (1u << j);
            const int cost = graph[i][j] ? -1 : 1;
            // 遷移先は必ず大きいので、降順なら同じ辺を再び使わない。
            for (int s = degrees.full(); s >= 0; --s) {
                if (dp[s] == inf || (degrees.two(s) & mask)) continue;
                const int t = degrees.increment(s, mask);
                dp[t] = std::min(dp[t], dp[s] + cost);
            }
        }
    }
    std::cout << dp[degrees.full()] << '\n';
}
