// AtCoder ABC306 E - Best Performances
// https://atcoder.jp/contests/abc306/tasks/abc306_e
#include <iostream>
#include <vector>

#include "../data_structure/TopKSum.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, k, q;
    std::cin >> n >> k >> q;
    std::vector<int> a(n);
    sora::TopKSum<int> sums(k);
    for (int x : a) sums.insert(x);
    while (q--) {
        int x, y;
        std::cin >> x >> y;
        --x;
        sums.erase(a[x]);
        a[x] = y;
        sums.insert(y);
        std::cout << sums.sum() << '\n';
    }
}
