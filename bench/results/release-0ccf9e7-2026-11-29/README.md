# 08 · Four-type release validation of `0ccf9e7` under the huge-page policy (2026-11-29)

**All four coordinate types are performance-accepted on the `878ac5b` runtime (candidate `0ccf9e7`).** Every hard gate passes for `int32`, `int64`, `float` and `double` under the [pre-specified rule](resolution-rule.md), with no exception and no open row.

This is the first run under page policy A (owner decision, 2026-11-29). Every benchmark process requests transparent huge pages from the start (`GLIBC_TUNABLES=glibc.malloc.hugetlb=1`), because the [G8b process-bias diagnostic](../g8b-process-bias-2026-11-29/README.md) showed that n=10⁵ timings depend on huge-page coverage. It is the new baseline; values from earlier runs are compared below for information only.

`0ccf9e7` has the same `src`, `bench`, `tests`, CMake and CI files as `878ac5b` ([floating-point flag contract](../fp-flag-contract-2026-11-28/README.md)), the first runtime change since `db0c820`.

| Type | G1 (16) | G2 (20) | G9 (15) | G3 / G4 / G6 snapshot | Persistent hard gates |
|---|---|---|---|---|---|
| `int32` | **16 pass** | **20 pass** | **15 pass** | 9 / 8 / 62 pass | G6 216, G7 120, G8a 12, **G8b 4**, G8c 24 pass |
| `float` | **16 pass** | **20 pass** | **15 pass** | 9 / 8 / 62 pass | G6 216, G7 120, G8a 12, G8b 4, G8c 24 pass |
| `double` | **16 pass** | **20 pass** | **15 pass** | 9 / 8 / 62 pass | G6 216, G8a 12, G8b 4 pass (no Box2D reference) |
| `int64` | **16 pass** | **20 pass** | **15 pass** | 9 / 8 / 62 pass | G6 216, G8a 12, G8b 4 pass (no Box2D reference) |

- **G0:** every benchmark and gate-evaluator process exits 0 ([summary](data/summary.txt)).
- **G6:** zero warm allocations on every library row.
- **Calibration:** `calib-a`/`calib-b` agree on **292/298 rows (98.0%)**, with a geometric mean of 0.999 ([calib-diff](data/calib-diff.txt)).
- **[CTest](ctest.log) 22/22** and **[full differential fuzz](fuzz.log) 20/20** on the archive build.
- **Hosted [Portability #31](https://github.com/red-9m/quadtree/actions/runs/46187342347): 9/9** on exactly `0ccf9e7` ([ci.json](ci.json)).
- **Repeats:** three snapshot rows were inconclusive in their matrix and pass pooled. No persistent repeat was needed.

| Row | Matrix | Pooled (two 45-round processes) |
|---|---|---|
| G1 `int32 uniform` n=4 vs brute | 1.873 [1.736–2.021] | **1.900 [1.858–1.943] pass** |
| G2 `double split-line-translated` n=10⁵ | 1.985 [1.929–2.043] | **1.911 [1.870–1.954] pass** |
| G2 `int64 split-line-translated` n=10⁵ | 1.848 [1.646–2.074] | **1.874 [1.830–1.919] pass** |

## Page policy check

[`thp.csv`](data/thp.csv) samples the running benchmark every 5 s.

| Stages | `THP_enabled` | Mean `AnonHugePages` / `Rss` |
|---|---|---|
| `calib-*`, `*-snapshot` | 1 | 0.75–0.82 |
| `*-resolve*` (≥ 0.3 min) | 1 | 0.94 |
| `*-persistent` | 1 | 0.91–0.92 |
| `*-g8b-4k` | 0 | 0.00 |

The policy took effect in every stage. The 4 KiB diagnostic ran without huge pages, as specified.

## G8b on 4 KiB pages (soft diagnostic, no verdict)

[`g8b-4k.csv`](data/g8b-4k.csv): every G8b row in a 45-round process with transparent huge pages disabled, next to the matrix row.

| Type | `mixed-size` matrix | `mixed-size` 4 KiB pages | Other scenes, 4 KiB pages |
|---|---|---|---|
| `int32` | 3.400 [3.252–3.555] pass | 4.032 [3.863–4.208] | ≤ 1.613 |
| `float` | 3.311 [3.151–3.480] pass | 3.837 [3.672–4.010] | ≤ 1.543 |
| `double` | 3.041 [2.729–3.389] pass | 4.054 [3.882–4.233] | ≤ 1.557 |
| `int64` | 3.336 [3.168–3.513] pass | 4.110 [3.938–4.291] | ≤ 1.572 |

On a host without huge pages, G8b `mixed-size` would be inconclusive for every type: point values 3.84–4.11, and every interval contains the limit of 4. The matrix verdicts stand. A code change that lowers the n=10⁵ moved-step cost would restore a margin on such hosts.

## Thinnest margins and comparison with `db0c820` (information only)

The `db0c820` run used the default page policy, so the differences below mix code (`878ac5b` changed only `float`/`double` build and mutation paths) and page policy.

| Row (final value) | `0ccf9e7` | `db0c820` |
|---|---|---|
| G2 `int32 split-line-translated` 10⁵ | 1.939 [1.884–1.995] / 2 | 1.895 [1.839–1.952] |
| G2 `int32 uniform` 10³ | 3.830 [3.719–3.944] / 4 | 3.842 [3.718–3.970] |
| G2 `double split-line-translated` 10⁵ (pooled) | 1.911 [1.870–1.954] / 2 | 1.755 [1.701–1.811] |
| G1 `int32 uniform` n=4 (pooled) | 1.900 [1.858–1.943] / 2 | 1.851 [1.774–1.932] |
| G2 `double split-line` 10⁵ | 1.862 [1.810–1.916] / 2 | 1.672 [1.519–1.839] |
| G9 `double split-line` 10⁵ | 3.654 [3.546–3.766] / 4 | 3.668 [3.484–3.863] |
| G8b `int32 mixed-size` 10⁵ | 3.400 [3.252–3.555] / 4 | 3.843 [2.903–5.086], open |

- **G2 at 10⁵ is tighter under huge pages:** the `grid` baseline gains more than `index`. For `double split-line-translated` 10⁵, `grid` went from 7.39 to 6.47 ms (pair phase 4.78 → 4.02 ms) while `index` stayed at 12.8–13.0 ms. In the matrices, `float`/`double`/`int64` `split-line*` 10⁵ rose 3–13%, and `int32` 2%.
- **G8b `mixed-size` is wider:** about 3.0–3.4 for all types, against 3.3–3.8 before.

## Source, build and environment

- **Source:** `git archive` of `0ccf9e7ee224487de96bddcce080c06825c3ba4e` ([source-head.txt](source-head.txt)). Workspace and cache values: [build.txt](build.txt).
- **Build:** Ninja Release `-O3 -DNDEBUG`, GCC 16.2.1, CMake 4.4.2, `QUADTREE_BENCH_NATIVE=OFF`, pinned Box2D v3.2.0 archive (`ffec747b…`), with no local source override.
- **Hashes:** `quadtree-bench` `3000990e…`, benchmark `.text` `c537748e…` ([text.sha256](text.sha256)), runtime header `31bcfa02…`, `quadtree-index-fuzz` `16033e72…`. All 7 `data/text-check-*.log` are `OK`.
- **Machine and protocol:** Ryzen 9 5900HS, kernel `7.3.0-1-custom`, glibc 2.44, THP `enabled` `always`, defrag `madvise`. HPET clock source, EPP and platform profile `performance`, restored afterwards. Stages run pinned to CPU 6 with sibling 7 idle, with quiet starts at ≤ 40 °C; stages started at 33.8–40.0 °C and the run peaked at 72.4 °C. Records: [environment](data/environment.txt), [run order](data/run-order.csv), [thermal](data/thermal.csv).

## Run

[resolution-rule.md](resolution-rule.md), [run.sh](run.sh) and [matrices.sh](matrices.sh) were committed (`b6adaf6`) before any stage ran. CTest and fuzz ran on the archive build before that commit. Two smoke runs of the new runner went to `/tmp` and are not evidence. Arguments are the manifest defaults.

| Stages | When (11-29) | Time |
|---|---|---:|
| `calib-a`, `calib-b` | 15:57–16:02 | 2 × 2.1–2.2 min |
| `int32`/`float`/`double`/`int64-snapshot` | 16:02–16:12 | 2.1–2.3 min each |
| `int32`, `double`, `int64-resolve`, `-resolve-2` | 16:13–16:15 | ≤ 0.3 min each |
| `int32`/`float`/`double`/`int64-persistent` | 16:15–18:11 | 33.0 / 33.5 / 24.4 / 23.7 min |
| `int32`/`float`/`double`/`int64-g8b-4k` | 18:11–18:15 | 0.4–0.8 min each |

No stage aborted. **Reconciliation:** all 6,944 expected engine rows are present ([reconciliation.csv](data/reconciliation.csv)).

## Reproduction

As for [`db0c820`](../release-db0c820-2026-11-28/README.md#reproduction), with `git archive 0ccf9e7`; `run.sh` sets the page policy itself. Then `python3 summarize.py data > data/summary.txt` and `python3 collect-ci.py .`.
