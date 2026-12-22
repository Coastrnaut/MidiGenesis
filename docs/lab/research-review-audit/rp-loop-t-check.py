"""Independent recount of the numbers in rp-loop-t-patches.tsv. Run in MidiGenesis-out."""
import collections, itertools, json, random, statistics as st
def rd(p): return [json.loads(l) for l in open(p + '/cells.jsonl', encoding='utf-8') if l.strip()]
def by(R):
    d = collections.defaultdict(list)
    for x in R: d[x['prompt']].append(x)
    return d
def boot(vals, n=10000):
    r = random.Random(7); m = sorted(st.mean(r.choices(vals, k=len(vals))) for _ in range(n)); return round(m[n//20], 3), round(m[n - n//20 - 1], 3)
ok = lambda x: x['status'] == 'ok'
direct = lambda R: [x for x in R if x['arm'] == 'claude-direct-mgl']
tools = lambda R: [x for x in R if x['arm'] == 'claude-tools']
A = direct(rd('rp031/stage2/b5-ab')) + rd('rp031/stage2/var-a'); D = rd('rp031/stage2/b5-d')
rep = [x for x in A if x['repairs']]; print('A+var-a', len(A), 'repairs', collections.Counter((x['repairs'], x['status']) for x in A)); print('D', len(D), collections.Counter((x['repairs'], x['status']) for x in D))
print('repaired ok', sum(map(ok, rep)), 'of', len(rep), '| fresh ok', sum(map(ok, D)), 'of', len(D))
br, bd = by(rep), by(D); diff = {p: st.mean(map(ok, br[p])) - st.mean(map(ok, bd[p])) for p in bd if br.get(p)}
v = list(diff.values()); print('briefs', len(v), 'mean', round(st.mean(v), 3), boot(v), 'higher/same/lower', sum(x > 0 for x in v), sum(x == 0 for x in v), sum(x < 0 for x in v))
print('cost per call D', round(st.mean(x['usd'] for x in D), 4), 'A no repair', round(st.mean(x['usd'] for x in A if not x['repairs']), 4), 'A with repair', round(st.mean(x['usd'] for x in rep), 4))
h = 0; pairs = 0
for p, R in bd.items():
    g = [x['mgl_sha256'] for x in R if ok(x)]
    for a, b in itertools.combinations(g, 2): pairs += 1; h += a == b
print('accepted D pairs', pairs, 'same hash', h)
P = {}
for n in ('P3-33', 'P3-33-e2', 'P3-34', 'P3-34-r2', 'P3-35', 'P3-36'):
    for x in rd('rc1-supp/RRX/' + n): P[(n[:5], x['arm'], x['prompt'], x['seed'])] = x
P = list(P.values()); d, t = direct(P), tools(P); print('P3 direct', len(d), sum(map(ok, d)), 'tools', len(t), sum(map(ok, t)), 'cost', round(st.mean(x['usd'] for x in d), 3), round(st.mean(x['usd'] for x in t), 3))
pd, pt = by(d), by(t); K = []; C = []; T = []
for p in pd:
    k = min(3, len(pd[p])); a = []; c = []
    for o in itertools.permutations(pd[p], k):
        cost = 0; hit = 0
        for x in o:
            cost += x['usd']
            if ok(x): hit = 1; break
        a.append(hit); c.append(cost)
    K.append(st.mean(a)); C.append(st.mean(c)); T.append(st.mean(map(ok, pt[p])))
print('up to 3 direct', round(st.mean(K), 3), 'usd', round(st.mean(C), 3), 'tool', round(st.mean(T), 3), 'diff', round(st.mean(T) - st.mean(K), 3), boot([a - b for a, b in zip(T, K)]), 'cells per brief', collections.Counter(len(x) for x in pd.values()))
for n, f in (('T1', ('midi/T1-s2', 'midi/T1-s3')), ('RR-1', ('rc1-supp/RR/RR-1a', 'rc1-supp/RR/RR-1b'))):
    R = sum(map(rd, f), []); d, t = direct(R), tools(R); print(n, sum(map(ok, d)), len(d), sum(map(ok, t)), len(t), 'cost', round(st.mean(x['usd'] for x in d), 3), round(st.mean(x['usd'] for x in t), 3))
