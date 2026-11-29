# Pre-specified rule: `0ccf9e7` four-type release validation under a pinned page policy (written before any stage ran)

**Purpose:**
1. **New baseline under page policy A** (owner decision, 2026-11-29). The [G8b process-bias diagnostic](../g8b-process-bias-2026-11-29/README.md) found that n=10⁵ timings depend on how much of the heap is backed by transparent huge pages, and that this coverage grows with process age. Repeats and matrices therefore measured different things. From this run on, every benchmark process requests huge pages from the start.
2. **Release validation of the `878ac5b` runtime** ([floating-point flag contract](../fp-flag-contract-2026-11-28/README.md)). `db0c820` is the last release-validated runtime.

**Candidate:** `0ccf9e7ee224487de96bddcce080c06825c3ba4e`. Its `src`, `bench`, `tests`, CMake and CI files are identical to `878ac5b`; it differs only in the session handoff. [Portability #31](https://github.com/red-9m/quadtree/actions/runs/46187342347) ran on this exact SHA. Benchmark `.text` `c537748e…` ([text.sha256](text.sha256)), runtime header `31bcfa02…`. Clean `git archive` Release build, GCC 16.2.1, CMake 4.4.2, `QUADTREE_BENCH_NATIVE=OFF`, Box2D v3.2.0 archive SHA-256 `ffec747b…` as pinned in `bench/CMakeLists.txt` ([build.txt](build.txt)). Every invocation rechecks both hashes.

**Page policy (new):**
- Every benchmark process (calibration, matrices, repeats) runs with `GLIBC_TUNABLES=glibc.malloc.hugetlb=1`, so malloc applies `MADV_HUGEPAGE`. [run.sh](run.sh) exports it, checks that the loader accepts it, and requires THP `enabled` to be `always` or `madvise`.
- `environment.txt` records the tunable, the glibc version and the THP and khugepaged sysfs settings. `thp.csv` samples `AnonHugePages`, `Rss` and `THP_enabled` of the running benchmark every 5 s.
- Limits, fixtures, adapters, process errors, engines and arguments are unchanged. Values are not compared with `db0c820` or earlier runs for any verdict, because those ran under the default page policy. Such comparisons are published as information only.

**Stage order** ([matrices.sh](matrices.sh), [run.sh](run.sh), as in [release-db0c820](../release-db0c820-2026-11-28/resolution-rule.md) except for the page policy and stage 6). Arguments are the manifest defaults (5 rounds, seed 1, default caps), engines as in prior release runs:

1. `calib-a`, `calib-b`: two identical `int32` snapshot processes, compared with `--diff`. Target ≥ 95% `same`. Below that, timing verdicts are published but timing sign-off is withheld for every type.
2. 5-round snapshot matrices: `int32`, `float`, `double`, `int64`.
3. Snapshot repeats (below), per type.
4. 64-step persistent matrices: `int32`, `float`, `double`, `int64`.
5. Persistent repeats (below), per type, only if needed.
6. **Soft diagnostic (new):** `<type>-g8b-4k`, one 45-round process per type with every G8b row (`--persistent-sizes=1000,100000 --workloads=small-single --modes=moved`, all four persistent scenes), with transparent huge pages disabled ([thp-off.py](thp-off.py), `PR_SET_THP_DISABLE`, tunable unset). Published in `g8b-4k.csv`, **no verdict**, and it never changes a matrix or repeat verdict.

**Repeat rules** (unchanged). Every hard row `inconclusive` in its matrix is rerun in exactly two separate 45-round processes (`<type>-resolve`/`-resolve-2` for snapshot, `<type>-presolve`/`-presolve-2` for persistent) with identical arguments, selected by scene and size (G1 via `--small-sizes`; a G4 row adds `split-line`; G8b adds n=1000). The final verdict is the pooled interval over the two processes: geometric-mean ratio, half-width sqrt(h₁² + h₂²)/2 of the log half-widths. Pass if inside the limit, fail if entirely outside, otherwise **inconclusive, and the row stays open**. No further repeats.

**What does not change:**
- Rows that pass or fail in a matrix keep that verdict; failures are never rerun. Rows a repeat process measures but the rule did not select are published, not used.
- Original matrix verdicts and repeat verdicts are published separately.
- An aborted or killed stage is kept as `<stage>-aborted`, is not evidence, and is rerun from scratch with the same arguments.
- A nonzero benchmark exit (cross-check failure, `MISMATCH`, `NONDETERMINISTIC`, `UNORDERED`) stops the run and blocks release.

**Exceptions:** `int32` only, as in the 08 brief: G1 `uniform`/`clustered` 0–4 entries with upper bound ≤ 3.5× brute, and G2 `split-line-translated` n=10² and `uniform` n=10³ with upper bound ≤ 4.5× the best baseline. The upper bound is the matrix interval for a matrix `FAIL`, else the pooled interval. **No exception for `int64`, `float` or `double`, and no G9 exception for any type.**

**Decision, per type** (each type is decided on its own rows):
- **Every type:** every hard snapshot gate (G1 16, G2 20, G3, G4, G6, G9 15) and every applicable hard persistent gate passes, or (`int32` only) is an accepted exception. Then that type's release acceptance extends to the `878ac5b` runtime. Otherwise it stays on `db0c820`, with the row published.
- **All types:** G0 (every process exits 0) and G6 (zero warm allocations) block. Calibration ≥ 95% is required for any timing sign-off.
- **Also required:** CTest on the archive build ([ctest.log](ctest.log), 22/22, run before this rule was committed), the full differential fuzz (4 types × 5 scenes, seeds 1–40, 1500 steps) on the archive build ([fuzz.log](fuzz.log), all `ok`, also run before), and hosted Portability CI on the exact candidate SHA, 9/9 jobs (`collect-ci.py`).

**Watch items**, recorded without changing method:
- `int32` G1 n=4 (`uniform`, `clustered`) and G2 `uniform` 10³: thin margins on `db0c820`.
- `float`/`double` G9 `split-line`/`split-line-translated` 10⁵: upper bounds up to about 3.9 on `db0c820` (limit 4).
- G8b `mixed-size`: about 3.3–3.55 for every type in the diagnostic's huge-page processes, and 3.8–4.15 on 4 KiB pages. Stage 6 publishes the latter.
- `thp.csv`: a huge-page share well below the diagnostic's `hugetlb` processes (about 0.56 mean) would mean the policy did not take effect. Such a stage is published with that note, not rerun.
