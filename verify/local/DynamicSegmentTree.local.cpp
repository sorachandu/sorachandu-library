#include <algorithm>
#include <cassert>
#include <climits>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "../../data_structure/DynamicLazySegmentTree.hpp"

// 文字列の連結で左右の順序を検査する。
struct Concat {
    using T = std::string;
    static T e() { return {}; }
    static T op(const T& x, const T& y) { return x + y; }
};

// 文字の一括置換。空白は恒等作用。
struct Paint : Concat {
    using F = char;
    static F id() { return ' '; }
    static T mapping(F f, const T& x) { return f == id() ? x : T(x.size(), f); }
    static F composition(F f, F g) { return f == id() ? g : f; }
};

// 区間代入と区間加算を一次関数で表す。
struct Sum {
    struct T { long long sum, len; };
    struct F { long long a, b; };
    static T e() { return {0, 0}; }
    static T op(T x, T y) { return {x.sum + y.sum, x.len + y.len}; }
    static T mapping(F f, T x) { return {f.a * x.sum + f.b * x.len, x.len}; }
    static F composition(F f, F g) { return {f.a * g.a, f.a * g.b + f.b}; }
    static F id() { return {1, 0}; }
};

bool zero(Sum::T x) { return x.sum == 0; }

int main() {
    sora::DynamicSegmentTree<Concat> s(5);
    assert(s.all_prod().empty());
    s.set(3, "c");
    s.set(0, "a");
    s.set(2, "b");
    assert(s.get(1).empty() && s.prod(0, 5) == "abc");
    assert(s.find_last(0, [](auto x) { return std::string("ab").starts_with(x); }) == 3);
    assert(s.find_first(5, [](auto x) { return std::string("bc").ends_with(x); }) == 1);

    auto moved = std::move(s);
    assert(s.empty() && s.all_prod().empty());
    s = std::move(moved);
    assert(moved.empty() && s.all_prod() == "abc");
    sora::DynamicLazySegmentTree<Paint> paint(9, [](long long l, long long r) {
        return std::string(r - l, 'a');
    });
    paint.apply(2, 7, 'b');
    paint.apply(0, 9, 'c');
    assert(paint.prod(2, 5) == "ccc");
    paint.apply(1, 4, 'd');
    assert(paint.all_prod() == "cdddccccc");
    assert(paint.find_first(6, [](const auto& x) { return std::string("dddcc").ends_with(x); }) == 1);

    using Tree = sora::DynamicLazySegmentTree<Sum>;
    const auto init = [](long long l, long long r) { return Sum::T{0, r - l}; };
    Tree empty;
    empty.apply(0, 0, {1, 5});
    assert(empty.empty() && empty.all_prod().len == 0);
    assert(empty.find_last<zero>(0) == 0 && empty.find_first<zero>(0) == 0);
    Tree huge(LLONG_MAX, init);
    huge.apply(0, LLONG_MAX, {0, 1});
    assert(huge.all_prod().sum == LLONG_MAX);
    assert(huge.find_last(0, [](auto x) { return x.sum < LLONG_MAX; }) == LLONG_MAX - 1);
    huge.set(LLONG_MAX - 1, {0, 1});
    assert(huge.find_first<zero>(LLONG_MAX) == LLONG_MAX - 1);
    assert(huge.get(0).sum == 1 && huge.all_prod().sum == LLONG_MAX - 1);

    std::mt19937 rng(123);
    for (int n = 1; n <= 50; ++n) {
        Tree t(n, init);
        std::vector<long long> a(n);
        for (int iter = 0; iter < 1500; ++iter) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) std::swap(l, r);
            int p = rng() % n, x = rng() % 10;
            if (iter % 5 == 0) {
                t.set(p, {x, 1});
                a[p] = x;
            } else if (iter % 5 == 1) {
                t.apply(p, {1, x});
                a[p] += x;
            } else {
                int k = rng() % 2;
                t.apply(l, r, {k, x});
                for (int i = l; i < r; ++i) a[i] = k * a[i] + x;
            }
            l = rng() % (n + 1);
            r = rng() % (n + 1);
            if (l > r) std::swap(l, r);
            long long sum = 0, total = 0;
            for (int i = 0; i < n; ++i) {
                total += a[i];
                if (l <= i && i < r) sum += a[i];
            }
            assert(t.get(p).sum == a[p] && t.all_prod().sum == total);
            assert(t.prod(l, r).sum == sum && t.prod(l, r).len == r - l);
            int limit = rng() % 100;
            auto ok = [limit](Sum::T v) { return v.sum <= limit; };
            int i = l, j = r;
            sum = 0;
            while (i < n && sum + a[i] <= limit) sum += a[i++];
            sum = 0;
            while (j && sum + a[j - 1] <= limit) sum += a[--j];
            assert(t.find_last(l, ok) == i && t.find_first(r, ok) == j);
        }
    }
}
