#pragma once

#include <cassert>
#include <deque>
#include <optional>
#include <type_traits>
#include <utility>

#include "../math/Monoid.hpp"

namespace sora {
namespace detail {

// 通常版と遅延版で区間の分割、集約、探索を共有する。Action が void なら作用を保持しない。
template <Monoid M, class Action = void>
class DynamicSegmentTreeBase {
    using T = typename M::T;
    using Initial = T (*)(long long, long long);
    static constexpr bool lazy = !std::is_void_v<Action>;
    // 通常版では節点や探索に作用の記憶領域を必要としない。
    struct NoTag {};
    using Tag = std::conditional_t<lazy, std::optional<Action>, NoTag>;

    // value は自身の作用を反映済み。子番号 -1 は初期状態の区間を表す。
    struct Node {
        T value;
        int left = -1, right = -1;
        [[no_unique_address]] Tag tag{};
    };

    long long n_;
    Initial initial_;
    int root_ = -1;
    // 末尾への追加で、再帰中に参照している親や子番号が無効にならない。
    std::deque<Node> nodes_;

    T value(int i, long long l, long long r) const {
        if (i != -1) return nodes_[i].value;
        if (initial_) return initial_(l, r);
        return M::e();
    }

    static Tag compose(const Tag& newer, const Tag& older) {
        if constexpr (lazy) {
            if (!newer) return older;
            if (!older) return newer;
            return Action(M::composition(*newer, *older));
        } else {
            return {};
        }
    }

    Node& ensure(int& i, long long l, long long r) {
        if (i == -1) {
            assert(std::in_range<int>(nodes_.size()));
            nodes_.push_back(Node{value(-1, l, r)});
            i = static_cast<int>(nodes_.size() - 1);
        }
        return nodes_[i];
    }

    static void apply_node(Node& node, const Tag& tag, bool leaf) {
        if constexpr (lazy) {
            node.value = M::mapping(*tag, node.value);
            if (!leaf) node.tag = compose(tag, node.tag);
        }
    }

    // x があるときは一点代入、それ以外は区間作用。対象区間と交わる節点だけを訪れる。
    void update(int& i, long long l, long long r, long long a, long long b,
                const T* x, const Tag& tag) {
        Node& node = ensure(i, l, r);
        if (a <= l && r <= b) {
            if (x) node.value = *x;
            else apply_node(node, tag, r - l == 1);
            return;
        }
        const long long m = l + (r - l) / 2;
        if constexpr (lazy) {
            if (node.tag) {
                apply_node(ensure(node.left, l, m), node.tag, m - l == 1);
                apply_node(ensure(node.right, m, r), node.tag, r - m == 1);
                node.tag.reset();
            }
        }
        if (a < m) update(node.left, l, m, a, b, x, tag);
        if (m < b) update(node.right, m, r, a, b, x, tag);
        node.value = M::op(value(node.left, l, m), value(node.right, m, r));
    }

    // [a,b) を指定方向に畳み込み、述語を満たさなくなる直前の境界を返す。
    // 最後まで満たす場合は -1。祖先の作用は節点の作用より新しく、問い合わせ中は木を変更しない。
    template <bool reverse, class P>
    long long fold(int i, long long l, long long r, long long a, long long b,
                   const Tag& above, T& acc, P& pred) const {
        if (r <= a || b <= l) return -1;
        if (a <= l && r <= b) {
            T part = value(i, l, r);
            if constexpr (lazy) {
                if (above) part = M::mapping(*above, part);
            }
            T next = reverse ? M::op(part, acc) : M::op(acc, part);
            if (pred(std::as_const(next))) {
                acc = std::move(next);
                return -1;
            }
            if (r - l == 1) return reverse ? r : l;
        }
        const long long m = l + (r - l) / 2;
        const Node* node = i == -1 ? nullptr : &nodes_[i];
        const Tag carry = node ? compose(above, node->tag) : above;
        auto left = [&] {
            return fold<reverse>(node ? node->left : -1, l, m, a, b, carry, acc, pred);
        };
        auto right = [&] {
            return fold<reverse>(node ? node->right : -1, m, r, a, b, carry, acc, pred);
        };
        const long long result = reverse ? right() : left();
        if (result != -1) return result;
        return reverse ? left() : right();
    }

protected:
    ~DynamicSegmentTreeBase() = default;

    void apply_range(long long l, long long r, const Tag& tag) {
        assert(0 <= l && l <= r && r <= n_);
        if constexpr (lazy) assert(tag.has_value());
        if (l < r) update(root_, 0, n_, l, r, nullptr, tag);
    }

public:
    // 長さ n >= 0。initial(l,r) は未更新区間 [l,r) の積を返す関数。省略時は M::e()。
    // 分割前の積と左右の積を結合した値が一致すること。時間・空間 O(1)。
    explicit DynamicSegmentTreeBase(long long n = 0, Initial initial = nullptr)
        : n_(n), initial_(initial) { assert(n >= 0); }

    // コピーは節点数に比例する。ムーブ構築は O(1) で、元の木は空列になる。
    DynamicSegmentTreeBase(const DynamicSegmentTreeBase&) = default;
    DynamicSegmentTreeBase(DynamicSegmentTreeBase&& other)
        : n_(std::exchange(other.n_, 0)), initial_(other.initial_),
          root_(std::exchange(other.root_, -1)) {
        nodes_.swap(other.nodes_);
    }

    // 代入前の節点の破棄に加え、コピー代入では代入元の節点数に比例する時間がかかる。
    DynamicSegmentTreeBase& operator=(const DynamicSegmentTreeBase& other) = default;
    // ムーブ代入後の元の木は空列になる。自己ムーブ代入では何もしない。
    DynamicSegmentTreeBase& operator=(DynamicSegmentTreeBase&& other) {
        if (this == &other) return *this;
        nodes_.clear();
        n_ = std::exchange(other.n_, 0);
        initial_ = other.initial_;
        root_ = std::exchange(other.root_, -1);
        nodes_.swap(other.nodes_);
        return *this;
    }

    long long size() const { return n_; }
    bool empty() const { return n_ == 0; }

    // a[p] を x に置き換える。0 <= p < N。償却時間 O(log N)。
    void set(long long p, const T& x) {
        assert(0 <= p && p < n_);
        update(root_, 0, n_, p, p + 1, &x, {});
    }

    // a[p] を返す。0 <= p < N。時間 O(log N)。
    T get(long long p) const {
        assert(0 <= p && p < n_);
        return prod(p, p + 1);
    }

    // [l,r) の積を左から順に求める。0 <= l <= r <= N。空区間は単位元。時間 O(log N)。
    T prod(long long l, long long r) const {
        assert(0 <= l && l <= r && r <= n_);
        T acc = M::e();
        auto accept = [](const T&) { return true; };
        if (l < r) fold<false>(root_, 0, n_, l, r, {}, acc, accept);
        return acc;
    }

    // 全体の積を返す。空列は単位元。時間 O(1)。
    T all_prod() const {
        if (empty()) return M::e();
        return value(root_, 0, n_);
    }

    // f(prod(l,r)) を満たす最大の r。0 <= l <= N。時間 O(log N)。
    // f は単位元で真、右に伸ばすと真から偽へ単調に変化し、同じ入力に同じ値を返すこと。
    template <class P>
    long long find_last(long long l, P f) const {
        assert(0 <= l && l <= n_ && f(M::e()));
        T acc = M::e();
        const auto r = fold<false>(root_, 0, n_, l, n_, {}, acc, f);
        return r == -1 ? n_ : r;
    }

    // 関数ポインタをテンプレート引数に取る。条件と計算量は上と同じ。
    template <bool (*f)(T)>
    long long find_last(long long l) const { return find_last(l, f); }

    // f(prod(l,r)) を満たす最小の l。0 <= r <= N。時間 O(log N)。
    // f の条件は find_last と同様で、左に伸ばす方向に単調であること。
    template <class P>
    long long find_first(long long r, P f) const {
        assert(0 <= r && r <= n_ && f(M::e()));
        T acc = M::e();
        const auto l = fold<true>(root_, 0, n_, 0, r, {}, acc, f);
        return l == -1 ? 0 : l;
    }

    // 関数ポインタをテンプレート引数に取る。条件と計算量は上と同じ。
    template <bool (*f)(T)>
    long long find_first(long long r) const { return find_first(r, f); }
};

} // namespace detail

// 疎な列の点代入・区間積・境界探索。問い合わせでは節点を作らない。
// 長さ n と未更新区間の積 initial(l,r) を指定する。省略時はそれぞれ 0 と M::e()。
// 演算・コピー・初期値の取得・述語を O(1) とする。Q 回の更新で空間 O(min(N, Q log N))。
// 節点番号が int に収まること。更新時間は償却計算量。
template <Monoid M>
class DynamicSegmentTree : public detail::DynamicSegmentTreeBase<M> {
public:
    using detail::DynamicSegmentTreeBase<M>::DynamicSegmentTreeBase;
};

} // namespace sora
