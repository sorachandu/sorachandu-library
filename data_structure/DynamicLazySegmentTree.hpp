#pragma once

#include <cassert>

#include "../math/LazyMonoid.hpp"
#include "DynamicSegmentTree.hpp"

namespace sora {

// 疎な列の点代入・区間作用・区間積・境界探索。問い合わせでは節点を作らない。
// 長さ n と未更新区間の積 initial(l,r) を指定する。省略時はそれぞれ 0 と M::e()。
// composition(f,g) は g の後に f を適用する。演算・コピー・初期値の取得・述語を O(1) とする。
// 区間長を使う場合は initial で長さを設定する。恒等作用でも節点を作る場合がある。
// 更新時間は償却計算量。Q 回の更新で空間 O(min(N, Q log N))。節点番号が int に収まること。
template <LazyMonoid M>
class DynamicLazySegmentTree : public detail::DynamicSegmentTreeBase<M, typename M::F> {
    using Base = detail::DynamicSegmentTreeBase<M, typename M::F>;
    using F = typename M::F;

public:
    using Base::Base;

    // a[p] に f を適用する。0 <= p < N。償却時間 O(log N)。
    void apply(long long p, const F& f) {
        assert(0 <= p && p < this->size());
        apply(p, p + 1, f);
    }

    // [l,r) に f を適用する。0 <= l <= r <= N。空区間では何もしない。償却時間 O(log N)。
    void apply(long long l, long long r, const F& f) {
        this->apply_range(l, r, f);
    }
};

} // namespace sora
