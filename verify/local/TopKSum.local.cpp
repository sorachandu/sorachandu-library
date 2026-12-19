#include "../../data_structure/TopKSum.hpp"

#include <algorithm>
#include <cassert>
#include <numeric>
#include <random>
#include <vector>

template<typename Compare>
void check() {
    std::mt19937 rng(306);
    std::size_t k = 0;
    sora::TopKSum<int, long long, Compare> sums(k);
    std::vector<int> a;
    for (int i = 0; i < 30000; ++i) {
        int x = static_cast<int>(rng() % 13) - 6;
        int op = rng() % 5;
        if (op < 2 && a.size() < 100) {
            sums.insert(x);
            a.push_back(x);
            std::sort(a.begin(), a.end(), Compare{});
        } else if (op == 4) {
            k = rng() % (a.size() + 5);
            sums.set_k(k);
        } else {
            auto it = std::find(a.begin(), a.end(), x);
            assert(sums.erase(x) == (it != a.end()));
            if (it != a.end()) a.erase(it);
        }
        assert(sums.k() == k && sums.size() == a.size());
        assert(sums.sum() == std::accumulate(a.begin(), a.begin() + std::min(k, a.size()), 0LL));
    }
}

int main() {
    sora::TopKSum<int> sums(2);
    assert(sums.sum() == 0 && !sums.erase(0));
    for (int i = 0; i < 3; ++i) sums.insert(2000000000);
    assert(sums.sum() == 4000000000LL);
    assert(sums.erase(2000000000) && sums.sum() == 4000000000LL);
    sums.insert(-3);
    sums.set_k(0);
    assert(sums.sum() == 0);
    sums.set_k(10);
    assert(sums.sum() == 3999999997LL);
    check<std::greater<int>>();
    check<std::less<int>>();
}
