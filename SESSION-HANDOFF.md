# Handoff: all four coordinate types accepted on `0ccf9e7` (runtime `878ac5b`) under the huge-page policy

## Status

- **Release (2026-11-29):** `int32`, `int64`, `float` and `double` are performance-accepted on candidate `0ccf9e7`, whose code equals runtime `878ac5b` ([validation](bench/results/release-0ccf9e7-2026-11-29/README.md), [08 result](docs/plan/08-final-acceptance-result.md#recheck-on-0ccf9e7-huge-page-policy)).
  - Every hard gate passes for every type, with no exception and no open row. Three snapshot rows passed after the rule's repeats.
  - **First run under page policy A** (owner decision, 2026-11-29): every benchmark process runs with `GLIBC_TUNABLES=glibc.malloc.hugetlb=1`. This is the new baseline; earlier runs are comparable for information only.
  - **Why:** the [G8b process-bias diagnostic](bench/results/g8b-process-bias-2026-11-29/README.md) showed that n=10⁵ timings depend on transparent huge-page coverage, which grows with process age. Short repeats and long matrices measured different things.
  - **Soft diagnostic:** on 4 KiB pages, G8b `mixed-size` is 3.84–4.11 for the four types, at the 4× limit. INDEX.md says so.
- **Previous release:** `db0c820` (2026-11-28), with `int32` accepted by owner decision on one open G8b row ([validation](bench/results/release-db0c820-2026-11-28/README.md)). The diagnostic explains that row.
- **Defect history:** `ce92ef5` passed its own validation. Its ordered `double` path then turned out to raise `FE_OVERFLOW`/`FE_INEXACT` on valid input, and to fault with SIGFPE when trapping is enabled ([fix evidence](bench/results/double-ordered-fp-flags-2026-11-28/README.md)). `db0c820` uses exception-free integer order keys, and `pairsRaiseNoFpFlags<T>` guards against a regression.
- **Floating-point flag contract (`878ac5b`, 2026-11-28; released with `0ccf9e7`):** [INDEX.md](INDEX.md#types-and-creation) now documents which floating-point flags each operation may raise, on valid input. [Evidence](bench/results/fp-flag-contract-2026-11-28/README.md).
  - **Contract:** queries raise none, except `FE_INEXACT` when a `Rect` query edge rounds. Builds, mutations and `shrink` raise at most `FE_INEXACT` and `FE_UNDERFLOW`. Invalid input may raise flags before it is rejected.
  - **Owner decisions:** fix the overflows and document this contract (option A); keep `std::midpoint` under GCC (option b).
  - **Runtime fixes:**
    - `detail::padded` raised `FE_OVERFLOW` on adaptive growth near the limits, with every compiler. It now works in halves.
    - Clang evaluated the `(a + b) / 2` arm of an inlined `std::midpoint` for huge operands. Non-GCC compilers now use `detail::clampedMidpoint`, which is bit-identical to `std::midpoint`.
  - **Queries** needed no change.
  - **GCC bench code:** identical to `db0c820` except `float`/`double` `insert`/`update`. A persistent dev A/B showed identical work and geometric means of −0.3% to −1.0%.
  - **Status:** release-validated on `0ccf9e7` (2026-11-29). [Portability #31](https://github.com/red-9m/quadtree/actions/runs/46187342347) passes 9/9 on that SHA.
- **Not pushed (local `quadtree-index` is 5 commits ahead of `origin/quadtree-index` = `3aa599c`):** the diagnostic (`4a0b889`), the rule (`b6adaf6`), the validation (`b7070e8`), the docs (`0009329`) and this handoff. **Push only with owner approval.**
  - After a push, Portability CI runs on the new head. The code is unchanged since `0ccf9e7`, so it should pass 9/9; check it with the REST API below.
- **Next step:** ask the owner to approve the push. No release work is pending; everything else is optional or needs an owner decision.

## Session 2026-11-29 (summary)

1. **G8b bias diagnosed** ([evidence](bench/results/g8b-process-bias-2026-11-29/README.md)). Not code, not round count, not glibc's mmap threshold: transparent huge-page coverage. With huge pages pinned on, `int32 mixed-size` n=10⁵ `index` is 765–772 ns in every process shape; pinned off, 925–929 ns.
2. **Owner chose option A:** every timing process runs with `GLIBC_TUNABLES=glibc.malloc.hugetlb=1`, plus a 4 KiB-page G8b soft diagnostic per type.
3. **New baseline and release validation** on `0ccf9e7` under that policy: all hard gates pass for all four types (see Status).
4. **Docs updated:** INDEX.md (performance scope, permalinks to `b7070e8`), README.md, plans 08/09 results.

## Repo and branches

- Work in `/home/dima/src/quadtree.git`, branch `quadtree-index`. Leave untracked `build-review/` alone.
- `0ccf9e7` (code = `878ac5b`) is the release-validated runtime. Commits after it change only results and docs.
- **`bench/results` cleanup (owner decision, 2026-11-28):** the tree keeps only the evidence behind the current code:
  - `release-0ccf9e7-2026-11-29` (current acceptance)
  - `release-db0c820-2026-11-28`
  - `float-common-pairs-2026-11-27`
  - `double-ordered-fp-flags-2026-11-28`
  - `fp-flag-contract-2026-11-28`
  - `g8b-process-bias-2026-11-29` (the page-policy diagnostic, added after the cleanup)
  - `g2-two-scatter-repeatability-2026-11-21/quiet-start.py` (the release `run.sh` scripts load it)

  The other 108 result directories are at [`0ccf9e7`](https://github.com/red-9m/quadtree/tree/0ccf9e7ee224487de96bddcce080c06825c3ba4e/bench/results). All 82 doc links to them are permalinks to that commit. New result directories go into `bench/results` as before.
- **Push only with owner approval.**
- Remote branches:

| Branch | Head | Notes |
|---|---|---|
| `origin/quadtree-index` | `3aa599c` | Includes `ce92ef5`, `db0c820`, `878ac5b`/`0ccf9e7` and the results cleanup. Portability passes on each pushed head (#24–#31). The 2026-11-29 commits are local only. |
| `origin/validate/double-fp-flags` | `db0c820` | CI branch ([#27](https://github.com/red-9m/quadtree/actions/runs/46138155025), 9/9). Delete with owner approval. |
| `origin/validate/float-common-pairs` | `ce92ef5` | CI branch ([#24](https://github.com/red-9m/quadtree/actions/runs/46095847492), 9/9). Delete with owner approval. |
| `origin/validate/int32-ordered-common` | `c13e498` | Old CI branch. Delete with owner approval. |
| `origin/promote/quadtree-index` | `2c31609` | Stale, from the 2026-11-21 promotion. |
| `origin/main` | `f4390e5` | Not merged; owner decision. |

- **Tools:**
  - `gh` is not installed. Read CI through the public REST API: `curl -s 'https://api.github.com/repos/red-9m/quadtree/actions/runs?head_sha=<full sha>'`. The full SHA is required.
  - `collect-ci.py` in a release directory writes `ci.json`.
  - Pushes use SSH (`git@github.com:red-9m/quadtree.git`).
- **Dev helpers (not committed) in `~/.cache/qt-dev/`:**
  - `ab.sh`: quick A/B timing on CPU 6. It does not set the page policy; export `GLIBC_TUNABLES=glibc.malloc.hugetlb=1` before calling it.
  - `g8b/`: logs of the page-policy diagnostic; `g8b/db0c` is a copy of the `db0c820` release binary.
  - `cmp.py`: A/B summary with phase medians.
  - `exp.sh SRC TAG`: compiles the bench TU against a header tree and diffs the `int32`/`int64` `Index` symbol sizes against `ctl`.
  - `qdiff.py A.o B.o`: normalized `objdump` diff of every `Index` function per type, flagging query-path functions. Use it with `exp.sh` objects; `exp-obj/db0c.o` is the `db0c820` baseline.
  - `pcmp.py DIR`: persistent-model A/B summary for `ab.sh` output, the counterpart of `cmp.py`.
  - `bin/`: release binaries (`base`/`c13e` = `c13e498`, `ce92`/`prev` = `ce92ef5`, `db0c`/`next` = `db0c820`). Dev builds: `fpfx` = `878ac5b`, `fpfu` = the rejected universal-`clampedMidpoint` variant. The `0ccf9e7` release binary is in its archive workspace (Provenance); it is not copied into `bin/`.

## What `ce92ef5` + `db0c820` changed

- **Builds:** bulk `float`/`double` builds record the common-filter-bit proof, as `int64` already did. `insert`/`setFilter` clear it.
- **Unordered pairs:** the `CommonBitPairs` kernel (`commonRow`) with the exact packed overlap test (`kernelOverlap`).
- **Ordered pairs:** `orderedCommonFloat` threads nodes into build-box scratch and keeps 24-byte rank-ordinal records in build-key scratch.
  - `float` lanes are exact.
  - `double` lanes are integer order keys (`orderedLanes`: high word of the sortable image, bit operations only). Every hit is rechecked exactly with `packedCrossItemOverlap`.
  - Thread nodes keep exact `double` bounds, so work counters equal the general walk's.
- **`int32` isolation:** `orderedCommon` is `noinline`. With it, every `int32` `Index` function in the bench object is instruction-identical to `c13e498` plus that attribute.
- **Tests:**
  - `pairPrefixes<T>` (`int64`/`float`/`double`).
  - `floatCommonPairs<T>`: contact, ulp gaps, signed zeros, subnormals, extremes, all rounding modes.
  - `pairsRaiseNoFpFlags<T>`.
  - The fuzzer shares filter bit 8 on seeds with seed mod 7 = 3.
- **Evidence:**
  - [candidate](bench/results/float-common-pairs-2026-11-27/README.md)
  - [`double` fix](bench/results/double-ordered-fp-flags-2026-11-28/README.md)
  - [`ce92ef5` validation](https://github.com/red-9m/quadtree/blob/0ccf9e7ee224487de96bddcce080c06825c3ba4e/bench/results/release-ce92ef5-2026-11-28/README.md) (superseded)
  - [`db0c820` validation](bench/results/release-db0c820-2026-11-28/README.md)

## Further tasks (owner decisions)

1. **Merge `quadtree-index` into `main`.** Do not merge or push other branches without approval.
2. **Branch cleanup:** delete the three `validate/*` branches and the stale `promote/quadtree-index`.

## Pending investigations

Ranked by value for the next release validation.

1. **G8b `mixed-size` on 4 KiB pages.** Resolved method issue: the repeat bias was huge-page coverage, and policy A now pins it ([diagnostic](bench/results/g8b-process-bias-2026-11-29/README.md)). Remaining code question: on 4 KiB pages the n=10⁵ `small-single/moved` step is ~925 ns vs ~770 ns with huge pages (G8b 3.84–4.11, limit 4), so hosts without THP have no margin. The step is TLB-bound; every engine slows at n=10⁵ without huge pages. A smaller or more local moved-step working set would restore a margin. Each release run publishes this as `<type>-g8b-4k`.
   - Snapshot repeats likely had the same bias before policy A (unverified, now moot).
2. **Build after an ordered fast-path query is slower.**
   - **Symptom:** in the candidate runs, `index-ordered` prepare (the build) rose 0.3–1.9 ms at 10⁵ for `float`/`double` (for example, `double split-line` 12.5 → 13.9 ms). `index` prepare and the pair phase did not rise.
   - **Suspect:** `orderedCommon*` writes thread nodes and records into the build scratch (`mBuildBoxes`, `mTemp`), and the next build pays for the dirty lines.
   - **Next:** check with `perf stat` (cache misses) on a build-only vs build-after-query loop. A fix would also widen float/double G9 margins.
3. **Fuzz does not catch a stale common-filter proof.**
   - **Symptom:** a mutation that never clears the proof on `setFilter` fails `index-test` (10,745 failures) but not the fuzzer. Inserts clear the proof soon after a dropped bit.
   - **Fix idea:** in shared-filter seeds, run a pair check right after a `setFilter` that drops the bit, before any insert.
4. **Bench TU code-generation coupling.**
   - **Symptom:** any header change shifts GCC inlining for every coordinate type in the single four-type bench TU. In one session, `int32` ordered n=100 moved 5–11% and `int64` unordered moved 1–7%, with no source change to those paths.
   - **Second case:** a larger `float`/`double` midpoint in the build and mutation paths made float `reportPair` stop inlining one `view()` call. Float `pile` and `mixed-size` 10⁵ unordered pairs moved +6–10%. Moving the far arms out of line changed `int32` `canOrderCommon32` instead ([codegen](bench/results/fp-flag-contract-2026-11-28/codegen.txt)).
   - **Options:** commit an `int32`/`int64` normalized-`objdump` identity check (as `exp.sh` did by hand), or use `noinline` boundaries for other per-type kernels. Per-type bench TUs would change the benchmark itself and need a new baseline.

5. **Quiet validation of invalid input (optional).**
   - **Current behavior:** NaN input raises `FE_INVALID` before `InvalidGeometry` is returned, depending on the compiler. The sources are signaling comparisons in `detail::isFinite`/`canonicalize`/`toBox` and SSE `cmple` in `validBox`.
   - A `Rect` whose far edge overflows raises `FE_OVERFLOW`. INDEX.md documents both.
   - **Fix idea:** quiet or bit-level finiteness tests (`cmpord`, exponent masks). An overflow-free `Rect` precheck needs care with ties.
   - This touches the build validation hot path, so measure it.

## Improvements (optional, measure first)

1. **Thinnest margins on `0ccf9e7` (huge-page policy):**
   - `int32` G2 `split-line-translated` 10⁵: 1.939 [1.884–1.995]. G2 `split-line*` 10⁵ is tighter under huge pages for every type, because `grid` gains more than `index` (for example, `double split-line-translated` 1.755 → 1.911 pooled; `grid` 7.39 → 6.47 ms).
   - `int32` G2 `uniform` 10³: 3.830 [3.719–3.944].
   - `double`/`int64` G2 `split-line-translated` 10⁵: matrix-inconclusive, pooled 1.911 [1.870–1.954] and 1.874 [1.830–1.919].
   - `int32` G1 `uniform` n=4: pooled 1.900 [1.858–1.943].
   - G9 `double split-line` 10⁵: 3.654 [3.546–3.766].
2. **`int64` unordered regression from inlining shifts** (1–7% at 10²–10⁴ vs `c13e498`, ungated): try isolating `commonRow`/`selfPairs` for `int64` the way `orderedCommon` was isolated.
3. **`pile` hit path in `commonRow`:** `float`/`double` unordered `pile` is 19–28% slower than at `c13e498` (as `int64` already was), from one out-of-line `reportPair` per hit.
   - **Rejected:** a `flatten` variant and an always-inline row report. They cut `pile` 25–34%, but cost 2–5% on gated rows, and one made `float mixed-size` 10⁵ unstable ([variants](bench/results/float-common-pairs-2026-11-27/variants/)).
   - **Ideas:** batch hits per row, then report.
4. **`double` prefilter precision:** order keys keep 20 mantissa bits (float keeps 23). Dense `double` scenes far from the origin get more exact rechecks. Worth it only if a scene shows recheck cost.
5. **Out of scope unless requested:** MSVC is deferred ([06](docs/plan/06-portability-result.md)), and so is the [legacy safety patch](docs/plan/legacy-safety.md).

## Timing-run lessons

- **Template:** use `run.sh`/`matrices.sh` in the latest release directory (`release-0ccf9e7-2026-11-29`). It exports `GLIBC_TUNABLES=glibc.malloc.hugetlb=1`, records THP settings, samples `AnonHugePages` to `thp.csv`, and runs the `<type>-g8b-4k` soft diagnostic. CPU 6 with sibling 7 idle, EPP and platform profile `performance` (restored afterwards), HPET, and quiet starts (≤ 40 °C, ≤ 5% busy). `run.sh` asserts `hpet`; after a reboot the clock source came up as `hpet`, while earlier dev runs were on `tsc`.
- **Rules first:** commit the decision rule before any stage runs. Publish original verdicts and repeats separately. An aborted stage becomes `*-aborted` and is rerun from scratch; host shutdowns killed one run in each of the last two sessions.
- **Long runs:** start with `setsid nohup …` and poll with sleeps of 5 minutes or less, one tool call at a time (parallel sleeping calls ran concurrently).
- **Page policy:** run every timing process, dev A/Bs included, with `GLIBC_TUNABLES=glibc.malloc.hugetlb=1`; otherwise n ≥ 10⁴ rows depend on process age. `thp-off.py` (in the release directory) runs a process on 4 KiB pages. THP sysfs is root-only here (no passwordless `sudo`), so use these per-process controls. Check a process with `grep THP_enabled /proc/PID/status` and `AnonHugePages` in `/proc/PID/smaps_rollup`.
- **Page policy and G2:** under huge pages `grid` gains more than `index` at 10⁵, so G2 `split-line*` 10⁵ margins are thinner than in pre-2026-11-29 runs. Do not compare absolute values across the policy change.
- **A/B comparisons:**
  - Use equal-length binary and output paths (`base`/`cand`). Path length shifts tiny-row timing.
  - Never build while a timing run is active.
- **Code generation:** check `int32` against the accepted runtime after any header change, using `nm -S` sizes and normalized `objdump` of `Index<…, int, …>`, ignoring call/jump targets.
- **G9 fast paths** (`orderedCommon`, `orderedCommonFloat`, `orderedSelf`): keep ordered prefixes, Stop/counters, fallback and zero warm allocations.
- **No FP side effects in queries:** use integer or bit operations, never conversions, in prefilters.
- **No overflowing FP operation on any path in builds or mutations:**
  - Clang evaluates both arms of floating-point branches and selections, so a guard that only selects the result does not help; GCC's default `-ftrapping-math` keeps the arms apart.
  - `mutationsRaiseOnlyRoundingFlags<T>` catches regressions in a Clang Release build.
- **Tool polling:** identical or rapidly issued sleep calls ran concurrently, and one returned a cached result. Poll with one condition loop per call (`while [ ! -f done ] && elapsed < 260 s; do sleep 10; done`), and print timestamps to confirm. Keep the loop limit plus one sleep below the 300 s tool timeout; a 285 s limit with 20 s sleeps timed out. A `grep` for a finished `run-order.csv` line must require a digit at the end (`,[0-9]\+$`), or it matches the unfinished line.
- **Backgrounding:** in `a && b &`, the whole chain goes to the background and dies with the tool shell. Run setup in the foreground, then `setsid nohup` only the long command.
- **Self-check:** before publishing a summary, check each claim about the control against the per-process gate lines. A README once overstated the control's inconclusive rows.

## Provenance

| Runtime | Release `quadtree-bench` SHA-256 |
|---|---|
| `c13e498` | `f7d8968a68ac97be29a7d28626dfaa9874069c2d66c6392c9f0a31cceaf7394c` |
| `ce92ef5` | `f1d1694a2e13a9cb36140418363ad647eaa6aa831bebdc1bc9fd16e1afc2fba2` |
| `db0c820` | `e015f86dac364ae1e658ec3f7698013212b69c293d4fac0f28f8b672a41f6337` |
| `0ccf9e7` (= `878ac5b`) | `3000990e83a3ba8b0a0f9b13f32efddba46c00ef11e742bc47774c48be677ac1` |

- **`0ccf9e7` hashes:** benchmark `.text` `c537748e3c11ba30f156f727d3e7b1deae1de159591df87f13ac4b820f09721f`; runtime header `31bcfa02a52489c9cf4174ca9e41ef58efed6ab166a6269d2e4630c879ffabd5`; `quadtree-index-fuzz` `16033e7202433d95df518ddaac92da92e549eceea39fa797951a3c6c86cbbd5f`.
- **`db0c820` hashes:** benchmark `.text` `257d26283bbcc1441058f4186507b5f28d3d70c00581ecfd17f8a61bdb1282ab`; runtime header `81b2795b7b333e87fb9977d5fa4bda66f42e93198a2053280209984625b2d605`; `quadtree-index-fuzz` `488f2cd758586490a48c409965e1075c9275a70e7929d56ea3f0ea0bf5bd4b0b`; Box2D v3.2.0 archive `ffec747b27a2267016f8d0240d658c82d187fb2271fa0f69fcbe53fbc067180d`.
- **`ce92ef5` hashes:** benchmark `.text` `f4905252e1cc1ca1331b19b729a0266beeced286ca7e0ab2adf6bddbaae9a5be`; runtime header `8c653e4f5ed61a1154f7c34a0e09a8da7665cc04782f61d92dc468fcdb7e2217`.
- **Verified builds:** clean archive builds are in `~/.cache/quadtree-release-0ccf9e7.m7hm`, `~/.cache/quadtree-release-db0c820.G9F0` and `~/.cache/quadtree-release-ce92ef5.oEvT` (paths in `~/.cache/quadtree-release-*.current`), plus `c13e498` in `~/.cache/quadtree-release-c13e498.OIHE`.
