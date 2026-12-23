"""E48: are the critic sentences that the checker called contradicted true? Compares every sentence with the critic's own
finding (metric, value, bars) in the recorded calls of the same song. Usage: python -I e48_recount.py FOLDER-WITH-RECORDED-CALLS"""
import collections, json, os, sys
folder = sys.argv[1]
log = [json.loads(l) for l in open(os.path.join(folder, [f for f in os.listdir(folder) if f.endswith('.jsonl')][0]), encoding='utf-8')]
runs, checks = {}, []
for row in log:
    name = os.path.join(folder, os.path.basename(row['path'])); argv = row['argv']
    if argv[2:4] == ['critique', 'run']: runs[row['call']] = json.load(open(name, encoding='utf-8'))['result']
    elif argv[2:4] == ['critique', 'check'] and '--facts' not in argv: checks.append((row['call'], argv, json.load(open(name, encoding='utf-8'))['result']))
print('critic runs', len(runs), 'checks of critic sentences', len(checks))
total = collections.Counter(); wrong = []
for call, argv, check in checks:
    run = runs[max(c for c in runs if c < call)] if any(c < call for c in runs) else runs[min(runs)]
    found = collections.Counter()
    for f in run['report']['findings']:
        first = f['bar']; last = first + f.get('bars', 1) - 1
        found[(f['metric'], round(f['value'], 3), first, last)] += 1
    if len(check['statements']) != len(run['report']['findings']): total['songs with another number of sentences'] += 1
    first_fact = {}
    for f in check['facts']['facts']:
        if f['kind'] == 'located': first_fact.setdefault(f['metric'], f['id'])
    for s, m in zip(check['statements'], check['matches']):
        a, b = s['locator']['bars']; key = (s['metric'], round(s['number'], 3), a, b)
        true = found[key] > 0; total[(m['label'], m['reason'], 'true' if true else 'NOT FOUND')] += 1
        if not true: wrong.append((call, key))
        if m['label'] == 'contradicted' and m['reason'] == 'number':
            total['number: compared with another finding (value differs)'] += abs(m['measured'] - s['number']) > s['precision']
for k, v in sorted(total.items(), key=str): print(k, v)
print('sentences without a finding:', wrong[:5], len(wrong))
