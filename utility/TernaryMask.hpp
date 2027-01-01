#pragma once

#include <bit>
#include <cassert>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace sora {

// N 桁の 3 進数と桁番号の集合を相互変換する。状態 s, t は [0, size())、
// 桁番号 i は最下位から [0, N)。集合には下位 N ビットのみを使う。
// N = 0 では状態は 0 のみ。更新は元の状態を変更せず、新しい状態を返す。
class TernaryMask {
    static_assert(std::numeric_limits<int>::digits >= 31);

    // 各状態の 2 集合を 16 ビットずつ格納する。公開 API では 32 ビットで扱う。
    struct Masks {
        std::uint16_t one, two;
    };
    int n;
    std::vector<Masks> masks;
    std::vector<std::int32_t> weight;

    std::uint32_t universe() const { return static_cast<std::uint32_t>(weight.size() - 1); }
    std::uint32_t positive(int s) const { return one(s) | two(s); }

public:
    // N 桁（0 <= N <= 16）の表を構築する。時間・空間 O(3^N)。
    // N < 0 は std::invalid_argument、N > 16 は std::overflow_error。
    // 表は約 4 × 3^N + 4 × 2^N バイト。N = 16 で約 164.5 MiB。
    explicit TernaryMask(int n) : n(n) {
        if (n < 0) throw std::invalid_argument("TernaryMask: negative digit count");
        if (n > 16) throw std::overflow_error("TernaryMask: more than 16 digits");
        weight.resize(1u << n);
        int states = 1;
        for (int i = 0; i < n; ++i) {
            // 最高位のビット i を追加した集合の重みは 3^i だけ増える。
            for (int m = 0; m < (1 << i); ++m)
                weight[(1 << i) | m] = states + weight[m];
            states *= 3;
        }
        masks.resize(states);
        for (int s = 1; s < states; ++s) {
            const auto prev = masks[s / 3];
            masks[s] = {
                static_cast<std::uint16_t>((prev.one << 1) | (s % 3 == 1)),
                static_cast<std::uint16_t>((prev.two << 1) | (s % 3 == 2))
            };
        }
    }

    // 状態数 3^N を返す。O(1)。
    int size() const { return static_cast<int>(masks.size()); }

    // 全桁が 2 の状態 size() - 1 を返す。O(1)。
    int full() const { return size() - 1; }

    // 値が 0 の桁の集合を返す。上位の 0 も含む。O(1)。
    std::uint32_t zero(int s) const { return universe() ^ positive(s); }

    // 値が 1 の桁の集合を返す。O(1)。
    std::uint32_t one(int s) const {
        assert(0 <= s && s < size());
        return masks[s].one;
    }

    // 値が 2 の桁の集合を返す。O(1)。
    std::uint32_t two(int s) const {
        assert(0 <= s && s < size());
        return masks[s].two;
    }

    // 互いに素な集合 a, b の桁をそれぞれ 1, 2、残りを 0 とする状態を返す。O(1)。
    int encode(std::uint32_t a, std::uint32_t b) const {
        assert((a | b) <= universe() && !(a & b));
        return weight[a] + 2 * weight[b];
    }

    // 桁 i の値を返す。O(1)。
    int get(int s, int i) const {
        assert(0 <= i && i < n);
        return ((one(s) >> i) & 1u) + 2 * ((two(s) >> i) & 1u);
    }

    // 桁 i に d を加える。加算後の桁の値は [0, 3) に収まること。O(1)。
    int add(int s, int i, int d) const {
        assert(-get(s, i) <= d && d < 3 - get(s, i));
        return s + d * weight[1u << i];
    }

    // 桁 i を x に置き換える。0 <= x <= 2。O(1)。
    int set(int s, int i, int x) const {
        assert(0 <= x && x <= 2);
        return add(s, i, x - get(s, i));
    }

    // 各桁の値 x を 2 - x に置き換える。O(1)。
    int flip(int s) const {
        assert(0 <= s && s < size());
        return full() - s;
    }

    // 全桁の値の総和を返す。O(1)。
    int sum(int s) const { return std::popcount(one(s)) + 2 * std::popcount(two(s)); }

    // 値が x の桁数を返す。0 <= x <= 2。O(1)。
    int count(int s, int x) const {
        assert(0 <= x && x <= 2);
        return std::popcount(x == 0 ? zero(s) : x == 1 ? one(s) : two(s));
    }

    // mask の各桁に 1 を加える。値が 2 の桁を含まないこと。O(1)。
    int increment(int s, std::uint32_t mask) const {
        assert(mask <= universe() && !(two(s) & mask));
        return s + weight[mask];
    }

    // mask の各桁から 1 を引く。値が 0 の桁を含まないこと。O(1)。
    int decrement(int s, std::uint32_t mask) const {
        assert(mask <= universe() && !(zero(s) & mask));
        return s - weight[mask];
    }

    // mask の各桁を x に置き換える。0 <= x <= 2。O(1)。
    int assign(int s, std::uint32_t mask, int x) const {
        assert(mask <= universe() && 0 <= x && x <= 2);
        return encode((one(s) & ~mask) | (x == 1 ? mask : 0u),
                      (two(s) & ~mask) | (x == 2 ? mask : 0u));
    }

    // 桁ごとに s, t の小さい方を選ぶ。O(1)。
    int digit_min(int s, int t) const {
        // 1 以上、2 以上の各集合で共通部分を取ると、各桁の最小値を表せる。
        const auto high = two(s) & two(t);
        return encode((positive(s) & positive(t)) & ~high, high);
    }

    // 桁ごとに s, t の大きい方を選ぶ。O(1)。
    int digit_max(int s, int t) const {
        const auto high = two(s) | two(t);
        return encode((positive(s) | positive(t)) & ~high, high);
    }

    // 全桁で s の値が t の値以下なら true を返す。O(1)。
    bool is_subset(int s, int t) const {
        return !(positive(s) & ~positive(t)) && !(two(s) & ~two(t));
    }
};

} // namespace sora
