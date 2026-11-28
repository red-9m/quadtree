// detail::clampedMidpoint vs std::midpoint: bit-identical values, no flags beyond FE_INEXACT/FE_UNDERFLOW.
// c++ -std=c++20 -O2 [-stdlib=libc++] -I<header tree> midpoint-check.cpp
#include <quadtree-index.h>
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <numeric>
#include <random>
template<typename T> [[gnu::noinline]] T ref(T a, T b) { return std::midpoint(a, b); }
template<typename T> [[gnu::noinline]] T mine(T a, T b) { return QuadTree::detail::clampedMidpoint(a, b); }
template<typename T>
int run(const char* name)
{
    std::mt19937_64 rng(7);
    using U = std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>;
    const T M = std::numeric_limits<T>::max();
    auto random = [&]() -> T
    {
        switch (rng() % 4)
        {
        case 0: { T v = std::numeric_limits<T>::denorm_min() * T(rng() % 4096); return rng() % 2 ? v : -v; }
        case 1: { T v = M; for (int i = int(rng() % 8); i; --i) v = std::nextafter(v, T(0)); if (rng() % 3 == 0) v = v / 2; return rng() % 2 ? v : -v; }
        default: { U bits = U(rng()); T v; std::memcpy(&v, &bits, sizeof v); return std::isfinite(v) ? v : T(0); }
        }
    };
    long bad = 0, flagged = 0;
    for (long i = 0; i < 30'000'000; ++i)
    {
        const T a = random(), b = random();
        const T r = ref(a, b);
        std::feclearexcept(FE_ALL_EXCEPT);
        const T m = mine(a, b);
        const int f = std::fetestexcept(FE_ALL_EXCEPT);
        if (std::memcmp(&r, &m, sizeof r) != 0) { if (++bad < 5) std::printf("%s %a %a: std %a mine %a\n", name, double(a), double(b), double(r), double(m)); }
        if (f & ~(FE_INEXACT | FE_UNDERFLOW)) ++flagged;
    }
    std::printf("%s: mismatches %ld, forbidden flags %ld\n", name, bad, flagged);
    return bad || flagged;
}
int main() { return run<float>("float") | run<double>("double"); }
