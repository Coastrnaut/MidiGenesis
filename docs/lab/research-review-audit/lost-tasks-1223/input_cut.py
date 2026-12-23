"""Row 16: could the local model server have cut a request without saying so? Reads only numbers of the recorded local runs.
python -I -X utf8 input_cut.py [--selftest]
A server can cut silently only when input plus answer reach the context the model was loaded with. So each send is compared with it.
Second sign: inside one tool conversation every request holds the earlier ones, so its input must grow. A fall would be a cut."""
import collections, glob, json, os, sys

X38 = 'C:/GIT/MidiGenesis-out/x38/'


def loaded(value):
    if isinstance(value, dict):
        yield from ([value['loaded_context_length']] if 'loaded_context_length' in value else [])
        value = list(value.values())
    if isinstance(value, list):
        for v in value:
            yield from loaded(v)


def near(sends, context):
    return [s for s in sends if s['input_tokens'] + s['output_tokens'] >= context]


def falls(sends):
    """Pairs in which a send follows a send that ended with tool calls, and its input is not larger."""
    return [(a['input_tokens'], b['input_tokens']) for a, b in zip(sends, sends[1:])
            if a.get('stop_reason') == 'tool_calls' and b['input_tokens'] <= a['input_tokens']]


if '--selftest' in sys.argv:
    good = [{'input_tokens': 3000, 'output_tokens': 90, 'stop_reason': 'tool_calls'}, {'input_tokens': 5000, 'output_tokens': 90, 'stop_reason': 'stop'}]
    planted = [good[0], {'input_tokens': 66000, 'output_tokens': 90, 'stop_reason': 'tool_calls'}, {'input_tokens': 4000, 'output_tokens': 9, 'stop_reason': 'stop'}]
    assert not near(good, 66048) and len(near(planted, 66048)) == 1
    assert not falls(good) and falls(planted) == [(66000, 4000)]
    assert list(loaded({'data': [{'loaded_context_length': 7}, {'x': 1}]})) == [7]
    print('selftest ok')
    sys.exit()

print('run\tcontext\tsends\twith usage\tnot ok\tlargest input\tlargest input+answer\tat the context\tfalls after a tool call\tnext songs after a tool call')
for f in sorted(glob.glob(X38 + 'MG-286/*local*/seed-*/result.json') + glob.glob(X38 + 'MG-375/*qwen*/result.json')):
    ctx = set(loaded(json.load(open(os.path.join(os.path.dirname(f), 'lmstudio-models-before.json'), encoding='utf8'))))
    assert len(ctx) == 1, ctx
    rows = json.load(open(f, encoding='utf8'))['wire']['results']
    sends = [r for r in rows if r.get('usage_reported')]
    c, first = ctx.pop(), min(s['input_tokens'] for s in sends)
    fall = falls(sends)
    restart = [p for p in fall if p[1] < 1.02 * first]  # a new song starts at the size of a first request
    print('\t'.join(map(str, [os.path.relpath(f, X38).replace('\\', '/').rsplit('/', 1)[0], c, len(rows), len(sends), sum(not r['ok'] for r in rows),
          max(s['input_tokens'] for s in sends), max(s['input_tokens'] + s['output_tokens'] for s in sends), len(near(sends, c)), len(fall), len(restart)])))
    print('   stop reasons:', dict(collections.Counter((str(r.get('stop_reason')), r['ok']) for r in rows)))
