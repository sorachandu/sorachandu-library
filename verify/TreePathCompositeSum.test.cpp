#define PROBLEM "https://judge.yosupo.jp/problem/tree_path_composite_sum"

#include "../graph/RerootingDP.hpp"
#include <iostream>
#include <utility>
#include <vector>

struct Vertex { long long sum, count; };
struct Contribution { long long sum, count; };

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    constexpr long long mod = 998244353;
    int n;
    std::cin >> n;
    std::vector<long long> a(n), b(n - 1), c(n - 1);
    for (auto& x : a) std::cin >> x;
    std::vector<std::vector<std::pair<int, int>>> g(n);
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        std::cin >> u >> v >> b[i] >> c[i];
        g[u].emplace_back(v, i);
        g[v].emplace_back(u, ~i);
    }
    auto op = [](Contribution x, Contribution y) {
        return Contribution{(x.sum + y.sum) % mod, x.count + y.count};
    };
    auto put_edge = [&](Vertex x, int id) {
        int i = id < 0 ? ~id : id;
        return Contribution{(b[i] * x.sum + c[i] * x.count) % mod, x.count};
    };
    auto put_vertex = [&](Contribution x, int v) {
        return Vertex{(x.sum + a[v]) % mod, x.count + 1};
    };
    const auto dp = sora::rerootingdp<Vertex, Contribution>(op, {}, put_edge, put_vertex, g);
    for (int v = 0; v < n; ++v) std::cout << dp(v).sum << (v + 1 == n ? '\n' : ' ');
}
