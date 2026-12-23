"""RP-342: could the replay of the 304 failed cells have come out differently? (read only)

    python -I replay_model.py

A copy of the tool loop in ten lines that has NO plan checker. It reads the same saved answers. If it also ends every
cell with the recorded error, that count does not depend on the program's checker. The controls are put through it too.
"""
import collections, csv, json
OUT = 'C:/GIT/MidiGenesis-out/'
W = 'C:/GIT/MidiGenesis-tmp/research-r/runs-34/'
LABELS = 'docs/lab/paper/findings/RP-242-trace-labels.tsv'


def loop(answers, limit, checker=None):
    """Ends as the program does: a saved error, the limit of requests, a refused final answer, or ok."""
    for n in range(1, limit + 1):
        if n not in answers: return 'no saved answer'
        kind, a = answers[n]
        if kind == 'failed': return a['code']
        if not a['ok']: return a['failure']['code']
        if not a.get('tool_calls'): return 'bench.real.invalid_plan' if checker and not checker(a) else 'ok'
    return 'tool.loop_limit'


def read(folder):
    out = {}
    for line in open(OUT + folder + '/checkpoint.jsonl', encoding='utf-8'):
        x = json.loads(line)
        if x['event'] in ('answer', 'failed'):
            k, n = x['key'].rsplit('#', 1); out.setdefault(k, {})[int(n)] = (x['event'], x['response'] if x['event'] == 'answer' else x)
    return out


rows = [r for r in csv.DictReader(open(LABELS, encoding='utf-8'), delimiter='\t') if r['cause'] != 'uncodable']
assert not any('holdout' in r['folder'].lower() for r in rows)
saved = {f: read(f) for f in sorted({r['folder'] for r in rows})}
same, why = collections.Counter(), collections.Counter()
for r in rows:
    a = saved[r['folder']][r['cell']]; limit = 6 if r['iterations'] == '?' else int(r['iterations'])
    end = loop(a, limit); same[(r['cause'], end == r['error'])] += 1
    last = a[max(a)]
    why['the last saved record is the error itself' if (last[1]['code'] if last[0] == 'failed' else last[1]['failure']['code']) == r['error'] else
        'as many tool requests saved as the limit allows' if r['error'] == 'tool.loop_limit' and all(x[0] == 'answer' and x[1].get('tool_calls') for x in a.values()) and len(a) >= limit else 'other'] += 1
print('failed cells:', len(rows)); print('same end without any checker:', sum(v for (c, ok), v in same.items() if ok), dict(same)); print('why the end is fixed:', dict(why))

print('\nThe program, from done.jsonl of the first run:')
done = [json.loads(l) for l in open(W + 'run1/done.jsonl', encoding='utf-8')]
code = lambda x: x['error'].split(':')[0] or x['status']
R = [x for x in done if x['meta']['kind'] == 'R']; print('R:', len(R), 'same error', sum(code(x) == x['meta']['want'].split(':')[0] for x in R))
K = [x for x in done if x['meta']['kind'] == 'K']; print('controls:', collections.Counter((x['meta']['wantstatus'], x['status']) for x in K))

print('\nPlanted fault: a checker that accepts everything. Same end as the record:')
print('failed cells', sum(v for (c, ok), v in same.items() if ok), 'of', len(rows))
print('controls', sum(x['meta']['wantstatus'] == 'ok' for x in K), 'of', len(K), '(every recorded refusal would come out as ok)')
print('Planted fault: a checker that refuses everything:'); print('failed cells', sum(v for (c, ok), v in same.items() if ok), 'of', len(rows)); print('controls', sum(x['meta']['wantstatus'] != 'ok' for x in K), 'of', len(K))
