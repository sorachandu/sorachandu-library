#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <vector>

#include "../../utility/RadixMask.hpp"
#include "../../utility/TernaryMask.hpp"

using Digits = std::vector<int>;

Digits decode(std::int64_t s, int n, int k) {
    Digits a(n);
    for (int& x : a) {
        x = s % k;
        s /= k;
    }
    return a;
}

std::int64_t encode(const Digits& a, int k) {
    std::int64_t s = 0;
    for (auto it = a.rbegin(); it != a.rend(); ++it) s = s * k + *it;
    return s;
}

template<int K>
void check_common(int n, const auto& mask) {
    const sora::RadixMask<K> radix(n);
    assert(mask.full() == encode(Digits(n, K - 1), K));
    assert(mask.size() == mask.full() + 1);
    for (int s = 0; s < mask.size(); ++s) {
        auto a = decode(s, n, K);
        for (int i = 0; i < n; ++i) {
            const int old = a[i];
            assert(mask.get(s, i) == old && radix.get(s, i) == old);
            for (int x = 0; x < K; ++x) {
                a[i] = x;
                const auto t = encode(a, K);
                assert(mask.set(s, i, x) == t && radix.set(s, i, x) == t);
                assert(mask.add(s, i, x - old) == t && radix.add(s, i, x - old) == t);
            }
            a[i] = old;
        }
        for (int& x : a) x = K - 1 - x;
        assert(mask.flip(s) == encode(a, K) && mask.flip(s) == radix.flip(s));
    }
}

void check_ternary(int n) {
    const sora::TernaryMask t(n);
    check_common<3>(n, t);
    for (int s = 0; s < t.size(); ++s) {
        const auto a = decode(s, n, 3);
        unsigned sets[3]{};
        for (int i = 0; i < n; ++i) sets[a[i]] |= 1u << i;
        assert(t.zero(s) == sets[0] && t.one(s) == sets[1] && t.two(s) == sets[2]);
        assert(t.encode(t.one(s), t.two(s)) == s);
        assert(t.sum(s) == std::accumulate(a.begin(), a.end(), 0));
        for (int x = 0; x < 3; ++x)
            assert(t.count(s, x) == std::count(a.begin(), a.end(), x));

        for (unsigned m = 0; m < (1u << n); ++m) {
            for (int x = 0; x < 3; ++x) {
                auto b = a;
                for (int i = 0; i < n; ++i)
                    if (m >> i & 1) b[i] = x;
                assert(t.assign(s, m, x) == encode(b, 3));
            }
            for (int d : {-1, 1}) {
                if (m & sets[1 + d]) continue;
                auto b = a;
                for (int i = 0; i < n; ++i)
                    if (m >> i & 1) b[i] += d;
                assert((d == 1 ? t.increment(s, m) : t.decrement(s, m)) == encode(b, 3));
            }
        }
        for (int u = 0; u < t.size(); ++u) {
            const auto b = decode(u, n, 3);
            Digits lo(n), hi(n);
            for (int i = 0; i < n; ++i) {
                lo[i] = std::min(a[i], b[i]);
                hi[i] = std::max(a[i], b[i]);
            }
            assert(t.digit_min(s, u) == encode(lo, 3));
            assert(t.digit_max(s, u) == encode(hi, 3));
            assert(t.is_subset(s, u) == (lo == a));
        }
    }
}

template<class Error, class Mask>
void check_error(int n) {
    try {
        Mask mask(n);
        assert(false);
    } catch (const Error&) {}
}

int main() {
    for (int n = 0; n <= 5; ++n) {
        check_common<2>(n, sora::RadixMask<2>(n));
        check_common<3>(n, sora::RadixMask<3>(n));
        check_common<4>(n, sora::RadixMask<4>(n));
        if (n <= 3) check_common<10>(n, sora::RadixMask<10>(n));
        check_ternary(n);
    }
    const sora::RadixMask<2> binary(62);
    assert(binary.size() == (std::int64_t{1} << 62));
    assert(binary.add(binary.full(), 61, -1) == (std::int64_t{1} << 61) - 1);
    const auto top = std::int64_t{1} << 61;
    assert(binary.get(top, 61) == 1 && binary.set(0, 61, 1) == top);
    assert(binary.add(0, 61, 1) == top && binary.flip(top) == top - 1);
    assert(sora::RadixMask<3>(39).size() == 4'052'555'153'018'976'267LL);
    assert(sora::RadixMask<10>(18).size() == 1'000'000'000'000'000'000LL);

    const sora::TernaryMask t(11);
    const auto all = (1u << 11) - 1;
    const int mid = t.increment(0, all);
    assert(t.size() == 177147 && mid == 88573 && t.one(mid) == all);
    assert(t.decrement(t.full(), all) == mid);
    const int high = t.assign(0, 1u << 10, 2);
    assert(high == 118098 && t.encode(0, t.two(high)) == high);
    assert(t.digit_min(high, mid) == 59049 && t.digit_max(high, mid) == mid + 59049);
    assert(!t.is_subset(high, mid) && t.is_subset(high, t.full()));

    constexpr int k = std::numeric_limits<int>::max();
    const sora::RadixMask<k> large(2);
    assert(large.set(large.full(), 1, 0) == k - 1);
    assert(large.get(large.full(), 1) == k - 1);
    assert(large.add(large.full(), 1, 1 - k) == k - 1);
    assert(large.add(0, 1, k - 1) == large.flip(k - 1));
    check_error<std::overflow_error, sora::RadixMask<k>>(3);
    check_error<std::overflow_error, sora::RadixMask<2>>(k);
    check_error<std::overflow_error, sora::RadixMask<3>>(40);
    check_error<std::invalid_argument, sora::RadixMask<3>>(-1);
    check_error<std::invalid_argument, sora::TernaryMask>(-1);
    check_error<std::overflow_error, sora::RadixMask<2>>(63);
    check_error<std::overflow_error, sora::RadixMask<10>>(19);
    check_error<std::overflow_error, sora::TernaryMask>(17);

    // 16 ビットの最上位と全ビットを使い、状態番号や重みが切り詰められないことも確認する。
    const sora::TernaryMask limit(16);
    assert(limit.size() == 43'046'721);
    assert(limit.zero(0) == 0xffffu && limit.two(limit.full()) == 0xffffu);
    const int ones = limit.increment(0, 0xffffu);
    assert(ones == 21'523'360 && limit.one(ones) == 0xffffu);
    const int mixed = limit.encode(0x7fffu, 0x8000u);
    assert(mixed == ones + 14'348'907);
    assert(limit.one(mixed) == 0x7fffu && limit.two(mixed) == 0x8000u);
    assert(limit.decrement(mixed, 0x8000u) == ones);
    const int low = ones - 14'348'907;
    assert(limit.zero(low) == 0x8000u && limit.get(mixed, 15) == 2);
    assert(limit.set(mixed, 15, 0) == low && limit.flip(mixed) == low);
    assert(limit.add(low, 15, 2) == mixed && limit.add(mixed, 15, -2) == low);
    assert(limit.sum(mixed) == 17 && limit.count(mixed, 1) == 15);
    assert(limit.assign(ones, 0x8000u, 2) == mixed);
    assert(limit.assign(limit.full(), 0xffffu, 0) == 0);
    assert(limit.digit_min(mixed, ones) == ones && limit.digit_max(mixed, ones) == mixed);
    assert(limit.is_subset(ones, mixed) && !limit.is_subset(mixed, ones));
}
