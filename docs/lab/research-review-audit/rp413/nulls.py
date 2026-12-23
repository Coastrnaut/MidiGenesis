"""RP-413, second part: critic counts, stored scores, intervals and power, from recorded or printed numbers.
Run: python -I -X utf8 nulls.py   Standard library only. Reads four finished run folders by exact name and one
benchmark record of this repository; writes nothing."""
import json, math, random, statistics as st
from pathlib import Path
from collections import defaultdict
R = 'C:/GIT/MidiGenesis-out/rc1/offline/'
bad = 0
def show(what, printed, got, digits, tol=0.0):
    """Compare at the printed precision; then prove that a change of one unit in the last digit is reported."""
    global bad
    unit = 10 ** -digits
    same = lambda p: abs(round(got, digits) - p) <= tol + 1e-9
    ok = same(printed); caught = not same(printed + unit) and not same(printed - unit)
    bad += not ok
    print(f"{'equal  ' if ok else 'DIFFERS'} {what}: printed {printed}, computed {got:.{digits + 2}f}"
          + ('' if caught else '   (a change of one last digit would not be seen)'))
def calls(entry):
    """All recorded calls of an entry, in order, with their command line."""
    d = f'{R}{entry}-r2/E-{entry[1:]}/'
    for line in open(d + 'recorded/index.jsonl', encoding='utf-8'):
        row = json.loads(line)
        if row['path'].startswith('recorded/call-'):
            yield row['argv'], json.load(open(d + row['path'], encoding='utf-8')), row
def pct(v, lo=.025, hi=.975): v = sorted(v); n = len(v); return v[int(lo * n)], v[min(n - 1, int(hi * n))]
Z = st.NormalDist()

print('--- E47: critic counts, from the 24 recorded calls')
K = defaultdict(int); C = defaultdict(lambda: [0, 0, 0]); example = None
for argv, j, _ in calls('E47'):
    if j.get('command') != 'critique counterfactual': continue
    for p in j['result']['pairs']:
        K['planned'] += 1
        if p['status'] != 'scored' and p['status'] != 'ok': K['skipped'] += 1; continue
        a = p['arms']['critic@0.15']; example = example or a
        m, q = bool(a['mentioned']), bool(a['persisted'])
        c = C[p['class']]; c[0] += 1; c[1] += m; c[2] += m and not q
        K['scored'] += 1; K['mentioned'] += m; K['before'] += q; K['gained'] += m and not q; K['both'] += m and q; K['lost'] += q and not m
print('   fields of one pair:', sorted(example)); print('   ', dict(K)); print('   class: pairs, named, named only with the fault:', dict(C))
show('E47 pairs scored', 283, K['scored'], 0); show('E47 place named with the fault', 213, K['mentioned'], 0); show('E47 place named before the fault', 163, K['before'], 0)

print('--- E48: the critic\'s own sentences')
s = json.load(open(R + 'E48-r2/E-48/result.json', encoding='utf-8'))['stage2']['critic']['per_item']
f, n = [x['flagged'] for x in s], [x['statements'] for x in s]
show('E48 flagged', 377, sum(f), 0); show('E48 sentences', 709, sum(n), 0)
rng = random.Random(1); B = []
for _ in range(10000):
    i = [rng.randrange(len(f)) for _ in f]; B.append(sum(f[k] for k in i) / sum(n[k] for k in i))
print('    share %.3f, 95%% interval over the %d songs %.3f to %.3f' % (sum(f) / sum(n), len(f), *pct(B)))

print('--- E09: share of variance, from the composite scores in the recorded rank calls')
S = defaultdict(dict)
for argv, j, _ in calls('E09'):
    if j.get('command') == 'lab rank':
        seed = argv[argv.index('--compile-seed') + 1]
        for o in j['result']['ranking']['order']: S[o['id']][seed] = o['score']
G = [list(v.values()) for v in S.values()]
def icc(g):
    k = len(g[0]); m = [st.fmean(x) for x in g]; b = k * st.variance(m)
    w = sum((v - a) ** 2 for x, a in zip(g, m) for v in x) / (len(g) * (k - 1)); return (b - w) / (b + (k - 1) * w)
print('    briefs', len(G), 'seeds', sorted({len(x) for x in G}), 'briefs whose score never changes', sum(max(x) - min(x) < 1e-12 for x in G))
show('E09 share', .996, icc(G), 3); rng = random.Random(2)
lo, hi = pct([icc([rng.choice(G) for _ in G]) for _ in range(10000)]); show('E09 lower limit', .989, lo, 3, .001); show('E09 upper limit', .999, hi, 3)

print('--- E59: ranking score of songs over each trivial generator, from the recorded analyze calls')
A = defaultdict(list)
for argv, j, _ in calls('E59'):
    if j.get('command') == 'analyze':
        name = next(x for x in argv if x.endswith('.mid')).split('/')[-1]
        g = next((g for g in ('chord', 'arpeggio', 'random') if g in name), 'songs'); A[g].append(j['result']['composite']['score'])
print('    items', {k: len(v) for k, v in A.items()}, 'range', {k: (round(min(v), 3), round(max(v), 3)) for k, v in A.items()})
auc = lambda x, y: sum((a > b) + .5 * (a == b) for a in x for b in y) / len(x) / len(y)
show('E59 chord', 0.0, auc(A['songs'], A['chord']), 3); show('E59 arpeggio', 0.0, auc(A['songs'], A['arpeggio']), 3); show('E59 random notes', .869, auc(A['songs'], A['random']), 3)
rng = random.Random(3); T = A['random']
lo, hi = pct([auc(rng.choices(A['songs'], k=24), rng.choices(T, k=72)) for _ in range(4000)]); show('E59 random, lower limit', .740, lo, 3, .01); show('E59 random, upper limit', .975, hi, 3, .01)

print('--- Intervals from printed counts')
def wilson(k, n, z): p = k / n; d = 1 + z * z / n; c = p + z * z / 2 / n; h = z * math.sqrt(p * (1 - p) / n + z * z / 4 / n / n); return (c - h) / d, (c + h) / d
def paired10(both, a_only, b_only, none, level):
    """Newcombe 1998, method 10: paired difference a minus b."""
    n = both + a_only + b_only + none; z = Z.inv_cdf(.5 + level / 2); p1, p2 = (both + a_only) / n, (both + b_only) / n
    l1, u1 = wilson(both + a_only, n, z); l2, u2 = wilson(both + b_only, n, z); q = both * none - a_only * b_only
    if q > n / 2: q -= n / 2
    elif q >= 0: q = 0
    den = math.sqrt((both + a_only) * (b_only + none) * (both + b_only) * (a_only + none)); phi = q / den if den else 0
    d = p1 - p2; return d, d - math.sqrt((p1 - l1) ** 2 - 2 * phi * (p1 - l1) * (u2 - p2) + (u2 - p2) ** 2), d + math.sqrt((u1 - p1) ** 2 - 2 * phi * (u1 - p1) * (p2 - l2) + (p2 - l2) ** 2)
for what, cells, pr in (('O minus F', (27, 6, 2, 5), (.100, -.022, .221)), ('O minus O-min', (29, 4, 3, 4), (.025, -.094, .144))):
    for lab, a, b in zip(('difference', 'lower', 'upper'), pr, paired10(*cells, .90)): show(f'{what} {lab}', a, b, 3)
def unpaired(k1, n1, k2, n2, level=.95):
    z = Z.inv_cdf(.5 + level / 2); a, b = k1 / n1, k2 / n2; l1, u1 = wilson(k1, n1, z); l2, u2 = wilson(k2, n2, z)
    return a - b, a - b - math.hypot(a - l1, u2 - b), a - b + math.hypot(u1 - a, b - l2)
print('    Factory-200, funk chart-text errors, 2 of 100 minus 4 of 200: %.3f, 95%% interval %.3f to %.3f' % unpaired(2, 100, 4, 200))
print('    Factory-200, industrial, 21 of 100 minus 12 of 200: %.3f, %.3f to %.3f' % unpaired(21, 100, 12, 200))
print('    Single-plan lines, 43 minus 60 of 300: %.3f, %.3f to %.3f; 43 minus 59: %.3f, %.3f to %.3f' % (unpaired(43, 300, 60, 300) + unpaired(43, 300, 59, 300)))
e = 162 / 900; x2 = sum((k - 300 * e) ** 2 / (300 * e) + (k - 300 * e) ** 2 / (300 * (1 - e)) for k in (59, 43, 60)); print('    all three alike: chi-square %.2f, 2 degrees of freedom, p %.3f' % (x2, math.exp(-x2 / 2)))
def cdf(k, n, p): return sum(math.comb(n, i) * p ** i * (1 - p) ** (n - i) for i in range(k + 1))
def cp(k, n, a=.05):
    def root(f):
        lo, hi = 0., 1.
        for _ in range(60): m = (lo + hi) / 2; lo, hi = (m, hi) if f(m) else (lo, m)
        return lo
    return (0. if k == 0 else root(lambda p: 1 - cdf(k - 1, n, p) < a / 2)), root(lambda p: cdf(k, n, p) > a / 2)
for op, k in (('C2', 9), ('C4', 27), ('C6', 8), ('C7', 7), ('C8', 14)): print('    R7 %s, worst seed %d of 200: %.1f%%, exact 95%% interval %.1f to %.1f%%' % (op, k, k / 2, *[100 * v for v in cp(k, 200)]))
print('    CHART v2, Jazz C6, 2 of 31 rose: %.1f%%, exact 95%% interval %.1f to %.1f%%' % (200 / 31, *[100 * v for v in cp(2, 31)]))

print('--- Smallest detectable effects (80% power, one-sided 0.05)')
def rate(n, p0):
    c = max(k for k in range(n) if cdf(k, n, p0) <= .05); lo, hi = 0., p0
    for _ in range(50): m = (lo + hi) / 2; lo, hi = (m, hi) if cdf(c, n, m) > .8 else (lo, m)
    return lo
show('E05 detectable rate', .029, rate(600, .05), 3); show('E06 detectable rate', .060, rate(300, .10), 3); show('E08 detectable rate', .0031, rate(1000, .01), 4)
def null_sf(n):
    w = [1]
    for r in range(1, n + 1):
        v = w + [0] * r
        for i, c in enumerate(w): v[i + r] += c
        w = v
    t = 0; out = {}
    for i in range(len(w) - 1, -1, -1): t += w[i]; out[i] = t / 2 ** n
    return out
def power(n, d, reps=20000, alpha=.05):
    sf = null_sf(n); crit = min(k for k in sf if sf[k] <= alpha); rng = random.Random(7); hit = 0
    for _ in range(reps):
        x = sorted((rng.gauss(d, 1) for _ in range(n)), key=abs); hit += sum(i + 1 for i, v in enumerate(x) if v > 0) >= crit
    return hit / reps
for what, n, d in (('E02, E10, E17, E29, E31 as registered, 24 songs that all differ', 24, .55), ('E02 with the 14 briefs that differ', 14, .72), ('arm C against arm D, 30 briefs', 30, .48), ('arm C against arm D, only the 10 briefs that differ', 10, .48)): print(f'    {what}: d {d}, power {power(n, d):.2f}')
for d in (.80, .85, .90, .95): print(f'    10 briefs: d {d}, power {power(10, d):.2f}')
print('    paid supplement, normal approximation printed as 0.45: %.3f' % ((Z.inv_cdf(.95) + Z.inv_cdf(.8)) / math.sqrt(30)))
def mcnemar(n, gap, disc, alpha):
    q = (disc + gap) / 2 / disc; tot = 0
    for m in range(n + 1):
        pm = math.comb(n, m) * disc ** m * (1 - disc) ** (n - m)
        if pm < 1e-12: continue
        c = next((k for k in range(m + 1) if 2 * (1 - cdf(k - 1, m, .5) if k else 1) <= alpha), None)
        if c is not None: tot += pm * (1 - cdf(c - 1, m, q))
    return tot
for n in (155, 175, 220): print(f'    R2, {n} pairs, gap 0.15, 40% of pairs differ, two-sided 0.025: power {mcnemar(n, .15, .4, .025):.2f}; at 0.05 {mcnemar(n, .15, .4, .05):.2f}')
print('--- Plan benchmark, record made again on 2026-12-06: energy-arc fit with critique removed (A2 minus A1)')
bench = json.loads((Path(__file__).resolve().parents[2] / 'engineering/benchmarks/round2-comparative-tuning.json').read_text(encoding='utf-8'))
score = {(c['arm'], c['prompt'], c['seed']): c['outcomes'].get('O3') for c in bench['cells'] if c['status'] == 'ok'}
by_prompt = {}
for (arm, prompt, seed), value in score.items():
    if arm == 'A2' and value is not None and score.get(('A1', prompt, seed)) is not None:
        by_prompt.setdefault(prompt, []).append(value - score['A1', prompt, seed])
means = [st.fmean(v) for v in by_prompt.values()]
rng = random.Random(20261223)
draws = sorted(st.fmean(rng.choices(means, k=len(means))) for _ in range(10000))
print(f'    pairs {sum(map(len, by_prompt.values()))}, prompts {len(means)}, mean {st.fmean(means):+.4f}, 95% interval over prompts {draws[249]:+.4f} to {draws[9749]:+.4f}')
print('differences found:', bad)
