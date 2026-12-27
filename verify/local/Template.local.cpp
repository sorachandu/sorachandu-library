// 提出用の空の main を別名にすると、暗黙の return 0 が適用されない。
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main template_main
#include "../../template.cpp"
#undef main
#pragma GCC diagnostic pop

int main() {
    std::istringstream in("1 abc 2 3 4 5 6 7 8 9");
    std::ostringstream out;
    auto* old_in = std::cin.rdbuf(in.rdbuf());
    auto* old_out = std::cout.rdbuf(out.rdbuf());

    std::tuple<> empty;
    std::tuple<int, std::string, std::pair<int, int>> t;
    std::vector<std::tuple<int, int>> rows(2);
    std::array<int, 2> a;
    input();
    input(empty, t, rows, a);
    assert((t == std::tuple{1, std::string("abc"), pii{2, 3}}));
    output(empty, t, rows, a);
    output(std::tie(a[1], t), std::tuple{rows});
    output();
    YesNo(true);
    YesNo(false);

    std::stack<int> s;
    std::queue<int> q;
    minpq<int> pq;
    for (int x : {2, 1, 3}) {
        s.push(x);
        q.push(x);
        pq.push(x);
    }
    output(s, q, pq);
    assert(s.size() == 3 && q.size() == 3 && pq.size() == 3);
    output(std::numeric_limits<i128>::min());
    std::cin.rdbuf(old_in);
    std::cout.rdbuf(old_out);
    assert(out.str() == "{} {1,abc,{2,3}} [{4,5}, {6,7}] [8, 9]\n"
                        "{9,{1,abc,{2,3}}} {[{4,5}, {6,7}]}\n\n"
                        "Yes\nNo\n"
                        "[3, 1, 2] [2, 1, 3] [1, 2, 3]\n"
                        "-170141183460469231731687303715884105728\n");

    assert(ll_pow(0, 0) == 1 && ll_pow(-2, 63) == LLONG_MIN);
    assert(ll_sqrt(LLONG_MAX) == 3037000499LL);
    assert(ll_log(LLONG_MAX) == 63 && ll_log(8, 2) == 3 && ll_log(1) == 0);
    std::string keys = "ba";
    auto values = enumerate(keys);
    auto order = multiple_sort(std::less{}, keys, values);
    assert(keys == "ab" && order[0] == 1 && values[0] == std::make_pair(1, 'a'));
}
