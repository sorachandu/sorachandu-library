---
title: "RadixMask — K 進数による状態圧縮 DP"
documentation_of: ./RadixMask.hpp
---

## 概要

`sora::RadixMask<K>` は、各要素が K 通りの値を取る長さ N の配列を、整数 1 個で表します。
桁 0 を最下位とし、桁 i の値を `a[i]` とすると、状態 s は `a[i] * K^i` の総和です。
そのまま `dp[s]` の添字に使えます。DP 配列は利用者が用意します。

1 回の遷移で少数の桁を更新する場合に向いています。3 進数で複数の桁を一括操作する場合は
[TernaryMask]({{ '/utility/TernaryMask.hpp.html' | relative_url }}) も使えます。

## API・計算量

`sora::RadixMask<K> r(n)` は K の 0 乗から N 乗までを整数で前計算します。
構築時間と追加空間は O(N) です。以下の操作はすべて最悪時間・追加空間 O(1) です。
更新は元の整数を変更せず、新しい状態を返します。

| 操作 | 戻り値と前提条件 |
| --- | --- |
| `r.size()` | 状態数 K^N |
| `r.full()` | 全桁が K − 1 の状態 `r.size() - 1` |
| `r.get(s, i)` | 桁 i の値。s を K^i で割った商を K で割った余り |
| `r.set(s, i, x)` | 桁 i を x に置き換えた状態。x は [0, K) |
| `r.add(s, i, d)` | 桁 i に d を加えた状態。加算後の桁の値が [0, K) に収まること |
| `r.flip(s)` | 全桁の値 x を K − 1 − x に置き換えた状態 `r.full() - s` |

## 制約と境界

- K は 2 以上の `int` 型のテンプレート引数です。桁数、桁番号、桁の値、差分も `int` です。
- 状態と状態数は `std::int64_t` です。N が負なら `std::invalid_argument`、K^N がこの型に収まらなければ `std::overflow_error` を送出します。N の上限は 2 進数で 62、3 進数で 39、10 進数で 18 です。
- s は [0, K^N)、i は [0, N) です。N = 0 なら状態は 0 だけで、指定できる桁はありません。各操作の前提条件はデバッグ時に `assert` で検査します。

## 使用例

```cpp
#include "utility/RadixMask.hpp"
#include <cassert>

int main() {
    const sora::RadixMask<10> r(4);
    const auto s = r.set(0, 2, 7);  // 0700
    const auto t = r.add(s, 2, -3);
    assert(r.get(s, 2) == 7);
    assert(t == 400);
    assert(r.flip(t) == 9599);
}
```

## 検証

`verify/local/RadixMask.local.cpp` で、K = 2, 3, 4 は N = 0〜5、K = 10 は N = 0〜3 の全状態を桁配列と照合します。
3 進数では両クラスの共通操作も比較します。大きな基数、状態数の上限付近、負の桁数とオーバーフロー時の例外もローカルで検証します。
Library Checker による直接の検証はありません。
