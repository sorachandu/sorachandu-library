---
title: "DynamicFenwickTree — 疎な座標での点更新・区間和・境界探索"
documentation_of: ./DynamicFenwickTree.hpp
---

## 概要

座標の上限だけを決めておけば、クエリを読みながら初めて現れる座標にも加算できます。
例えば、直前の答えによって次の更新位置が決まる場合にも、座標圧縮は不要です。
添字は `long long` 型で、範囲は `[0, N)` です。区間の右端には `N` を指定できます。

通常の Fenwick Tree と同じ経路をたどり、更新で訪れた節点だけを `std::unordered_map` に保存します。
問い合わせでは未登録の節点を零として扱い、節点を追加しません。
配列全体を確保できる場合は、ハッシュ計算の要らない [FenwickTree](./FenwickTree.hpp.html) が適しています。

## API と計算量

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `sora::DynamicFenwickTree<T> tree(N)` | 長さ N の配列を零で初期化 | O(1) |
| `add(p, x)` | 位置 p に x を加算 | 平均償却 O(log N) |
| `set(p, x)` | 位置 p の値を x に変更 | 平均償却 O(log N) |
| `get(p)` | 位置 p の値を返す | 平均 O(log N) |
| `sum(r)` | `[0, r)` の和を返す | 平均 O(log N) |
| `sum(l, r)` | `[l, r)` の和を返す | 平均 O(log N) |
| `find_last(l, f)` | `f(sum(l, r))` が真になる最大の r を返す | 平均 O(log N) |
| `find_first(r, f)` | `f(sum(l, r))` が真になる最小の l を返す | 平均 O(log N) |

T のコピー・加減算と述語の評価を O(1) とします。ハッシュの衝突が集中すると、節点へのアクセスは最悪で保存節点数に比例します。
異なる K 個の座標を更新したとき、各更新経路の長さは O(log N) で、節点は全体で高々 N 個なので、空間計算量は O(min(N, K log N)) です。
値を零に戻しても節点は残ります。

## 前提条件と境界ケース

- `0 <= N <= LLONG_MAX`、`0 <= p < N`、`0 <= l <= r <= N` とします。長さは構築後に変わりません。空区間の和は `T{}` で、N が 0 のときも両方向の探索は 0 を返します。
- T は `T{}` を零元とする加法可換群で、`+=` と `-` が必要です。節点の和や `set` で計算する差分を含め、中間値が表現できる型を使ってください。
- 境界探索では `f(T{})` が真で、同じ引数に対する結果が一定であり、区間を伸ばして一度偽になったら以後も偽であることが必要です。例えば、各点の値が非負なら「和が上限以下」という条件を使えます。関数ポインタは `find_last<f>(l)`、`find_first<f>(r)` の形でも指定できます。

## 使用例

{% raw %}
```cpp
#include "data_structure/DynamicFenwickTree.hpp"
#include <cassert>

int main() {
    constexpr long long n = 1'000'000'000'000'000'000LL;
    sora::DynamicFenwickTree<long long> tree(n);
    tree.add(10, 2);
    tree.add(n - 1, 5);
    assert(tree.sum(11, n) == 5);
    // 各点の値を個数とみなし、左から3番目の要素の座標を求める。
    auto p = tree.find_last(0, [](long long count) { return count < 3; });
    assert(p == n - 1);
    tree.set(p, 1);
    assert(tree.sum(n) == 3);
}
```
{% endraw %}

## 検証

- `verify/DynamicFenwickTree.test.cpp` は Library Checker の [Point Add Range Sum](https://judge.yosupo.jp/problem/point_add_range_sum) で点加算と区間和を検証します。
- `verify/local/DynamicFenwickTree.local.cpp` はローカルで配列とランダムに比較し、点加算・点代入・点取得・区間和・両方向の境界探索を検証します。空列、同じ位置への更新、長さが `LLONG_MAX` の疎な配列も確認します。
