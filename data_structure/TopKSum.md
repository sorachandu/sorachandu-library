---
title: TopKSum（上位 K 個の和）
documentation_of: ./TopKSum.hpp
---

多重集合に値を追加・削除しながら、大きい順に K 個の和を求めます。
配列の各要素を更新するたびに上位 K 個の合計を求める問題や、長さが一定の窓をずらしながら下位 K 個の合計を求める問題に使えます。

## API と計算量

`sora::TopKSum<T, Sum = long long, Compare = std::greater<T>>` の要素数を N とします。
比較、コピー、加減算に定数時間かかるとき、空間計算量は O(N) です。

| 操作 | 動作 | 時間計算量 |
| --- | --- | --- |
| `TopKSum(k)` | K を k に設定し、空の多重集合を作る | O(1) |
| `insert(x)` | x を 1 個追加する | O(log N) |
| `erase(x)` | x を 1 個削除して true を返す。見つからなければ何も変更せず false を返す | O(log N) |
| `sum()` | 上位 min(K, N) 個の和を Sum 型で返す | O(1) |
| `set_k(k)` | K を k に変更する | 償却 O(D)。D = 0 なら O(1) |
| `size()`, `k()` | それぞれ N、設定した K を返す | O(1) |

D は変更前後の min(K, N) の差の絶対値です。
上位 min(K, N) 個と残りの要素を別々の `std::multiset` に格納し、上位の和を保持します。
K を変えるときは境界の D 個のノードを移します。移動先の先頭か末尾を挿入位置として指定できるので、1 個あたり償却 O(1) です。

## 前提条件と境界ケース

- K は非負です。K が 0 のときや集合が空のとき、和は 0 です。K が N を超えるときは全要素の和を返します。
- 同じ値も 1 個ずつ数えます。上位に負の値が含まれる場合も、その値を和に含めます。
- `Compare` は値の大小を区別する順序を定めます。`std::less<T>` を指定すると小さい順に選びます。
- 各値を `Sum` に変換して加減算します。`Sum{}` が 0 で、途中の計算も含めてオーバーフローしない型を指定してください。

## 使用例

```cpp
#include <cassert>
#include "data_structure/TopKSum.hpp"

int main() {
    sora::TopKSum<int> s(2);
    s.insert(7);
    s.insert(7);
    s.insert(3);
    assert(s.sum() == 14);
    s.erase(7);
    assert(s.sum() == 10);
    s.set_k(1);
    assert(s.sum() == 7);
}
```

## 検証範囲

[ローカルテスト](https://github.com/sorachandu/sorachandu-library/blob/main/verify/local/TopKSum.local.cpp)では挿入・削除・K の変更をランダムに繰り返し、操作のたびに配列をソートして上位 K 個と下位 K 個の和を照合します。空集合、重複、負数、K = 0、K > N、32 ビット符号付き整数に収まらない和も確認します。

[ABC306 E の提出例](https://github.com/sorachandu/sorachandu-library/blob/main/examples/TopKSum.cpp)では、更新前の値を 1 個削除し、更新後の値を追加します。公式ジャッジでの検証はしていません。
