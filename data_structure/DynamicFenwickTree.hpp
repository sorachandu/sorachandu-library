#pragma once

#include <bit>
#include <cassert>
#include <unordered_map>

namespace sora{

// 疎な整数座標での点加算・点代入・区間和・境界探索。T{}を零元とする加法可換群を使う。
// 更新した異なる座標数をKとすると、空間O(min(N, K log N))。
// Tのコピー・加減算がO(1)、ハッシュ操作が平均O(1)の場合の時間を示す。更新は償却計算量。
template<typename T>
class DynamicFenwickTree{
private:
    long long n_;
    std::unordered_map<long long,T> data_;

    // 未更新の節点は零とし、問い合わせでは挿入しない。
    T node(long long i) const {
        auto it=data_.find(i);
        return it==data_.end() ? T{} : it->second;
    }

public:
    // 長さnの零配列を構築する。n >= 0。時間・空間O(1)。
    explicit DynamicFenwickTree(long long n) : n_(n) {
        assert(n>=0);
    }

    // a[p]にxを加える。0 <= p < N。時間O(log N)。
    void add(long long p,T x){
        assert(0<=p and p<n_);
        for(long long i=p+1; ; ){
            data_[i]+=x;
            const long long step=i & -i;
            // Nがlong longの上限でも次の添字があふれないようにする。
            if(step>n_-i) break;
            i+=step;
        }
    }

    // a[p]を返す。sum(p,p+1)と等価。0 <= p < N。時間O(log N)。
    T get(long long p) const {
        assert(0<=p and p<n_);
        T result=node(p+1);
        const long long left=(p+1) & p;
        for(long long r=p; r>left; r-=r & -r) result=result-node(r);
        return result;
    }

    // a[p]をxに置き換える。0 <= p < N。時間O(log N)。
    void set(long long p,T x){
        assert(0<=p and p<n_);
        add(p,x-get(p));
    }

    // [0,r)の和を返す。0 <= r <= N。時間O(log N)。
    T sum(long long r) const {
        assert(0<=r and r<=n_);
        T res{};
        for(; r>0; r-=r & -r){
            res+=node(r);
        }
        return res;
    }

    // [l,r)の和を返す。0 <= l <= r <= N。時間O(log N)。
    T sum(long long l,long long r) const {
        assert(0<=l and l<=r and r<=n_);
        return sum(r)-sum(l);
    }

    // f(sum(l,r))がtrueとなる最大のrを返す。0 <= l <= N。
    // f(T{}) == true、fは同じ引数に同じ値を返し、区間を右へ伸ばすとtrueからfalseへ単調に変わること。
    // fの評価をO(1)として時間O(log N)。l == NならNを返す。
    template<class F>
    long long find_last(long long l,F f) const {
        assert(0<=l and l<=n_);
        assert(f(T{}));
        if(l==n_) return n_;
        const T base=sum(l);
        T prefix{};
        long long p=0;
        const auto start=std::bit_floor(static_cast<unsigned long long>(n_));
        for(long long step=static_cast<long long>(start); step>0; step/=2){
            if(step>n_-p) continue;
            const long long next=p+step;
            T candidate=prefix;
            candidate+=node(next);
            // lより手前は無条件に進み、述語には[l, next)の和だけを渡す。
            if(next<l || f(candidate-base)){
                p=next;
                prefix=candidate;
            }
        }
        return p;
    }

    // 関数ポインタをテンプレート引数で指定するfind_last。条件・計算量は上と同じ。
    template<bool (*f)(T)>
    long long find_last(long long l) const { return find_last(l,f); }

    // f(sum(l,r))がtrueとなる最小のlを返す。0 <= r <= N。
    // f(T{}) == true、fは同じ引数に同じ値を返し、区間を左へ伸ばすとtrueからfalseへ単調に変わること。
    // fの評価をO(1)として時間O(log N)。r == 0なら0を返す。
    template<class F>
    long long find_first(long long r,F f) const {
        assert(0<=r and r<=n_);
        assert(f(T{}));
        if(r==0) return 0;
        const T total=sum(r);
        if(f(total)) return 0;
        T prefix{};
        long long p=0;
        const auto start=std::bit_floor(static_cast<unsigned long long>(r));
        for(long long step=static_cast<long long>(start); step>0; step/=2){
            if(step>r-p) continue;
            const long long next=p+step;
            T candidate=prefix;
            candidate+=node(next);
            // 述語がfalseになる最後の左端を探す。rでは零元になるので必ずtrue。
            if(!f(total-candidate)){
                p=next;
                prefix=candidate;
            }
        }
        return p+1;
    }

    // 関数ポインタをテンプレート引数で指定するfind_first。条件・計算量は上と同じ。
    template<bool (*f)(T)>
    long long find_first(long long r) const { return find_first(r,f); }
};

} // namespace sora
