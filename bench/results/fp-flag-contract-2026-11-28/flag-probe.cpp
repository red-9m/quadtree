// Flags raised by builds, mutations and queries on extreme and invalid input.
// c++ -std=c++20 -O2 -I<header tree> flag-probe.cpp
#include <quadtree-index.h>
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace QuadTree;

static std::string names(int f)
{
    std::string s;
    if (f & FE_INEXACT) s += "INEXACT ";
    if (f & FE_UNDERFLOW) s += "UNDERFLOW ";
    if (f & FE_OVERFLOW) s += "OVERFLOW ";
    if (f & FE_INVALID) s += "INVALID ";
    if (f & FE_DIVBYZERO) s += "DIVBYZERO ";
    return s.empty() ? "-" : s;
}

template<typename F>
static void op(const char* t, const char* name, F&& f)
{
    std::feclearexcept(FE_ALL_EXCEPT);
    const int st = f();
    const int r = std::fetestexcept(FE_ALL_EXCEPT);
    std::printf("%-7s %-58s status=%d  %s\n", t, name, st, names(r).c_str());
}

template<typename T>
void run(const char* t)
{
    using I = Index<int, T, Checked>;
    const T M = std::numeric_limits<T>::max(), D = std::numeric_limits<T>::denorm_min();
    const T nan = std::numeric_limits<T>::quiet_NaN(), inf = std::numeric_limits<T>::infinity();
    const T big = M / T(4) * T(3);
    const auto visit1 = [](const auto&) noexcept { return Continue; };
    {
        auto i = I::create().value();
        (void)i.insert(Box<T>{-big, -big, -big, -big}, 0);
        op(t, "adaptive insert grows extent to +-0.75max", [&] { return int(i.insert(Box<T>{big, big, big, big}, 1).status); });
        op(t, "adaptive insert inside extent", [&] { return int(i.insert(Box<T>{T(1), T(1), T(2), T(2)}, 2).status); });
    }
    {
        auto i = I::create().value();
        const auto h = i.insert(Box<T>{T(0), T(0), T(1), T(1)}, 0).handle;
        (void)i.insert(Box<T>{-big, -big, -big, -big}, 1);
        op(t, "adaptive update grows extent to +-0.75max", [&] { return int(i.update(h, Box<T>{big, big, big, big})); });
    }
    {
        auto i = I::create().value();
        (void)i.insert(Box<T>{D, D, D, D}, 0);
        op(t, "adaptive insert subnormal growth", [&] { return int(i.insert(Box<T>{D * 3, D * 5, D * 7, D * 7}, 1).status); });
        std::vector<BuildEntry<int, T>> in;
        for (int k = 0; k < 50; ++k) in.push_back({Box<T>{D * T(k), D * T(k % 7), D * T(k + 1), D * T(k % 7 + 3)}, k});
        op(t, "build subnormal scene", [&] { return int(i.build(in)); });
    }
    {
        auto i = I::create().value();
        std::vector<BuildEntry<int, T>> in;
        for (int k = 0; k < 50; ++k) in.push_back({Box<T>{T(k), T(k % 7), T(k + 1), T(k % 7 + 3)}, k});
        op(t, "build integral-valued scene", [&] { return int(i.build(in)); });
        op(t, "query(Rect) exact", [&] { return int(i.query(Rect<T>{T(1), T(2), T(3), T(4)}, visit1).status); });
        op(t, "query(Rect) rounded edge", [&] { return int(i.query(Rect<T>{T(1) / T(3), T(2), T(1) / T(7), T(4)}, visit1).status); });
        op(t, "query(Rect) overflowing edge (invalid)", [&] { return int(i.query(Rect<T>{M, T(0), M, T(1)}, visit1).status); });
        op(t, "query(Rect) w rounds to 0 (invalid)", [&] { return int(i.query(Rect<T>{M, T(0), T(1), T(1)}, visit1).status); });
        op(t, "query(Box) NaN (invalid)", [&] { return int(i.query(Box<T>{nan, T(0), T(1), T(1)}, visit1).status); });
        op(t, "query(Box) inf (invalid)", [&] { return int(i.query(Box<T>{-inf, T(0), T(1), T(1)}, visit1).status); });
        op(t, "query(Rect) NaN (invalid)", [&] { return int(i.query(Rect<T>{T(0), T(0), nan, T(1)}, visit1).status); });
        op(t, "insert(Box) NaN (invalid)", [&] { return int(i.insert(Box<T>{nan, T(0), T(1), T(1)}, 9).status); });
        op(t, "insert(Box) inf (invalid)", [&] { return int(i.insert(Box<T>{T(0), T(0), inf, T(1)}, 9).status); });
        op(t, "insert(Rect) overflowing edge (invalid)", [&] { return int(i.insert(Rect<T>{M, T(0), M, T(1)}, 9).status); });
        op(t, "insert(Rect) NaN (invalid)", [&] { return int(i.insert(Rect<T>{T(0), nan, T(1), T(1)}, 9).status); });
        std::vector<BuildEntry<int, T>> bad = in;
        bad[3].rect.maxY = nan;
        op(t, "build with NaN entry (invalid)", [&] { return int(i.build(bad)); });
        bad[3].rect.maxY = inf;
        op(t, "build with inf entry (invalid)", [&] { return int(i.build(bad)); });
    }
    {
        op(t, "create Fixed root NaN (invalid)", [&] { return int(I::create({.extent = Extent::Fixed, .root = Box<T>{nan, T(0), T(1), T(1)}}).status); });
        op(t, "create Fixed root +-max", [&] { return int(I::create({.extent = Extent::Fixed, .root = Box<T>{-M, -M, M, M}}).status); });
    }
}

int main()
{
    run<float>("float");
    run<double>("double");
}
