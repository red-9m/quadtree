// Random mutations near the float limits with FE_OVERFLOW, FE_INVALID and FE_DIVBYZERO trapping.
// c++ -std=c++20 -O3 -g -I<header tree> trap-probe.cpp (sed T to double for the double run); gdb -batch -ex run -ex bt
#include <quadtree-index.h>
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace QuadTree;
struct Rng { std::uint64_t state = 1; std::uint64_t next() { std::uint64_t z = (state += 0x9e3779b97f4a7c15u); z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9u; z = (z ^ (z >> 27)) * 0x94d049bb133111ebu; return z ^ (z >> 31); } std::size_t below(std::size_t n) { return std::size_t(next() % n); } };
int main()
{
    using T = float;
    const T low = std::numeric_limits<T>::lowest(), high = std::numeric_limits<T>::max();
    const T tiny = std::numeric_limits<T>::denorm_min();
    std::vector<T> pool{low, high, T(0), T(1), T(-1), T(high / 2), T(low / 2), T(high / 4 * 3), T(low / 4 * 3), T(high / 3), T(low / 3),
        std::nextafter(high, T(0)), std::nextafter(low, T(0)), T(1) / T(3), tiny, -tiny};
    for (int seed = 0; seed < 50; ++seed)
    {
        auto t = Index<int, T, Checked>::create().value();
        Rng rng{std::uint64_t(seed)};
        auto pick = [&] { return pool[rng.below(pool.size())]; };
        std::vector<Index<int, T, Checked>::HandleType> live;
        for (int step = 0; step < 250; ++step)
        {
            const T a = pick(), b = pick(), c = pick(), d = pick();
            const Box<T> box{std::min(a, b), std::min(c, d), std::max(a, b), std::max(c, d)};
            const auto op = rng.below(4);
            feenableexcept(FE_OVERFLOW | FE_INVALID | FE_DIVBYZERO);
            if (live.empty() || op < 2) live.push_back(t.insert(box, step).handle);
            else if (op == 2) (void)t.update(live[rng.below(live.size())], box);
            else (void)t.shrink();
            fedisableexcept(FE_ALL_EXCEPT);
        }
    }
    std::puts("no trap");
}
