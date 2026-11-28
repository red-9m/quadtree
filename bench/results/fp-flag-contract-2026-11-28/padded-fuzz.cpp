// Old vs new float padding (detail::padded): no FE_OVERFLOW, enclosure, and equal results outside the
// subnormal range. c++ -std=c++20 -O2|-O3 -I<header tree> padded-fuzz.cpp
#include <quadtree-index.h>
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>

template<typename T>
int run(const char* name)
{
    using QuadTree::detail::span;
    const T low = std::numeric_limits<T>::lowest(), high = std::numeric_limits<T>::max();
    std::mt19937_64 rng(42);
    using U = std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>;
    const auto random = [&]() -> T
    {
        const int kind = int(rng() % 5);
        if (kind == 4) { T v = std::numeric_limits<T>::denorm_min() * T(rng() % 4096); return rng() % 2 ? v : -v; }
        if (kind == 0) // Top two binades, either sign.
        {
            T v = std::ldexp(T(1) + T(rng() % 1000) / T(1000), std::numeric_limits<T>::max_exponent - 1 - int(rng() % 2));
            if (!std::isfinite(v)) v = high;
            return rng() % 2 ? v : -v;
        }
        if (kind == 1) // Within a few ulps of the limits.
        {
            T v = rng() % 2 ? high : low;
            for (int i = int(rng() % 6); i > 0; --i) v = std::nextafter(v, T(0));
            return v;
        }
        U bits = U(rng());
        T v;
        std::memcpy(&v, &bits, sizeof v);
        return std::isfinite(v) ? v : T(0);
    };
    long overflowOld = 0, differ = 0, bad = 0;
    for (long i = 0; i < 20'000'000; ++i)
    {
        T a = random(), b = random();
        if (b < a) std::swap(a, b);
        const T amount = span(a, b);
        std::feclearexcept(FE_ALL_EXCEPT);
        const T oldLo = std::max(low, static_cast<T>(a - amount)), oldHi = std::min(high, static_cast<T>(b + amount));
        if (std::fetestexcept(FE_OVERFLOW)) ++overflowOld;
        std::feclearexcept(FE_ALL_EXCEPT);
        auto box = QuadTree::detail::padded(QuadTree::Box<T>{a, a, b, b});
        const int raised = std::fetestexcept(FE_ALL_EXCEPT);
        if (raised & ~(FE_INEXACT | FE_UNDERFLOW)) { ++bad; if (bad < 5) std::printf("%s flags %x for %a %a\n", name, raised, double(a), double(b)); }
        const T m = std::numeric_limits<T>::min() * 4;
        const bool tinyCase = std::abs(a) < m || std::abs(b) < m || amount < m || std::abs(oldLo) < m || std::abs(oldHi) < m;
        if (box.minX != oldLo || box.maxX != oldHi)
        {
            if (tinyCase) ++differ;
            else { ++bad; if (bad < 5) std::printf("%s value %a %a: old %a %a new %a %a\n", name, double(a), double(b), double(oldLo), double(oldHi), double(box.minX), double(box.maxX)); }
        }
        if (!(box.minX <= a && b <= box.maxX)) { ++bad; }
    }
    // The tie case: lo one ulp above lowest, hi three ulps above it.
    const T lo = std::nextafter(low, T(0));
    T hi = lo;
    for (int i = 0; i < 3; ++i) hi = std::nextafter(hi, T(0));
    std::feclearexcept(FE_ALL_EXCEPT);
    const T oldTie = static_cast<T>(lo - span(lo, hi));
    const int oldTieFlags = std::fetestexcept(FE_ALL_EXCEPT);
    std::feclearexcept(FE_ALL_EXCEPT);
    const auto tie = QuadTree::detail::padded(QuadTree::Box<T>{lo, lo, hi, hi});
    const int tieFlags = std::fetestexcept(FE_ALL_EXCEPT);
    std::printf("%s: old overflowed %ld, differ (tiny only) %ld, bad %ld; tie old %a flags %x, new min %a flags %x\n", name, overflowOld,
        differ, bad, double(oldTie), oldTieFlags, double(tie.minX), tieFlags);
    return bad != 0;
}

int main() { return run<float>("float") | run<double>("double"); }
