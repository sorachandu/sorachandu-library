#pragma once

#include <cassert>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace sora {

// N 桁の K 進数（K >= 2）を整数で表す。
// 状態は [0, size())、桁番号は最下位から [0, N)。
// N = 0 では状態は 0 のみ。更新は元の状態を変更せず、新しい状態を返す。
template<int K>
class RadixMask {
    static_assert(K >= 2);
    std::vector<std::int64_t> pw;

public:
    // 時間・空間 O(N)。N < 0 は std::invalid_argument、K^N が std::int64_t に収まらない場合は std::overflow_error。
    explicit RadixMask(int n) {
        if (n < 0) throw std::invalid_argument("RadixMask: negative digit count");
        constexpr auto limit = std::numeric_limits<std::int64_t>::max();
        if (n >= std::numeric_limits<std::int64_t>::digits)
            throw std::overflow_error("RadixMask: too many states");
        pw.reserve(n + 1);
        pw.push_back(1);
        for (int i = 0; i < n; ++i) {
            if (pw.back() > limit / K) throw std::overflow_error("RadixMask: too many states");
            pw.push_back(pw.back() * K);
        }
    }

    // 状態数 K^N を返す。O(1)。
    std::int64_t size() const { return pw.back(); }

    // 全桁が K - 1 の状態 size() - 1 を返す。O(1)。
    std::int64_t full() const { return size() - 1; }

    // 状態 s の桁 i の値を返す。O(1)。
    int get(std::int64_t s, int i) const {
        assert(0 <= s && s < size() && 0 <= i && i < static_cast<int>(pw.size()) - 1);
        return static_cast<int>((s / pw[i]) % K);
    }

    // 桁 i を x に置き換える。0 <= x < K。O(1)。
    std::int64_t set(std::int64_t s, int i, int x) const {
        assert(0 <= x && x < K);
        const int d = x - get(s, i);
        return s + d * pw[i];
    }

    // 桁 i に d を加える。加算後の桁の値は [0, K) に収まること。O(1)。
    std::int64_t add(std::int64_t s, int i, int d) const {
        assert(-get(s, i) <= d && d < K - get(s, i));
        return s + d * pw[i];
    }

    // 各桁の値 x を K - 1 - x に置き換える。O(1)。
    std::int64_t flip(std::int64_t s) const {
        assert(0 <= s && s < size());
        return full() - s;
    }
};

} // namespace sora
