---
title: 提出用テンプレート（template.cpp）
documentation_of: ./template.cpp
---

GNU C++20 以降を想定した提出用テンプレートです。下の整形版もそのままコピーできます。

## std::tupleの入出力

次の例では、各行を整数、文字列、整数の組として読み込みます。テンプレートの `main` を置き換えてください。

```cpp
int main() {
    int n;
    input(n);
    std::vector<std::tuple<int, std::string, int>> rows(n);
    input(rows);
    output(rows);
}
```

入力例

```text
2
1 red 10
2 blue 20
```

出力例

```text
[{1,red,10}, {2,blue,20}]
```

- `input(x...)` は空白区切りの値を左から読み、各引数を更新します。コンテナの長さは読み取らないので、先に要素数を決めてください。空タプルや空の範囲は入力を消費しません。
- `output(x...)` は引数の間に空白を入れ、末尾に改行を出力します。`output()` は改行だけを出力します。`write_value(x)` は 1 つの値を改行なしで出力します。
- ストリーム演算子を優先するので、文字列はそのまま扱います。範囲は `[1, 2]`、`pair` と `tuple` は `{1,2}`、空タプルは `{}` と表示します。括弧はデバッグ用です。解答で空白区切りが必要なら、構造化束縛で取り出して `output(a, b)` とします。
- `std::apply` で組の要素を展開し、入れ子も同じ規則で処理します。入出力の時間は訪れる要素数と読み書きする文字数の和に比例し、再帰の追加空間は入れ子の深さに比例します。`stack`、`queue`、`priority_queue` の出力にはコピーの時間と領域、全要素を取り出す時間が加わります。要素のコピーと比較が定数時間なら、長さ N の優先度付きキューの出力は O(N log N) 時間、O(N) 追加空間です。
- ストリーム入力ができない数値型は `long long` を経由するため、`i128` の入力もその範囲に限ります。出力は `i128` の全域に対応します。


## 検証

[ローカルテスト](https://github.com/sorachandu/sorachandu-library/blob/main/verify/local/Template.local.cpp) で、`YesNo` の両方の出力と改行、空タプル、入れ子、配列、コンテナアダプタの表示と、整数演算の境界値、複数配列の並べ替えを確認しています。テンプレート全体を対象とする公式問題での検証はありません。

## 整形版

```cpp
#include <bits/stdc++.h>
using namespace std;
#pragma region templates
// ライブラリ出典: https://sorachandu.github.io/sorachandu-library/
struct Init {
    Init() {
        std::ios::sync_with_stdio(false);
        std::cin.tie(nullptr);
        std::cout << std::setprecision(13);
    }
} init;
using ll = long long;
using ull = unsigned long long;
using i128 = __int128_t;
using pii = std::pair<int, int>;
using pll = std::pair<ll, ll>;
template <class T> using minpq = std::priority_queue<T, std::vector<T>, std::greater<T>>;
[[maybe_unused]] constexpr int INF = (1<<30)-1;
[[maybe_unused]] constexpr ll INFL = 1LL<<60;

#define rep(i, x, n) for (int i = (x); i < (n); ++i)
#define REP(i, x, n) for (int i = (x); i <= (n); ++i)
#define rrep(i, x, n) for (int i = (x-1); i >= (n); ++i)
#define all(x) std::begin(x), std::end(x)
#define rall(x) std::rbegin(x), std::rend(x)
#define Yes std::cout << "Yes\n"
#define No std::cout << "No\n"
#define YES std::cout << "YES\n"
#define NO std::cout << "NO\n"
#define END(x) (std::cout << (x) << '\n', std::exit(0))
#define debug(x) (std::cerr << #x << " = " << (x) << '\n')

void YesNo(bool ok) {
    std::cout << (ok ? "Yes\n" : "No\n");
}

std::string i128_to_str(const i128 &x) {
    __uint128_t u = x;
    if (x < 0)
        u = -u;
    std::string s;
    do {
        s += '0' + u % 10;
    } while (u /= 10);
    if (x < 0)
        s += '-';
    std::reverse(all(s));
    return s;
}

// 要素を左から読み込む。コンテナは事前に確保した要素だけを更新する。全要素数に比例。
template <class T> void read_value(T &x) {
    if constexpr (requires { std::cin >> x; })
        std::cin >> x;
    else if constexpr (std::ranges::range<T>)
        for (auto &e : x)
            read_value(e);
    else if constexpr (requires { std::tuple_size<T>::value; })
        std::apply([](auto &...e) { (read_value(e), ...); }, x);
    else {
        ll v;
        if (std::cin >> v)
            x = v;
    }
}
void input(auto &...x) {
    (read_value(x), ...);
}

template <class T> void write_value(const T &x);
template <char> void write_values() {}
template <char delim> void write_values(const auto &first, const auto &...rest) {
    write_value(first);
    ((std::cout << delim, write_value(rest)), ...);
}
// 全要素を順に出力する。アダプタはコピーし、取り出しにかかる時間を加算する。
template <class T> void write_value(const T &x) {
    if constexpr (requires { std::cout << x; })
        std::cout << x;
    else if constexpr (std::ranges::range<const T>) {
        std::cout << '[';
        const char *sep = "";
        for (const auto &e : x) {
            std::cout << std::exchange(sep, ", ");
            write_value(e);
        }
        std::cout << ']';
    } else if constexpr (requires { std::tuple_size<T>::value; }) {
        std::cout << '{';
        std::apply([](const auto &...e) { write_values<','>(e...); }, x);
        std::cout << '}';
    } else if constexpr (std::is_convertible_v<T, i128>)
        std::cout << i128_to_str(x);
    else {
        std::cout << '[';
        const char *sep = "";
        for (auto q = x; !q.empty(); q.pop()) {
            std::cout << std::exchange(sep, ", ");
            if constexpr (requires { q.top(); })
                write_value(q.top());
            else
                write_value(q.front());
        }
        std::cout << ']';
    }
}
// 引数を空白で区切り、最後に改行する。引数がなければ改行だけを出力する。
void output(const auto &...x) {
    write_values<' '>(x...);
    std::cout << '\n';
}

template <class T, class U> bool chmin(T &a, U b) {
    return a > b ? (a = b, true) : false;
}
template <class T, class U> bool chmax(T &a, U b) {
    return a < b ? (a = b, true) : false;
}
// b>=0、結果が ll に収まること。0^0=1。O(log b)
ll ll_pow(ll a, ll b) {
    assert(b >= 0);
    ll r = 1;
    while (b) {
        if (b & 1)
            r *= a;
        if ((b >>= 1) != 0)
            a *= a;
    }
    return r;
}
// floor(sqrt(x))。x<=0 なら 0。O(1)
ll ll_sqrt(ll x) {
    if (x <= 0)
        return 0;
    ll r = std::sqrt(x);
    while (i128(r + 1) * (r + 1) <= x)
        ++r;
    while (i128(r) * r > x)
        --r;
    return r;
}
// x>0、a>1。a^k>=x となる最小の整数 k を返す。O(log_a x)
ll ll_log(ll x, ll a = 2) {
    assert(x > 0 && a > 1);
    ll k = 0;
    for (--x; x; x /= a)
        ++k;
    return k;
}
// vector または string の要素を 0 始まりの添字と組にしてコピーする。O(N)
template <class T> auto enumerate(const T &v) {
    std::vector<std::pair<int, typename T::value_type>> r;
    r.reserve(v.size());
    int i = 0;
    for (const auto &e : v)
        r.emplace_back(i++, e);
    return r;
}

// 長さ N の異なる K 個の配列を先頭配列の比較順に並べ替え、元の添字を返す。同値の順序は未規定。
// 比較・コピーを O(1) として時間 O(K + N log N + KN)、追加空間 O(N)。
auto multiple_sort(auto comp, auto &first, auto &...rest) {
    auto n = first.size();
    if (((rest.size() != n) || ...))
        throw std::invalid_argument("Vectors must have the same size");
    std::vector<std::size_t> p(n);
    std::iota(all(p), std::size_t{0});
    std::sort(all(p), [&](auto i, auto j) { return comp(first[i], first[j]); });
    auto reorder = [&](auto &v) {
        const auto src = v;
        for (std::size_t i = 0; i < n; ++i)
            v[i] = src[p[i]];
    };
    reorder(first);
    (reorder(rest), ...);
    return p;
}
#pragma endregion templates

int main() {
    
}
```
