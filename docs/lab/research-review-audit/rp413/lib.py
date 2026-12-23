"""Statistics written from the textbook definitions, standard library only. Nothing is imported from the project."""
import json, math, random, statistics as st, csv
from fractions import Fraction
from collections import defaultdict

def jload(p): return json.loads(open(p, encoding='utf-8').read())
def jlines(p): return [json.loads(x) for x in open(p, encoding='utf-8') if x.strip()]
Z = 1.959963984540054
Z90 = 1.6448536269514722
def wilson(k, n, z=Z):
    p = k/n; m = 1+z*z/n; h = z*math.sqrt(p*(1-p)/n+z*z/(4*n*n))
    return (max(0., (p+z*z/(2*n)-h)/m), min(1., (p+z*z/(2*n)+h)/m))
def newcombe(a, b, c, d, z=Z, method=10):
    """a both yes, b first only, c second only, d neither. Interval for first minus second."""
    n = a+b+c+d; p1 = (a+b)/n; p2 = (a+c)/n
    l1, u1 = wilson(a+b, n, z); l2, u2 = wilson(a+c, n, z)
    den = math.sqrt((a+b)*(c+d)*(a+c)*(b+d)); num = a*d-b*c
    if method == 10 and num > 0: num = max(num-n/2, 0)
    phi = num/den if den else 0
    q = lambda x, y: math.sqrt(max(0, x*x-2*phi*x*y+y*y))
    return p1-p2, p1-p2-q(p1-l1, u2-p2), p1-p2+q(u1-p1, p2-l2)
def signed_rank(diffs, dec=12):
    """Exact; returns one-sided p (above 0), one-sided p (below 0), two-sided p, W+, n, rank-biserial r."""
    d = [round(x, dec) for x in diffs]; d = [x for x in d if x]
    n = len(d)
    if not n: return 1., 1., 1., 0., 0, 0.
    s = sorted(abs(x) for x in d); rk = {v: 2*s.index(v)+s.count(v)+1 for v in set(s)}
    r = [rk[abs(x)] for x in d]; ways = {0: 1}
    for q in r:
        nw = defaultdict(int)
        for t, c in ways.items(): nw[t] += c; nw[t+q] += c
        ways = nw
    w = sum(q for q, x in zip(r, d) if x > 0); tot = sum(r)
    up = Fraction(sum(c for t, c in ways.items() if t >= w), 2**n)
    lo = Fraction(sum(c for t, c in ways.items() if t <= w), 2**n)
    return float(up), float(lo), float(min(1, 2*min(up, lo))), w/2, n, (2*w-tot)/tot
def hl(d): return st.median((d[i]+d[j])/2 for i in range(len(d)) for j in range(i, len(d)))
def quant(v, p):
    v = sorted(v); k = p*(len(v)-1); i = int(k)
    return v[i]+(k-i)*(v[min(i+1, len(v)-1)]-v[i])
def boot(items, stat, times=10000, seed=1, lo=.025, hi=.975):
    R = random.Random(seed); v = [stat(R.choices(items, k=len(items))) for _ in range(times)]
    return quant(v, lo), quant(v, hi)
def boot2(groups, stat, times=10000, seed=1):
    # songs are drawn, then the cases inside each drawn song
    R = random.Random(seed); v = []
    for _ in range(times): v.append(stat([R.choices(g, k=len(g)) for g in R.choices(groups, k=len(groups))]))
    return quant(v, .025), quant(v, .975)
def holm(ps):
    o = sorted(range(len(ps)), key=lambda i: ps[i]); out = [0]*len(ps); m = 0
    for k, i in enumerate(o): m = max(m, min(1, (len(ps)-k)*ps[i])); out[i] = m
    return out
def ranks(x):
    s = sorted(x); return [s.index(v)+(s.count(v)+1)/2 for v in x]
def pearson(x, y):
    mx, my = st.fmean(x), st.fmean(y)
    a = math.sqrt(sum((v-mx)**2 for v in x)*sum((v-my)**2 for v in y))
    return sum((u-mx)*(v-my) for u, v in zip(x, y))/a if a else float('nan')
def spearman(x, y): return pearson(ranks(x), ranks(y))
def tau_b(x, y):
    c = tx = ty = 0; n = len(x)
    for i in range(n):
        for j in range(i):
            a = (x[i] > x[j])-(x[i] < x[j]); b = (y[i] > y[j])-(y[i] < y[j])
            c += a*b; tx += a != 0; ty += b != 0
    return c/math.sqrt(tx*ty) if tx and ty else float('nan')
def mcnemar(b, c):
    n = b+c
    if not n: return 1.
    return min(1., 2*sum(math.comb(n, k) for k in range(min(b, c)+1))/2**n)
def t_upper(t, df):
    c = math.exp(math.lgamma((df+1)/2)-math.lgamma(df/2))/math.sqrt(df*math.pi)
    if t < 0: return 1-t_upper(-t, df)
    n = 20000; h = t/n; f = lambda x: c*(1+x*x/df)**(-(df+1)/2)
    return .5-(f(0)+f(t)+sum((4 if i % 2 else 2)*f(i*h) for i in range(1, n)))*h/3 if t else .5

class Table:
    """One row per printed number. exact: must agree when rounded as printed. boot: may differ by tol."""
    def __init__(s): s.rows = []
    def add(s, where, what, printed, value, record, tol=None):
        p = str(printed)
        if isinstance(value, (list, tuple)):
            for q, v, e in zip(printed, value, ('lower', 'upper')): s.add(where, what+' '+e, q, v, record, tol)
            return
        num = float(p.replace(',', '').replace('+', ''))
        mant = p.lower().split('e'); d = len(mant[0].split('.')[1]) if '.' in mant[0] else 0
        unit = 10.0**(-d + (int(mant[1]) if len(mant) > 1 else 0))
        lim = unit/2*(1+1e-6)
        diff = abs(num-value)
        v = 'equal' if diff <= lim else ('within' if tol and diff <= tol+lim else 'DIFFERS')
        s.rows.append((where, what, p, f'{value:.8g}', record, 'bootstrap' if tol else 'exact', v))
    def save(s, path):
        with open(path, 'w', encoding='utf-8', newline='') as f:
            w = csv.writer(f, delimiter='\t', lineterminator='\n'); w.writerow('where what printed recomputed record rule verdict'.split()); w.writerows(s.rows)
        from collections import Counter
        print(path, len(s.rows), dict(Counter(r[-1] for r in s.rows)))
        for r in s.rows:
            if r[-1] != 'equal': print('  ', r)
