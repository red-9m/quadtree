#!/usr/bin/env python3
"""Per-variant medians of mixed-size small-single/moved estimates (ns per step) and the G8b index ratio.
usage: summarize.py DATA_DIR [ENGINE...]"""
import csv, glob, os, re, statistics, sys
from collections import defaultdict
data = sys.argv[1]
engines = sys.argv[2:] or ['index', 'index-ordered', 'grid', 'b2tree', 'sweep']
rows = defaultdict(lambda: defaultdict(list))  # variant -> key -> values
for path in sorted(glob.glob(f'{data}/*/results.csv')):
    variant = re.sub(r'-\d+$', '', os.path.basename(os.path.dirname(path)))
    with open(path) as f:
        lines = [l for l in f if not l.startswith('#')]
    est = {}
    for r in csv.DictReader(lines):
        if r['scene'] == 'mixed-size' and r['workload'] == 'small-single' and r['mode'] == 'moved':
            est[(r['engine'], int(r['n']))] = (float(r['estimate_ns']), float(r['pairs_median_ns']), float(r['init_ns']))
    for e in engines:
        for n in (1000, 100000):
            if (e, n) in est:
                rows[variant][(e, n)].append(est[(e, n)][0])
                rows[variant][(e, n, 'pairs')].append(est[(e, n)][1])
                rows[variant][(e, n, 'init')].append(est[(e, n)][2] / 1e6)
    if ('index', 1000) in est and ('index', 100000) in est:
        rows[variant]['ratio'].append(est[('index', 100000)][0] / est[('index', 1000)][0])
med = lambda v: statistics.median(v) if v else float('nan')
head = ['variant', 'runs', 'G8b ratio'] + [f'{e} 1e5' for e in engines] + ['index 1e3', 'index 1e5 pairs', 'index 1e5 init ms']
print(' | '.join(head))
for v, d in rows.items():
    cells = [v, str(len(d['ratio'])), f"{med(d['ratio']):.3f} ({min(d['ratio']):.2f}-{max(d['ratio']):.2f})"]
    cells += [f'{med(d[(e, 100000)]):.0f}' for e in engines]
    cells += [f"{med(d[('index', 1000)]):.0f}", f"{med(d[('index', 100000, 'pairs')]):.0f}", f"{med(d[('index', 100000, 'init')]):.1f}"]
    print(' | '.join(cells))
