#pragma once

#include <algorithm>
#include <cassert>
#include <concepts>
#include <optional>
#include <utility>
#include <vector>

namespace sora {

// 全方位木 DP の結果。任意の根での全体・部分木の値と、前処理時の子孫関係を問い合わせられる。
// 各クエリの頂点番号は [0, N)。V のコピーは O(1) とする。
template<class V>
class RerootingResult {
    std::vector<int> begin_, end_;
    std::vector<std::vector<int>> children_;
    // down_[u] は親との辺を切ったときの u 側の値、up_[u] は親側の値。
    std::vector<std::optional<V>> down_, up_, whole_;

    bool valid(int v) const { return 0 <= v && v < static_cast<int>(begin_.size()); }

public:
    // rerootingdp と同じ条件で構築する。型 E は単位元 e から推論する。時間・空間 O(N)。
    template<class E>
    RerootingResult(auto op, E e, auto put_edge, auto put_vertex,
                    const std::vector<std::vector<std::pair<int, int>>>& g, int root = 0)
        requires requires(V x, E a, int i) {
            { op(a, a) } -> std::convertible_to<E>;
            { put_vertex(a, i) } -> std::convertible_to<V>;
            { put_edge(x, i) } -> std::convertible_to<E>;
        }
        : begin_(g.size()), end_(g.size()), children_(g.size()),
          down_(g.size()), up_(g.size()), whole_(g.size()) {
        const int n = static_cast<int>(g.size());
        assert(0 <= root && root < n);
        std::vector<int> parent(n, -1), order, stack{root};
        order.reserve(n);
        while (!stack.empty()) {
            const int u = stack.back();
            stack.pop_back();
            begin_[u] = static_cast<int>(order.size());
            order.push_back(u);
            if (u != root) children_[parent[u]].push_back(u);
            for (auto [v, id] : g[u]) {
                if (v == parent[u]) continue;
                assert(0 <= v && v < n && v != root && parent[v] == -1);
                parent[v] = u;
                stack.push_back(v);
            }
        }
        assert(order.size() == g.size());
        // 子から親への寄与は、親側の計算でも再利用する。
        std::vector<E> incoming(n, e);
        for (int i = n - 1; i >= 0; --i) {
            const int u = order[i];
            end_[u] = i + 1;
            E sum = e;
            for (auto [v, id] : g[u]) {
                if (v == parent[u]) continue;
                end_[u] = std::max(end_[u], end_[v]);
                incoming[v] = put_edge(*down_[v], id);
                sum = op(sum, E(incoming[v]));
            }
            down_[u].emplace(put_vertex(sum, u));
        }

        std::vector<E> suffix;
        for (int u : order) {
            const auto& children = children_[u];
            const int count = static_cast<int>(children.size());
            suffix.assign(count + 1, e);
            for (int i = count - 1; i >= 0; --i)
                suffix[i] = op(E(incoming[children[i]]), E(suffix[i + 1]));

            E prefix = e;
            if (u != root) {
                for (auto [v, id] : g[u]) {
                    if (v == parent[u]) {
                        prefix = put_edge(*up_[u], id);
                        break;
                    }
                }
            }
            whole_[u].emplace(put_vertex(op(prefix, E(suffix[0])), u));
            for (int i = 0; i < count; ++i) {
                const int v = children[i];
                // prefix は親側と先頭 i 個の子の寄与を含む。
                up_[v].emplace(put_vertex(op(prefix, E(suffix[i + 1])), u));
                if (i + 1 < count) prefix = op(prefix, E(incoming[v]));
            }
        }
    }

    // 構築時の根のもとで v が r の真の子孫かを返す。r == v なら false。O(1)。
    bool is_in_subtree(int r, int v) const {
        assert(valid(r) && valid(v));
        return begin_[r] < begin_[v] && begin_[v] < end_[r];
    }

    // v を根とする木全体の値を返す。O(1)。
    V operator()(int v) const {
        assert(valid(v));
        return *whole_[v];
    }

    // r を根としたときの v の部分木の値を返す。r == v なら木全体。O(log N)。
    V operator()(int r, int v) const {
        if (r == v) return (*this)(v);
        if (!is_in_subtree(v, r)) return *down_[v];
        // 子の区間は訪問順に並ぶ。右端が r の訪問位置を初めて超える子を探す。
        const auto& children = children_[v];
        auto it = std::upper_bound(children.begin(), children.end(), begin_[r],
                                   [&](int pos, int child) { return pos < end_[child]; });
        return *up_[*it];
    }
};

// 空でない無向木 g の根を root として前処理し、RerootingResult<V> を返す。g は変更しない。
// root を含む頂点番号は [0, N)。両方向の ID は各隣接リストから読み取る。
// 逆向きの ID には従来どおり ~id を使える。
// u から見た各隣接頂点 v 側の値 x を put_edge(x,id) で E に変換し、
// 単位元 e の可換モノイド演算 op でまとめた値 s から put_vertex(s,u) で V を得る。
// 各操作と値のコピーが定数時間、各値が定数サイズなら構築時間・空間ともに O(N)。
template<class V, class E>
auto rerootingdp(auto op, E e, auto put_edge, auto put_vertex,
                 const std::vector<std::vector<std::pair<int, int>>>& g, int root = 0) {
    return RerootingResult<V>(std::move(op), std::move(e), std::move(put_edge),
                              std::move(put_vertex), g, root);
}

} // namespace sora
