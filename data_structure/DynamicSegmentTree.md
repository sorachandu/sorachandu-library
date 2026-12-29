---
title: "DynamicSegmentTree — 巨大な列の点代入・区間積"
documentation_of: ./DynamicSegmentTree.hpp
---

## 概要・用途

座標圧縮をせずに、長さが最大 `LLONG_MAX` の列で点代入・区間積・境界探索を行えます。更新時に必要な節点だけを作るため、添字の範囲に比べて更新回数が少ない場合に適しています。

点代入のたびに根からその位置までの経路を作り、左右の子の積を下から順に計算します。行列積や関数合成など、順序が重要な演算にも使えます。問い合わせはすべて `const` で、節点を作りません。

## モノイドと初期値

`sora::Monoid` を満たす M を指定します。値の型 `M::T`、結合的な演算 `M::op(x, y)`、単位元 `M::e()` が必要です。可換性や逆元は不要です。

値と作用に使う型はコピー構築・代入が可能で、各演算は引数を変更せず、値または const 参照で受け取れるようにしてください。代数法則と演算結果が型の範囲に収まることは利用者が保証します。

未更新区間の積は関数ポインタ `M::T (*)(long long, long long)` で指定します。キャプチャのないラムダも使えます。`initial(l, r)` は同じ区間に常に同じ値を返し、任意の `l < m < r` で `M::op(initial(l, m), initial(m, r))` と一致する必要があります。省略時は各要素が単位元です。

## 公開 API・計算量

長さと添字は `long long` です。長さ N は非負で、`0 <= p < N`、`0 <= l <= r <= N` とします。演算、コピー、初期値関数、述語の評価を O(1) とします。

| API | 内容 | 時間 |
| --- | --- | --- |
| `sora::DynamicSegmentTree<M>(n, initial)` | 長さ n で構築。initial は省略可。引数なしなら空列 | O(1) |
| `size()` / `empty()` | 長さ / 空列かどうか | O(1) |
| `set(p, x)` | 位置 p に x を代入 | 償却 O(log N) |
| `get(p)` | 位置 p の値 | O(log N) |
| `prod(l, r)` | [l, r) を左から順に畳み込んだ積 | O(log N) |
| `all_prod()` | 列全体の積 | O(1) |
| `find_last(l, f)` | `f(prod(l, r))` が真となる最大の r | O(log N) |
| `find_first(r, f)` | `f(prod(l, r))` が真となる最小の l | O(log N) |

空区間の積は単位元です。探索では `f(M::e())` が真で、区間を探索方向に伸ばすにつれて真から偽へ単調に変化することが必要です。述語は同じ入力に同じ値を返すものとし、関数ポインタを使う `find_last<f>(l)`、`find_first<f>(r)` も指定できます。`l == N` なら右端は N、`r == 0` なら左端は 0 です。

構築時の空間は O(1) です。各更新で訪れる節点は最悪 O(log N) 個で、Q 回更新した後の空間は O(min(N, Q log N)) です。節点番号は `int` に収まる必要があります。コピー構築の時間は節点数に比例します。ムーブ構築は O(1) で、元の木は空列になります。

## 使用例

```cpp
#include <cassert>
#include "data_structure/DynamicSegmentTree.hpp"

struct Sum {
    using T = long long;
    static T op(T x, T y) { return x + y; }
    static T e() { return 0; }
};

int main() {
    constexpr long long n = 1'000'000'000'000LL;
    sora::DynamicSegmentTree<Sum> seg(n);
    seg.set(3, 4);
    seg.set(n - 1, 7);
    assert(seg.prod(3, n) == 11);
    assert(seg.find_last(0, [](long long x) { return x <= 4; }) == n - 1);
}
```

## 検証

- `verify/DynamicSegmentTree.test.cpp` は Library Checker の [Point Set Range Composite](https://judge.yosupo.jp/problem/point_set_range_composite) で点代入と非可換な一次関数の合成を検証します。
- ローカルテスト `verify/local/DynamicSegmentTree.local.cpp` では、文字列連結で積の順序、未更新位置、両方向の境界探索を確認し、ムーブ後の状態も検査します。
