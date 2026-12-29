---
title: "DynamicLazySegmentTree — 巨大な列の区間更新・区間積"
documentation_of: ./DynamicLazySegmentTree.hpp
---

## 概要・用途

座標圧縮をせずに、長さが最大 `LLONG_MAX` の列で区間更新・区間積・境界探索を行えます。更新時に必要な節点だけを作るため、添字の範囲に比べて更新回数が少ない場合に適しています。

区間全体への作用を節点に記録し、部分更新が必要になったときに子へ伝えます。問い合わせでは祖先の作用を合成しながら木を降ります。問い合わせはすべて `const` で、節点を作りません。

## モノイドと初期値

`sora::LazyMonoid` を満たす M を指定します。値の型 `M::T`、結合的な演算 `M::op(x, y)`、単位元 `M::e()` が必要です。可換性や逆元は不要です。

さらに作用の型 `M::F`、作用 `mapping(f, x)`、合成 `composition(f, g)`、恒等作用 `id()` を定義します。作用は積に分配でき、`composition(f, g)` は **g の後に f** を適用した結果と一致する必要があります。作用の合成には結合則が必要です。作用同士の等値比較やデフォルト構築は不要です。

値と作用に使う型はコピー構築・代入が可能で、各演算は引数を変更せず、値または const 参照で受け取れるようにしてください。代数法則と演算結果が型の範囲に収まることは利用者が保証します。

未更新区間の積は関数ポインタ `M::T (*)(long long, long long)` で指定します。キャプチャのないラムダも使えます。`initial(l, r)` は同じ区間に常に同じ値を返し、任意の `l < m < r` で `M::op(initial(l, m), initial(m, r))` と一致する必要があります。省略時は各要素が単位元です。

区間加算と区間和を扱う例では、未更新の区間も長さを持ちます。零配列なら `initial(l, r)` は `{0, r - l}` を返します。省略すると長さが 0 になり、加算が区間和に反映されません。点代入でも長さを 1 にしてください。

## 公開 API・計算量

長さと添字は `long long` です。長さ N は非負で、`0 <= p < N`、`0 <= l <= r <= N` とします。演算、コピー、初期値関数、述語の評価を O(1) とします。

| API | 内容 | 時間 |
| --- | --- | --- |
| `sora::DynamicLazySegmentTree<M>(n, initial)` | 長さ n で構築。initial は省略可。引数なしなら空列 | O(1) |
| `size()` / `empty()` | 長さ / 空列かどうか | O(1) |
| `set(p, x)` | 位置 p に x を代入 | 償却 O(log N) |
| `apply(p, f)` | 位置 p に作用 f を適用 | 償却 O(log N) |
| `apply(l, r, f)` | [l, r) の各要素に f を適用。空区間では何もしない | 償却 O(log N) |
| `get(p)` | 位置 p の値 | O(log N) |
| `prod(l, r)` | [l, r) を左から順に畳み込んだ積 | O(log N) |
| `all_prod()` | 列全体の積 | O(1) |
| `find_last(l, f)` | `f(prod(l, r))` が真となる最大の r | O(log N) |
| `find_first(r, f)` | `f(prod(l, r))` が真となる最小の l | O(log N) |

空区間の積は単位元です。探索では `f(M::e())` が真で、区間を探索方向に伸ばすにつれて真から偽へ単調に変化することが必要です。述語は同じ入力に同じ値を返すものとし、関数ポインタを使う `find_last<f>(l)`、`find_first<f>(r)` も指定できます。`l == N` なら右端は N、`r == 0` なら左端は 0 です。

構築時の空間は O(1) です。各更新で訪れる節点は最悪 O(log N) 個で、Q 回更新した後の空間は O(min(N, Q log N)) です。節点番号は `int` に収まる必要があります。恒等作用を適用しても節点を生成する場合があります。コピー構築の時間は節点数に比例します。ムーブ構築は O(1) で、元の木は空列になります。

## 使用例

```cpp
#include <cassert>
#include "data_structure/DynamicLazySegmentTree.hpp"

struct AddSum {
    struct T { long long sum, len; };
    using F = long long;
    static T op(T x, T y) { return {x.sum + y.sum, x.len + y.len}; }
    static T e() { return {0, 0}; }
    static T mapping(F f, T x) { return {x.sum + f * x.len, x.len}; }
    static F composition(F f, F g) { return f + g; }
    static F id() { return 0; }
};

int main() {
    constexpr long long n = 1'000'000'000'000LL;
    sora::DynamicLazySegmentTree<AddSum> seg(n, [](long long l, long long r) {
        return AddSum::T{0, r - l};
    });
    seg.apply(0, n, 2);
    seg.set(5, {10, 1});
    assert(seg.prod(4, 7).sum == 14);
    assert(seg.all_prod().sum == 2 * n + 8);
}
```

## 検証

- `verify/DynamicLazySegmentTree.test.cpp` は Library Checker の [Range Affine Range Sum](https://judge.yosupo.jp/problem/range_affine_range_sum) で一次関数による区間更新と区間和を検証します。
- ローカルテスト `verify/local/DynamicSegmentTree.local.cpp` では、文字の一括置換による合成順の確認、空列、長さ `LLONG_MAX` での更新と探索を行います。さらに区間代入・加算、点更新、区間和、両方向の探索を配列と照合します。
