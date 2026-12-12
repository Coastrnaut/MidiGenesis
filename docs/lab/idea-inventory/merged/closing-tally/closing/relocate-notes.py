# Lead fix 12:05: governance.round6_migration and baseline_negative refuse note/updated_utc changes on recorded records
# (pass, or with checks/evidence) -- frozen history. Notes aimed at such a record move to a new id of this batch that
# depends on it (its R8 or bundle id); with none, the note goes to the closing record (no-trace-recorded.tsv).
import csv, json, sys
csv.field_size_limit(10**9)
def rows(p): return [r for r in csv.reader(open(p, encoding='utf-8', newline=''), delimiter='\t', quoting=csv.QUOTE_NONE) if r]
L = {x['id']: x for x in json.load(open('ledger-main.json', encoding='utf-8'))['features']}
def frozen(i): x = L.get(i); return bool(x) and (x['state'] == 'pass' or bool(x.get('checks')) or bool(x.get('evidence')))
key2mg = {}
for r in rows('map-final.tsv'):
    if len(r) == 2 and r[1].startswith('MG-'): key2mg[r[0]] = r[1]
dep2new = {}
for f in ('alloc-final.tsv', 'alloc-recorded.tsv', 'alloc-extra.tsv'):
    for r in rows(f):
        for d in r[3].split(','):
            d = d.strip()
            if d.startswith('MG-') and r[0] in key2mg: dep2new.setdefault(d, key2mg[r[0]])
out = {}; closing = []
for f in sys.argv[1:]:
    for r in rows(f):
        if r[0] == 'id': continue
        i, note = r[0], r[1]
        if not frozen(i): out.setdefault(i, []).append(note)
        elif i in dep2new: out.setdefault(dep2new[i], []).append('[on %s] %s' % (i, note))
        else: closing.append((i, note))
with open('notes-relocated.tsv', 'w', encoding='utf-8', newline='') as fh:
    for i, ns in out.items(): fh.write(i + '\t' + ' || '.join(n.replace('\t', ' ') for n in ns) + '\n')
with open('no-trace-recorded.tsv', 'w', encoding='utf-8', newline='') as fh:
    fh.write('id\tnote\treason\n')
    for i, n in closing: fh.write('%s\t%s\trecorded record is frozen (round6_migration); trace kept in the closing record\n' % (i, n.replace('\t', ' ')))
print('note rows ->', len(out), 'ids;', len(closing), 'to closing record')
