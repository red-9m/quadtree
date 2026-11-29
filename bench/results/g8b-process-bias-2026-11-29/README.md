# G8b repeat-process bias: transparent huge-page coverage (2026-11-29)

**Result:** the n=10⁵ persistent step depends on how much of the process heap is backed by transparent huge pages (THP), and that coverage grows with process age. The rule's 11-second repeat processes run on mostly 4 KiB pages; the 33-minute matrix has had time to collapse its heap into huge pages. That accounts for the bias in [pending investigation 1](../../../SESSION-HANDOFF.md#pending-investigations). With the page policy pinned, the n=10⁵ step does not depend on the process shape (within 1%).

- **Pinned huge pages** (`GLIBC_TUNABLES=glibc.malloc.hugetlb=1`): `int32 mixed-size` n=10⁵ `small-single/moved` `index` step 765–772 ns in every process shape. G8b ratio 3.29–3.46.
- **Pinned 4 KiB pages** (`PR_SET_THP_DISABLE`): 925–929 ns in every shape. G8b ratio 4.11–4.14, **above the limit of 4**. `int64` and `double` are also above 4 (4.07, 4.06), and `float` is at 3.82.
- **Default** (THP `always`, defrag `madvise`): 815–920 ns, depending on process age and layout. Two-row processes give 3.73–4.11 between sessions.

This is a post-hoc diagnostic. It changes no verdict and is not part of any rule.

## Setup

- Binary: the `db0c820` release `quadtree-bench` (SHA-256 `e015f86d…`, [`bin.sha256`](data/p1/bin.sha256)), copied to `~/.cache/qt-dev/g8b/db0c`.
- Host: as [release-db0c820](../release-db0c820-2026-11-28/data/environment.txt). Kernel `7.3.0-1-custom`, glibc 2.44. THP `enabled` = `always`, `defrag` = `madvise`, khugepaged `pages_to_scan` 4096 per 10 000 ms, `thp_fault_fallback` 0.
- Protocol ([`run.sh`](run.sh)): CPU 6, EPP and platform profile `performance` (restored), HPET, quiet start before each process, variant order rotated every rotation. No `--raw` output, so absolute values differ slightly from the release `presolve` stages.
- Variants ([`variants.sh`](variants.sh)), all `--model=persistent --scenes=mixed-size` with the release persistent engines:

| Variant | Process |
|---|---|
| `cold45` | The rule's repeat: `--persistent-sizes=1000,100000 --workloads=small-single --modes=moved --rounds=45`, ~11 s |
| `cold5` | Same, `--rounds=5` |
| `thpoff45` | `cold45` under [`thp-off.py`](thp-off.py) (`prctl(PR_SET_THP_DISABLE)`, inherited across `execve`) |
| `hugetlb45` | `cold45` with `GLIBC_TUNABLES=glibc.malloc.hugetlb=1` (malloc applies `MADV_HUGEPAGE`) |
| `mmapfix45` | `cold45` with `glibc.malloc.mmap_threshold=33554432` (no dynamic mmap threshold) |
| `norand45` | `cold45` under `setarch -R` |
| `sizes45`, `sizes45h`, `sizes45off` | Sizes 10³, 10⁴, 10⁵, workloads `static`, `small-single`, both modes, 45 rounds, ~210 s; default, `hugetlb`, THP off |
| `scene5`, `scene5h` | The matrix's whole `mixed-size` scene (all workloads and modes), 5 rounds, ~590 s; default, `hugetlb` |
| `NAME@TYPE` | `NAME` with `--types=TYPE` |

[`summarize.py`](summarize.py) prints medians over the processes of one variant; `summary.txt` in each data directory holds its output. Columns are the `mixed-size small-single/moved` estimates in ns per step; G8b is `index` n=10⁵ / n=10³.

## Results

**[p1](data/p1/summary.txt)** (3 rotations):

| Variant | G8b (range) | `index` 10⁵ | `index-ordered` 10⁵ | `grid` 10⁵ | `b2tree` 10⁵ | `sweep` 10⁵ | `index` 10³ |
|---|---|---|---|---|---|---|---|
| `cold45` | 4.102 (4.10–4.11) | 920 | 1364 | 150 | 765 | 319 039 | 224 |
| `cold5` | 4.040 (4.04–4.09) | 913 | 1361 | 150 | 769 | 320 427 | 226 |
| `thpoff45` | 4.124 (4.11–4.14) | 927 | 1381 | 150 | 787 | 319 097 | 225 |
| `mmapfix45` | 4.096 (4.04–4.10) | 917 | 1369 | 150 | 767 | 318 130 | 224 |
| `hugetlb45` | 3.450 (3.42–3.45) | 772 | 1127 | 124 | 720 | 289 352 | 224 |
| `sizes45` | 3.627 (3.59–3.73) | 815 | 1196 | 127 | 748 | 293 930 | 223 |

**[p3](data/p3/summary.txt)** (3 rotations):

| Variant | G8b (range) | `index` 10⁵ | `index-ordered` 10⁵ | `grid` 10⁵ | `b2tree` 10⁵ | `sweep` 10⁵ | `index` 10³ |
|---|---|---|---|---|---|---|---|
| `cold45` | 3.945 (3.73–4.11) | 886 | 1293 | 135 | 753 | 308 733 | 225 |
| `norand45` | 4.088 (4.04–4.12) | 919 | 1351 | 149 | 766 | 318 900 | 224 |
| `thpoff45` | 4.140 (4.13–4.14) | 929 | 1378 | 150 | 787 | 320 031 | 224 |
| `sizes45off` | 4.111 (4.10–4.14) | 925 | 1372 | 150 | 790 | 319 705 | 225 |
| `hugetlb45` | 3.434 (3.43–3.45) | 768 | 1133 | 125 | 721 | 288 831 | 223 |
| `sizes45h` | 3.293 (3.29–3.30) | 765 | 1130 | 125 | 720 | 289 272 | 233 |

**[p4](data/p4/summary.txt)** (2 rotations, whole scene):

| Variant | G8b (range) | `index` 10⁵ | `index-ordered` 10⁵ | `grid` 10⁵ | `b2tree` 10⁵ | `sweep` 10⁵ | `index` 10³ |
|---|---|---|---|---|---|---|---|
| `hugetlb45` | 3.435 (3.42–3.45) | 768 | 1139 | 126 | 721 | 289 711 | 224 |
| `scene5h` | 3.398 (3.33–3.46) | 770 | 1128 | 125 | 720 | 289 983 | 226 |
| `scene5` | 3.683 (3.66–3.71) | 832 | 1175 | 126 | 735 | 289 516 | 226 |

**[p5](data/p5-types/summary.txt)** (2 rotations, other types; `b2tree` is `int32`/`float` only):

| Type | `cold45` | `hugetlb45` | `thpoff45` |
|---|---|---|---|
| `float` | 3.752 | 3.331 | 3.823 |
| `double` | 3.944 | 3.547 | 4.059 |
| `int64` | 3.872 | 3.379 | 4.067 |

**[THP coverage](data/p2-thp-sample/)** (`QT_SAMPLE=1`: `AnonHugePages`/`Rss` from `/proc/PID/smaps_rollup` every second; p2 and p4):

| Process | Peak RSS | Peak `AnonHugePages` | Mean huge share |
|---|---|---|---|
| `cold45` | 52 MiB | 24 MiB | 0.29 |
| `hugetlb45` | 58–60 MiB | 42–44 MiB | 0.56–0.57 |
| `sizes45` | 83 MiB | 60 MiB (2 MiB for the first 40 s) | 0.50 |
| `scene5` | 106–107 MiB | 90–98 MiB | 0.67 |
| `scene5h` | 107–109 MiB | 100–102 MiB | 0.84 |

p2 measured G8b 3.921 (`cold45`), 3.390 (`hugetlb45`) and 3.763 (`sizes45`).

## Reading

- **Every engine moves together.** At n=10⁵, `grid` goes from 150 to 124 ns, `sweep` from 319 to 289 µs and `b2tree` from 765–787 to 720 ns, along with `index`. At n=10³ nothing moves. This is a memory-system effect, not an `Index` code path.
- **Not the cause:** round count (`cold5` = `cold45`), glibc's dynamic mmap threshold (`mmapfix45` = `cold45`).
- **Cause:** THP coverage. With THP off, every shape measures 925–929 ns. With huge pages requested from the start, every shape measures 765–772 ns, including the whole-scene process. With the default policy, the result tracks the huge-page share: low in an 11-s process, rising as khugepaged collapses the heap of a longer one (`sizes45` stays at 2 MiB for 40 s). Likely detail (unverified): heap faults land in 2 MiB ranges not yet fully inside the heap mapping, so they get 4 KiB pages until khugepaged collapses them.
- **Between-session spread:** `cold45` gave 4.10 in p1, 3.92 in p2 and 3.73–4.11 in p3 under the same protocol. The release `presolve` stages (3.86, 3.94) and [diag-g8b](../release-db0c820-2026-11-28/diag-g8b/) (3.8–4.0) fall in that range. `norand45` (4.04–4.12) does not settle whether address randomization is a source.
- **Matrix values:** the `c13e498`/`ce92ef5` matrices (738–747 ns, ratio 3.32–3.37) match the pinned-huge-page level; the noisy `db0c820` matrix (849 ns) does not.
- **On a host without huge pages, G8b `mixed-size` exceeds 4×** for `int32` (4.11–4.14), `int64` (4.07) and `double` (4.06). The limit was met only because the matrices ran on mostly huge-page-backed heaps.

## Repeat design for the next rule (owner decision)

| Option | Effect |
|---|---|
| **A.** Every stage (matrices and repeats) under `GLIBC_TUNABLES=glibc.malloc.hugetlb=1`; record THP sysfs settings and the tunable in `environment.txt` | Shape-independent; matches the long-process steady state of earlier matrices. `int32` G8b `mixed-size` about 3.3–3.45. New baseline for all n ≥ 10⁴ rows. |
| **B.** Every stage under `PR_SET_THP_DISABLE` | Shape-independent; worst case for TLB reach. G8b `mixed-size` fails for `int32`, `int64` and `double` unless the code or the limit changes. |
| **C.** Default THP, repeat the whole scene's persistent block | Not shape-independent: `scene5` (3.66–3.71) still differs from the matrix and drifts with process age. Rejected. |

Recommendation: A, plus B as a published soft diagnostic for the G8b rows, so the 4 KiB-page margin stays visible. Snapshot repeats (`resolve`) likely have the same bias at n=10⁵ (unverified).

## Reproduction

```
bash run.sh BIN OUT ROTATIONS VARIANT...        # e.g. run.sh ~/.cache/qt-dev/g8b/db0c data/p1 3 cold45 cold5 thpoff45 mmapfix45 hugetlb45 sizes45
QT_SAMPLE=1 bash run.sh …                       # also samples AnonHugePages to <run>/thp.csv
python3 summarize.py data/p1
```

Runs: p1 14:07–14:24, p2 14:25–14:29, p3 14:30–14:58, p4 14:58–15:40, p5 15:41–15:47 (EET).
