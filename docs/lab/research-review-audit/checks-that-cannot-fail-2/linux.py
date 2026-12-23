"""The Linux comparison of 12 December, looked at from the copied files (read only).

    python -I linux.py

Part 1: the 1,670 songs. Part 2: the 35 offline results. The files on both sides are hashed or parsed again.
"""
import collections, hashlib, json, os, re
OUT, L = 'C:/GIT/MidiGenesis-out/', 'C:/GIT/MidiGenesis-tmp/xc17/'
REAL, ARMR, MADE = OUT + 'rc1/round-level/xc13/realise-20261212T143557', OUT + 'rc1/round-level/xc13/arm-r-20261212T143525', L + 'A-L2-paid2-a2/out'
sha = lambda p: hashlib.sha256(open(p, 'rb').read()).hexdigest()

tally, record, engines, plans, per_plan = collections.Counter(), {}, collections.Counter(), {}, collections.defaultdict(set)
for g in sorted(os.listdir(REAL)):
    if not os.path.isfile(f'{REAL}/{g}/calls.jsonl'): continue
    for line in open(f'{REAL}/{g}/calls.jsonl', encoding='utf-8'):
        a = json.loads(line)['argv'] if line.strip() else []
        if a[1:3] != ['mgl', 'compile']: continue
        rel = a[3].replace('\\', '/').split('MidiGenesis-out/')[1]; assert not re.search('holdout|steer', rel, re.I)
        cell = json.loads(line)['label'].rsplit('-', 1)[0]; seed = a[a.index('--seed') + 1]
        x, y = f'{REAL}/{g}/{cell}/s{seed}.mid', f'{MADE}/plans/{g}/{cell}/s{seed}.mid'
        h, k = sha(x), sha(y); tally['equal' if h == k else 'different'] += 1; record[x] = h; plan = sha(OUT + rel); per_plan[plan].add(h)
        if plan not in plans:
            text = open(OUT + rel, encoding='utf-8').read(); plans[plan] = 1
            for e in set(re.findall(r'\bENGINE\s+([a-z0-9_]+)', text)): engines[e] += 1
for f in sorted(os.listdir(ARMR + '/songs')):
    if f.endswith('.mid'): h = sha(f'{ARMR}/songs/{f}'); tally['equal' if h == sha(f'{MADE}/R/{f}') else 'different'] += 1; record[f] = h
print('songs:', dict(tally), '| different files among them:', len(set(record.values())))
print('different plans:', len(plans), '| plans whose five seeds give one and the same file:', sum(len(v) == 1 for v in per_plan.values()))
print('engines named in the plans:', len(engines), '| in one plan only:', sum(v == 1 for v in engines.values()))
x = bytearray(open(next(iter(record)), 'rb').read()); x[-10] ^= 1; print('planted: one bit changed in a song | equal to the record:', hashlib.sha256(x).hexdigest() == next(iter(record.values())))

print('\noffline results: entry | same bytes after the runner\'s fields are taken off | values compared | fields taken off')
same, dropped, values, raw = 0, collections.Counter(), 0, []
leaves = lambda v: sum(map(leaves, v.values())) if isinstance(v, dict) else sum(map(leaves, v)) if isinstance(v, list) else 1
for e in sorted(os.listdir(L + 'A-L2')):
    if not re.fullmatch(r'E-\d\d', e) or e in ('E-43', 'E-63', 'E-52'): continue
    d = L + ('A-L2-a3/' if e == 'E-41' else 'A-L2/') + e
    a, b = open(d + '/ref/result.json', 'rb').read(), open(d + '/cand/result.json', 'rb').read(); same += a == b; n = leaves(json.loads(a)); values += n
    if os.path.exists(d + '/cand/raw.json'): raw.append(e)
    print(e, '|', a == b, '|', n)
print('equal', same, '| values', values, '| entries with a raw.json beside:', raw)
