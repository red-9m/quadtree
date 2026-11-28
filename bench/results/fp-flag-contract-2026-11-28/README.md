# Floating-point exception flags: queries, builds and mutations (2026-11-28)

**Contract** ([INDEX.md](../../../INDEX.md#types-and-creation)), for valid input:
- Queries and accessors raise no floating-point exception flag. One exception: a `Rect` query argument raises `FE_INEXACT` when an edge rounds.
- Builds, mutations and `shrink` may raise `FE_INEXACT`, and `FE_UNDERFLOW` once midpoints or spans reach the subnormal range. They never raise `FE_INVALID`, `FE_DIVBYZERO` or `FE_OVERFLOW`, so an application may trap those three.
- Invalid input is still rejected, but it may raise flags before the rejection.

Owner decision (2026-11-28): fix the mutation-path overflows and document this contract (option A). Keep `std::midpoint` under GCC (option b).

## Audit

`pairsRaiseNoFpFlags<T>` covered only `forEachPair`. The new query test below covers every query API. No query path needed a change: query paths only compare stored values, and their prefilters use integer or bit operations. [flag-probe.cpp](flag-probe.cpp) measures the remaining operations ([flags.txt](flags.txt), `db0c820` vs this change, GCC 16 and Clang 22):

| Case | `db0c820` | This change |
|---|---|---|
| Adaptive `insert`/`update` growing the extent to ±0.75·max | `FE_INEXACT FE_OVERFLOW` | `FE_INEXACT` |
| Mutations of subnormal geometry | `FE_INEXACT FE_UNDERFLOW` | same (allowed) |
| `query(Rect)` with a rounded edge | `FE_INEXACT` | same (documented) |
| `Box` queries, exact `Rect` queries | none | none |
| Invalid: NaN `Box`/`Rect`/root | `FE_INVALID` (compiler-dependent) | same (documented) |
| Invalid: `Rect` whose far edge overflows | `FE_INEXACT FE_OVERFLOW` | same (documented) |

## Defects and fixes

**1. Adaptive extent growth raised `FE_OVERFLOW` (every compiler).** `detail::padded` grows a new extent by half its span on each side. It computed `lo - amount` and clamped the result, so a valid insert or update whose union extent passes about ±max/2 rounded to infinity first. With `FE_OVERFLOW` trapping, the mutation dies with SIGFPE ([traps.txt](traps.txt)).

*Fix:* `lo = min(lo, max(lo/2 - amount/2, -max/2) * 2)`, mirrored for `hi`. No operation can overflow on any path.
- Halving normal values is exact, so the result is the old rounded `lo - amount`, saturated at the limit.
- [padded-fuzz.cpp](padded-fuzz.cpp) checks this on 20M random boxes per type (GCC and Clang, -O2 and -O3; [log](padded-fuzz.log)): no flag other than `FE_INEXACT`/`FE_UNDERFLOW`, and every box still enclosed. Results are bit-identical to the old code wherever no endpoint, span or result is below 4·min in magnitude.
- Below that, a rounded half can undercut; `min` keeps the box enclosed.
- One tie, padding [lowest+ulp, lowest+4ulp] by 1.5 ulp, rounded to −∞ before; it now saturates (`index-test` covers it).

**2. Under Clang, builds and mutations near the limits raised `FE_OVERFLOW` from `std::midpoint`.** libstdc++'s `std::midpoint` computes `(a + b) / 2` only in the branch where both operands are at most max/2. When the function is inlined, Clang 22 also evaluates that arm for huge operands and discards the result, but the flag stays raised. Clang assumes by default that floating-point operations have no side effects (`-ffp-exception-behavior=ignore`). [traps.txt](traps.txt) shows that, with `padded` fixed, Clang still traps in `makeKey` and GCC does not.

*Fix:* cell splits, quadrants and centers call `detail::midpoint`.
- **GCC** keeps `std::midpoint`. Its default `-ftrapping-math` keeps operations that may trap inside their branches, so GCC's code generation is unchanged.
- **Other compilers** use `detail::clampedMidpoint`: libstdc++'s branches with the near arm's operands clamped to ±max/2. The clamps change nothing where that arm is taken.
- It is bit-identical to `std::midpoint` in libstdc++ and libc++: 30M random pairs per type in [midpoint-check.cpp](midpoint-check.cpp) ([log](midpoint-check.log)), and an edge-value grid in `index-test` that runs on every compiler.

## Tests (`tests/index-test.cpp`)

- **`queriesRaiseNoFpFlags<T>`, all four types.** Every query API raises no flag:
  - APIs: `query` (Box; Rect with exact edges; filter; predicate; budget), `queryTo`, `forEachPair` (plain, predicate, Stop, budgets), `pairsTo`, `forEachPairInvolving` (small and large moved sets), `queryPartners` (rank bounds), cross-index `forEachPair`, `forEachPairSelected`, `forEachNode`, `forEachEntry`, accessors.
  - Each unordered and ordered, with prepared, query-only and local workspaces.
  - Scenes: 2, 4 and 40 flat entries, a 120-entry deep tree, and a 4200-entry tree, which reaches the radix rank order and the `int32` ordered common rows.
  - Scales: 100, max/8 and max for every type; for float/double also 1/3, 3·min and 64·denorm_min.
  - Extreme boxes; common and mixed filters; both boundaries; each again after mutations.
- **`mutationsRaiseOnlyRoundingFlags<T>`, all four types.** 250 random inserts (Box and Rect), updates, `setFilter`, removes, builds and `shrink`, in Adaptive, Snapshot-adaptive and Fixed(±max) indexes, default and deep (split 1) configurations.
  - Value pools: the limits, ±max/2, ±0.75·max, the top ulps, and subnormal/tiny values.
  - Flags must stay within `FE_INEXACT | FE_UNDERFLOW` (none for integers), and the extent must stay finite and enclose every entry. Includes the padding tie.
- **`clampedMidpointMatchesStd<T>`:** bit identity with `std::midpoint` over all pairs of 34 edge values.
- **Sensitivity** ([mutations.txt](mutations.txt)):
  - An FP operation injected into each of 19 query-path sites is reported by the query test, each time by the matching API.
  - Reverting `padded` gives 54 reports (GCC and Clang).
  - `std::midpoint` under Clang, or an unclamped near arm, gives 593 reports.
  - A value-changing midpoint gives 84 identity failures.
- **Runs:** `ci/portability.sh` passes locally for GCC Release/Debug, Clang Release/Debug, Clang with libc++, ASan+UBSan, STL debug and TSan. The full differential fuzz passes 20/20 with GCC and with Clang. The new tests add about 1.7 s to an unoptimized `index-test`.

## Code generation and performance

- **[codegen.txt](codegen.txt):** in the four-type benchmark TU (GCC 16, -O3), every `int32` and `int64` `Index` function and every `float`/`double` query and build function is instruction-identical to `db0c820`. Only `float`/`double` `insert` and `update`, and `double` `EntryStore::commit`, differ: the `padded` change.
- **Persistent A/B** of that difference ([persistent-ab.txt](persistent-ab.txt)): a dev run with `ab.sh` (not the release protocol). Setup: 2 process pairs with alternating order, `float`/`double`, `index` and `index-ordered`, all workloads, n = 10³–10⁵. The control is the `db0c820` release binary.
  - Work counters, pair counts and checksums are identical on all 690 rows.
  - Geometric means: `float` −1.0% (`index`) and −0.6% (`index-ordered`); `double` −0.8% and −0.3%.
  - Single rows move by up to ±13% in both directions, including `static` workloads that never call `update`, and with matching moves in the unchanged pairs phase. That is process placement, not code.
  - Candidate `quadtree-bench` SHA-256 `3000990e83a3ba8b0a0f9b13f32efddba46c00ef11e742bc47774c48be677ac1`, `.text` `c537748e3c11ba30f156f727d3e7b1deae1de159591df87f13ac4b820f09721f`.
- **Rejected:** `clampedMidpoint` for every compiler. Under GCC it shifted inlining across the TU, and float `reportPair` stopped inlining one `view()` call. A dev snapshot A/B ([rejected-ab.txt](rejected-ab.txt), 3 process pairs) gave geometric means within ±0.4%, but individual rows moved:
  - float unordered pairs: `pile` +6–9%, `mixed-size` 10⁵ +9.5%, `long-thin` 10³ −11%;
  - `outliers` n=100 builds: +15–20%.

  Moving the far arms out of line kept float/double queries identical but changed `int32` `canOrderCommon32`.
