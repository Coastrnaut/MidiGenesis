"""0 of 97 hook occurrences: counted again from the MIDI files with our own reader (read only).

    python -I hooks.py

The hook of each title (its keys, times and track) is taken from Music's frozen map; everything else is read from the
MIDI files. Three counts for each of the eight steps: hook notes in place (Music's rule), the same melody at any other
place in the lead, and the same melody in any other pitched track. Then faults are planted in memory.
"""
import bisect, csv, hashlib, json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from midi_events import tracks
F = 'C:/GIT/MidiGenesis-tmp/funk/music-work/'
EIGHT = '057-s005 075-s003 076-s008 103-s006 133-s018 137-s025 148-s006 169-s004'.split()


def lines(path, sha):
    """Highest note at each start, for every track that is not drums: {track name: [(tick, key)]}."""
    b = open(path, 'rb').read(); assert hashlib.sha256(b).hexdigest() == sha, path
    ppq, trk = tracks(b); out = {}
    for tr in trk:
        name = next((e[2:].decode('utf-8', 'replace') for _, e in tr if e[:2] == b'\xff\x03'), ''); top = {}
        for t, e in tr:
            if e[0] >> 4 == 9 and e[2] and e[0] & 15 != 9: top[t] = max(top.get(t, 0), e[1])
        if top: out[name] = sorted(top.items())
    return ppq, out


def in_place(line, occ, steps, tol):
    """Music's rule: a note within a 32nd of each old start; same keys, same steps, or lost."""
    at = [t for t, _ in line]; got = []
    for t in occ['ticks']:
        i = bisect.bisect_left(at, t - tol); got.append(line[i][1] if i < len(at) and at[i] <= t + tol else None)
    if got == occ['keys']: return 'exact', got
    return ('moved' if None not in got and [b - a for a, b in zip(got, got[1:])] == steps else 'lost'), got


def anywhere(line, steps, longest):
    """How often the melody (its steps up and down) stands in a line, within the given number of ticks."""
    n = len(steps)
    return sum(all(line[i + j + 1][1] - line[i + j][1] == steps[j] for j in range(n)) and line[i + n][0] - line[i][0] <= longest for i in range(len(line) - n))


def count(line, m, tol): return [sum(in_place(line, o, m['hook_intervals'], tol)[0] == k for o in m['occurrences']) for k in ('exact', 'moved', 'lost')]


rows = {r['step']: r for r in csv.DictReader(open(F + 'ledger/steps.tsv', encoding='utf-8'), delimiter='\t')}
total = [0] * 7; keep = {}
print('step | in the map | in place: exact, moved, lost | elsewhere in the lead: step, O | in other tracks: step, O | single hook notes unchanged | O against itself')
for s in EIGHT:
    r = rows[s]; m = json.load(open(F + 'hookmaps/maps/' + r['id'] + '.json', encoding='utf-8')); assert not re.search('holdout|steer', m['o_midi'] + r['store'], re.I)
    ppq, o = lines(m['o_midi'], m['o_midi_sha256']); _, c = lines(F + 'ledger/' + r['store'] + '/song.mid', r['midi_sha256'])
    lead = m['lead_track']; tol = ppq // 8; steps = m['hook_intervals']; long = 2 * sum(m['hook_gaps'])
    a = count(c[lead], m, tol); own = count(o[lead], m, tol)
    rest = lambda x: sum(anywhere(v, steps, long) for k, v in x.items() if k != lead)
    same = sum(g == k for q in m['occurrences'] for g, k in zip(in_place(c[lead], q, steps, tol)[1], q['keys'])); notes = sum(len(q['keys']) for q in m['occurrences'])
    lead_c, lead_o = anywhere(c[lead], steps, long), anywhere(o[lead], steps, long)
    print(s, '|', len(m['occurrences']), '|', *a, '|', lead_c, lead_o, '|', rest(c), rest(o), '|', same, 'of', notes, '|', *own)
    for i, v in enumerate([len(m['occurrences']), *a, lead_c, rest(c), rest(o)]): total[i] += v
    keep[s] = (m, ppq, o, c)
print('all eight: mapped %d; exact %d, moved %d, lost %d; elsewhere in the lead %d; other tracks %d (O: %d)' % tuple(total))

print('\nCan the rule say "kept"? All registered steps of the eight titles:')
tally = {}
for s, r in rows.items():
    if r['id'] not in {x[:3] for x in EIGHT}: continue
    path = F + 'ledger/' + r['store'] + '/song.mid'
    if not r['store'] or not os.path.exists(path): tally['no file'] = tally.get('no file', 0) + 1; continue
    m = keep[next(x for x in EIGHT if x[:3] == r['id'])][0]; ppq, c = lines(path, r['midi_sha256']); a = count(c.get(m['lead_track'], []), m, ppq // 8)
    k = 'all kept' if not a[2] else 'none kept' if a[2] == sum(a) else 'some kept'; tally[k] = tally.get(k, 0) + 1
print(tally)

print('\nPlanted in 057-s005:')
m, ppq, o, c = keep['057-s005']; lead = m['lead_track']; tol = ppq // 8; steps = m['hook_intervals']; long = 2 * sum(m['hook_gaps']); q = m['occurrences'][0]
def replaced(shift):
    keys = dict(zip(q['ticks'], q['keys'])); lo, hi = q['ticks'][0] + shift - tol, q['ticks'][-1] + shift + tol
    return sorted([(t, k) for t, k in c[lead] if not lo <= t <= hi] + [(t + shift, k) for t, k in keys.items()])
for name, line in (('one hook put back in its place', replaced(0)), ('the same hook one beat later', replaced(ppq))):
    print(name, '| in place: exact, moved, lost', *count(line, m, tol), '| anywhere in the lead', anywhere(line, steps, long))
other = next(k for k in c if k != lead); print('the same hook given to', other, '| in place', *count(c[lead], m, tol), '| other tracks', anywhere(list(zip(q['ticks'], q['keys'])), steps, long))

print('\nEvery registered step with a chart score of 90 or more, at any time (the ledger as it is today):')
tally, notes = {}, []
for s, r in rows.items():
    if not r['chart'] or float(r['chart']) < 90: continue
    m = json.load(open(F + 'hookmaps/maps/' + r['id'] + '.json', encoding='utf-8')); path = F + 'ledger/' + r['store'] + '/song.mid'
    if m['status'] != 'mapped' or not os.path.exists(path): k = 'no hook in the map' if m['status'] != 'mapped' else 'no file'
    else:
        ppq, c = lines(path, r['midi_sha256']); a = count(c.get(m['lead_track'], []), m, ppq // 8); k = 'all kept' if not a[2] else 'none kept' if a[2] == sum(a) else 'some kept'
        if k != 'none kept': notes.append((s, r['kind'], r['utc'], a))
    tally[k] = tally.get(k, 0) + 1
print(tally, notes[:20])
