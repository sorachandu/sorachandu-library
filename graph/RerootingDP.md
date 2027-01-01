---
title: "RerootingDP — 全方位木DP"
documentation_of: ./RerootingDP.hpp
---

## 概要

各頂点を根にしたときの木全体の DP 値をまとめて計算します。前処理後は根を自由に選び、任意の頂点の部分木の値も取得できます。頂点数を N とし、各値のサイズと演算・コピーの時間が O(1) なら、前処理の時間と空間はともに O(N) です。

## API・計算量

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `sora::rerootingdp<V, E>(op, e, put_edge, put_vertex, g, root = 0)` | クエリオブジェクトを生成 | O(N) |
| `dp(v)` | v を根とした木全体の DP 値 | O(1) |
| `dp(r, v)` | r を根としたときの v の部分木の値。r = v なら木全体の値 | O(log N) |
| `dp.is_in_subtree(r, v)` | 前処理時に v が r の真の子孫か。r = v なら false | O(1) |

## 仕様・使い方

入力は頂点番号が `[0, N)` の空でない無向木です。隣接リスト `g` は変更しません。`root` は前処理と子孫判定に使う根で、どの頂点を選んでも全体・部分木の DP 値は同じです。

- `V` は頂点で確定した値、`E` は辺を通じて隣の頂点に渡す寄与です。両者は異なる型でも構いません。どちらもコピー可能な型を使い、デフォルトコンストラクタは不要です。
- `op(E, E) -> E` は結合則と交換則を満たし、`e` を単位元とします。
- `put_edge(V, int id) -> E` は隣接頂点側の値を寄与に変換します。`g[u]` に `(v, id)`、`g[v]` に `(u, ~id)` を格納すると、u が v 側の値を受け取るときに `id`、逆向きに `~id` が渡ります。両方向の ID はそれぞれの隣接リストから読むため、任意の整数を指定できます。
- `put_vertex(E, int u) -> V` は寄与の総積と頂点番号から頂点の値を求めます。葉や 1 頂点の木では `put_vertex(e, u)` がその部分木の値です。

戻り値の型は `sora::RerootingResult<V>` です。`sora::RerootingResult<V>(op, e, put_edge, put_vertex, g, root = 0)` でも同じ計算量で構築でき、その場合は `e` から `E` を推論します。旧版の公開配列は廃止しました。`ans[v]` の代わりに `dp(v)` を使ってください。

## 仕組み

木の各辺を取り除くと、両端にそれぞれ部分木が残ります。両端を根とする部分木の値を記録しておけば、根を変えても必要な側の値を取り出せます。

まずスタックで DFS の訪問順を求め、逆順に子から親へ値を集めます。次に訪問順に親から子へ値を伝えます。各頂点で隣接リストの先頭と末尾から累積積を取ると、特定の子の寄与を除いた値を子ごとに O(1) で求められます。再帰を使わないため、木の深さに応じてコールスタックが増えることはありません。

`dp(r, v)` で `r != v` の場合は、v から r に向かう最初の辺を取り除き、v 側の値を返します。前処理時に r が v の子孫なら、各子の部分木が DFS の訪問順で連続することを利用し、r を含む子を二分探索します。それ以外では v と親を結ぶ辺を取り除きます。

## 使用例

{% raw %}
```cpp
#include "graph/RerootingDP.hpp"
#include <cassert>
#include <utility>
#include <vector>

int main() {
    // 各頂点から最も遠い頂点までの距離を求める。
    struct Height { int distance; };
    std::vector<std::vector<std::pair<int, int>>> g{
        {{1, 0}}, {{0, ~0}, {2, 1}}, {{1, ~1}}
    };
    auto dp = sora::rerootingdp<Height, int>(
        [](int a, int b) { return a < b ? b : a; }, 0,
        [](Height h, int) { return h.distance + 1; },
        [](int d, int) { return Height{d}; }, g);
    assert(dp(0).distance == 2);
    assert(dp(1).distance == 1);
    assert(dp(2, 1).distance == 1);  // 頂点 1 の部分木は {0, 1}
    assert(dp(0, 2).distance == 0);  // 葉では単位元を使う
}
```
{% endraw %}

## 検証

- [Tree Path Composite Sum](https://judge.yosupo.jp/problem/tree_path_composite_sum)（`verify/TreePathCompositeSum.test.cpp`）で、各辺の一次関数を合成した値の総和を全ての根について求めます。
- `verify/local/TreeAlgorithms.local.cpp` では、辺の向きで重みが変わるランダム木で全ての根と部分木の値を単純な木 DP と照合します。20 万頂点のパスと星形の木でも部分木の値と子孫判定を確認します。

## 参考資料・旧実装の出典

旧実装は [noya2 さんの全方位木 DP](https://noya2ruler.github.io/noya2_Library/tree/rerootingdp.hpp)（Copyright (c) 2022 Noya2、MIT License）を利用していました。現行版は従来の関数とクエリの仕様をもとに新たに実装しています。
