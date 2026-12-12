# Lead fix 12:25: governance.round6_migration requires Round 6 manifest records (r6-manifest-ids.txt, the ids the check
# flagged) to keep their manifest acceptance and notes. Amends on them become new ids, one per target (as for
# gate-recorded targets); notes on them move to that new id.
import csv
csv.field_size_limit(10**9)
def rows(p): return [r for r in csv.reader(open(p, encoding='utf-8', newline=''), delimiter='\t', quoting=csv.QUOTE_NONE) if r]
R6 = set(open('r6-manifest-ids.txt').read().split())
keep, groups = [], {}
for f in ('amend-final2.tsv', 'amend-codex182.tsv'):
    for r in rows(f):
        (groups.setdefault(r[0], []).append(r) if r[0] in R6 else keep.append(r))
notes_keep, notes_r6 = [], {}
for r in rows('notes-relocated.tsv'):
    (notes_r6.setdefault(r[0], []).append(r[1]) if r[0] in R6 else notes_keep.append(r))
with open('amend-final3.tsv', 'w', encoding='utf-8', newline='') as fh:
    for r in keep: fh.write('\t'.join(r) + '\n')
with open('alloc-r6manifest.tsv', 'w', encoding='utf-8', newline='') as fh:
    for mg in sorted(set(groups) | set(notes_r6)):
        rs = groups.get(mg, [])
        acs = ' | '.join('AC-%d: %s' % (k, x[2].replace('|', '/')) for k, x in enumerate(rs, 1))
        if not acs: continue
        note = 'full review; moved from amend-batch (%d rows; %s keeps its Round 6 manifest acceptance)' % (len(rs), mg)
        if mg in notes_r6: note += ' || [on %s] ' % mg + ' || '.join(notes_r6[mg])
        fh.write('\t'.join(['r6manifest:' + mg, 'Residual acceptance on %s' % mg, 'residual-acceptance-%s' % mg.lower(),
                            mg, 'full review: residuals on %s, a Round 6 manifest record (new id)' % mg, acs,
                            note.replace('\t', ' '), 'Backlog']) + '\n')
orph = [m for m in notes_r6 if m not in groups]
with open('notes-final3.tsv', 'w', encoding='utf-8', newline='') as fh:
    for r in notes_keep: fh.write('\t'.join(r) + '\n')
with open('no-trace-r6manifest.tsv', 'w', encoding='utf-8', newline='') as fh:
    fh.write('id\tnote\treason\n')
    for m in orph: fh.write('%s\t%s\tRound 6 manifest record keeps its notes; trace kept in the closing record\n' % (m, ' || '.join(notes_r6[m])))
print(len(keep), 'amends kept;', sum(map(len, groups.values())), 'moved to', len(groups), 'new ids;', len(orph), 'notes to closing record')
