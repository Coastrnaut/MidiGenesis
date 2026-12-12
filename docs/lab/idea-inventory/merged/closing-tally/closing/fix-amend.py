# Lead fix 11:15. amend-final.tsv rows refused by amend-acceptance:
#  - empty ac_text: filled from the reviewed residual (full-review col 15), or the promise text when the residual is
#    only "whole promise"; worded to need a test that fails when planted out.
#  - target recorded on a gate, or not in the ledger (DRAFT-*): moved to new ids, one per target (rule 8), ACs joined.
import csv, re, sys
csv.field_size_limit(10**9)
def rows(p): return list(csv.reader(open(p, encoding='utf-8', newline=''), delimiter='\t', quoting=csv.QUOTE_NONE))
res = {r[0]: r[14] for r in rows('full-review.tsv')[1:] if len(r) > 14}
prom = {r[0]: r[5] for r in rows('research-current.tsv') if len(r) > 5}
moved = set()
for line in open('amend-out.txt', encoding='utf-8'):
    m = re.match(r'REFUSED line (\d+) \((\S+)\): (.*)', line)
    if m and ('recorded on a gate' in m.group(3) or 'not in the ledger' in m.group(3)): moved.add(int(m.group(1)))
keep, groups = [], {}
for i, r in enumerate(rows('amend-final.tsv'), 1):
    if not r[2].strip():
        m = re.search(r'full review \S+ (\S+): residual', r[3]); item = m.group(1) if m else ''
        t = res.get(item, '')
        if t in ('', 'whole promise'): t = 'whole promise: ' + prom.get(item, '')
        if t.strip() in ('', 'whole promise:'): sys.exit('no text for line %d %s' % (i, item))
        r[2] = t.replace('**', '') + ' -- covered by a test assertion that fails when the behaviour is planted out.'
    if i in moved: groups.setdefault(r[0], []).append(r)
    else: keep.append(r)
with open('amend-final2.tsv', 'w', encoding='utf-8', newline='') as f:
    for r in keep: f.write('\t'.join(r) + '\n')
with open('alloc-recorded.tsv', 'w', encoding='utf-8', newline='') as f:
    for mg, rs in sorted(groups.items()):
        dep = mg if mg.startswith('MG-') else 'none'
        acs = ' | '.join('AC-%d: %s' % (k, x[2].replace('|', '/')) for k, x in enumerate(rs, 1))
        f.write('\t'.join(['recorded:' + mg, 'Residual acceptance on gate-recorded %s' % mg,
                           'residual-acceptance-%s' % mg.lower(), dep,
                           'full review: residuals on %s, which is recorded on a gate (rule 8: new id)' % mg,
                           acs, 'full review; moved from amend-batch (%d rows): %s' % (len(rs), '; '.join(x[3][:120] for x in rs)),
                           'Backlog']) + '\n')
print(len(keep), 'amend rows kept;', sum(map(len, groups.values())), 'rows moved into', len(groups), 'new ids')
