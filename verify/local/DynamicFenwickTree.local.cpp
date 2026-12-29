#include "../../data_structure/DynamicFenwickTree.hpp"

#include <cassert>
#include <climits>
#include <random>
#include <vector>

bool zero(long long x) { return x == 0; }

int main() {
    using Tree = sora::DynamicFenwickTree<long long>;
    Tree sparse(LLONG_MAX);
    const long long p = 1LL << 62;
    assert(sparse.sum(LLONG_MAX) == 0);
    sparse.add(p, 3);
    sparse.add(0, 2);
    sparse.add(LLONG_MAX - 1, 7);
    sparse.add(p, -1);
    assert(sparse.get(p) == 2);
    assert(sparse.sum(p + 1, LLONG_MAX) == 7);
    assert(sparse.find_last<zero>(1) == p);
    assert(sparse.find_first<zero>(LLONG_MAX) == LLONG_MAX);
    sparse.set(LLONG_MAX - 1, 0);
    assert(sparse.find_first<zero>(LLONG_MAX) == p + 1);
    assert(sparse.find_last<zero>(p + 1) == LLONG_MAX);

    std::mt19937 rng(712);
    for (int n = 0; n <= 100; ++n) {
        Tree tree(n);
        std::vector<long long> a(n);
        for (int q = 0; q < 500; ++q) {
            if (n) {
                int i = rng() % n;
                long long x = rng() % 10;
                if (rng() % 2) tree.set(i, x);
                else tree.add(i, x - a[i]);
                a[i] = x;
                assert(tree.get(i) == x);
            }
            int l = rng() % (n + 1), r = l + rng() % (n - l + 1);
            long long sum = 0;
            for (int i = l; i < r; ++i) sum += a[i];
            assert(tree.sum(l, r) == sum);
            auto ok = [limit = rng() % 100](long long x) { return x <= static_cast<long long>(limit); };
            int right = l, left = r;
            sum = 0;
            while (right < n && ok(sum + a[right])) sum += a[right++];
            sum = 0;
            while (left > 0 && ok(sum + a[left - 1])) sum += a[--left];
            assert(tree.find_last(l, ok) == right);
            assert(tree.find_first(r, ok) == left);
        }
    }
}
