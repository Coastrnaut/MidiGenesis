"""F200 funk comparison without songs 038, 060 and 076, whose first request Claude Code sent again by itself.
Same method as without_continued.py: saved scores, unchanged compare(); nothing is scored again."""
import json, random
src = open('compare.py', encoding='utf-8').read(); src = src[:src.index("M = ['chart'")]
ns = {'__name__': 'x'}; exec(compile(src, 'compare.py', 'exec'), ns)
M = ['chart', 'graded', 'bars', 'seconds', 'sections', 'lanes', 'notes', 'notes_per_bar', 'tempo', 'zero_length_notes']; S = {'038', '060', '076'}
d = json.load(open('songs.json', encoding='utf-8'))['funk']; saved = json.load(open('compare.json', encoding='utf-8'))['genres']['funk']['all']
old, new = d['old'], d['new']; fams = sorted({k for r in old + new for k in r if k.startswith('family.')}); val = lambda rows, k: [r[k] for r in rows if r.get(k) is not None]
def table(sub):
    rng = random.Random(315); return {k: ns['compare'](val(sub, k), val(old, k), rng) for k in M + fams if val(sub, k) and val(old, k)}
a, b = table(new), table([r for r in new if r['id'] not in S])
print('same as the saved table', a == saved, len(new), len([r for r in new if r['id'] not in S]))
for r in new:
    if r['id'] in S: print(r['id'], r['state'], r['first_pass'], round(r['chart'], 3))
for k in a:
    if a[k]['verdict'] != b[k]['verdict']: print('CHANGED', k, a[k]['delta'], a[k]['ci95'], a[k]['verdict'], '->', b[k]['delta'], b[k]['ci95'], b[k]['verdict'])
print('largest change in delta', round(max(abs(a[k]['delta'] - b[k]['delta']) for k in a), 3), 'verdicts changed', sum(a[k]['verdict'] != b[k]['verdict'] for k in a), 'of', len(a)); print('chart', b['chart'])
