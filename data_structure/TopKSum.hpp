#pragma once

#include <cstddef>
#include <functional>
#include <iterator>
#include <set>

namespace sora {

// 重複を含む N 個の値のうち、大きい順に min(K, N) 個の和を管理する。空間 O(N)。
// Compare は値の順序を定める。std::less<T> なら小さい順に選ぶ。
// Sum{} を 0 とし、途中の加減算も Sum の範囲に収まること。
template<typename T, typename Sum = long long, typename Compare = std::greater<T>>
class TopKSum {
private:
    std::size_t k_;
    Sum sum_{};
    std::multiset<T, Compare> top_, rest_;

    // top_ の末尾と rest_ の先頭が境界。ノードを移して再確保を避ける。
    void demote() {
        auto it = std::prev(top_.end());
        sum_ -= static_cast<Sum>(*it);
        rest_.insert(rest_.begin(), top_.extract(it));
    }

    void promote() {
        auto it = rest_.begin();
        sum_ += static_cast<Sum>(*it);
        top_.insert(top_.end(), rest_.extract(it));
    }

public:
    // 空の多重集合を作る。O(1)。
    explicit TopKSum(std::size_t k) : k_(k) {}

    std::size_t size() const { return top_.size() + rest_.size(); }
    std::size_t k() const { return k_; }

    // 上位 min(K, N) 個の和を返す。空集合または K = 0 なら 0。O(1)。
    Sum sum() const { return sum_; }

    // x を 1 個追加する。O(log N)。
    void insert(const T& x) {
        if (top_.size() == k_) {
            if (top_.empty() || !top_.key_comp()(x, *top_.rbegin())) {
                rest_.insert(x);
                return;
            }
            demote();
        }
        top_.insert(x);
        sum_ += static_cast<Sum>(x);
    }

    // x を 1 個削除する。見つからなければ何も変更せず false を返す。O(log N)。
    bool erase(const T& x) {
        if (top_.empty() || top_.key_comp()(*top_.rbegin(), x)) {
            auto it = rest_.find(x);
            if (it == rest_.end()) return false;
            rest_.erase(it);
        } else {
            auto it = top_.find(x);
            if (it == top_.end()) return false;
            sum_ -= static_cast<Sum>(*it);
            top_.erase(it);
            if (!rest_.empty()) promote();
        }
        return true;
    }

    // K を k に変更する。min(K, N) の変更前後の差の絶対値を D として償却 O(D)。D = 0 なら O(1)。
    void set_k(std::size_t k) {
        k_ = k;
        while (top_.size() > k_) demote();
        while (top_.size() < k_ && !rest_.empty()) promote();
    }
};

} // namespace sora
