"""MIDI parity of the delivered 400 songs, read again with a small reader of our own (read only).

    python -I parity.py

Compares each delivered MIDI file with the file that the parity run of 2026-12-17 built from the chart. Then plants
faults in copies held in memory and asks the run's own rule ("credit text only", "conductor only") and this reader.
"""
import collections, csv, json, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from midi_events import tracks
T = 'C:/GIT/MidiGenesis-tmp/'
SONGS = T + 'f-programme/parity400b/parity-400.songs/'
REPORT = T + 'f-programme/parity400b/parity-400.json'
META = {1: 'text', 2: 'copyright', 3: 'track name', 5: 'lyric', 6: 'marker', 0x2f: 'end of track', 0x51: 'tempo', 0x58: 'metre', 0x59: 'key'}


def delivered(folder, number, chart):
    """The MIDI file beside the chart that the run used. Funk got a new version on 18 December, so "the newest" is no longer it."""
    want = open(chart, 'rb').read()
    for place in (folder, T + 'funk/old-v3-from-out/' + number):
        if not os.path.isdir(place): continue
        for name in sorted(os.listdir(place)):
            m = re.fullmatch(r'source(?:-v(\d+))?\.txt', name)
            if m and open(place + '/' + name, 'rb').read() == want:
                end = ' - v%s.mid' % m.group(1) if m.group(1) else '.mid'
                mids = [x for x in os.listdir(place) if x.endswith(end) and (m.group(1) or not re.search(r' - v\d+\.mid$', x))]
                if len(mids) == 1: return place + '/' + mids[0]


def seconds(ppq, trk):
    """Start of every note in seconds, from the file's own tempo marks."""
    marks = sorted((t, int.from_bytes(e[2:], 'big')) for tr in trk for t, e in tr if e[:2] == b'\xff\x51')
    out = []
    for tr in trk:
        k, tick, sec, us = 0, 0, 0.0, 500000
        for t, e in tr:
            while k < len(marks) and marks[k][0] <= t: sec += (marks[k][0] - tick) * us / ppq / 1e6; tick, us = marks[k]; k += 1
            if e[0] >> 4 == 9 and e[2]: out.append(sec + (t - tick) * us / ppq / 1e6)
    return sorted(out)


def judge(a, b):
    """The run's rule: the same, credit text only, conductor only, or other."""
    if a == b: return 'same bytes'
    (pa, ta), (pb, tb) = tracks(a), tracks(b)
    drop = lambda tr: [(t, e) for t, e in tr if e[:2] != b'\xff\x01']
    if pa != pb or ta[1:] != tb[1:]: return 'other'
    return 'credit text only' if drop(ta[0]) == drop(tb[0]) else 'conductor only'


def names(ta, tb):
    """Which kinds of conductor event differ."""
    a, b = collections.Counter(ta), collections.Counter(tb)
    return sorted({META.get(e[1], hex(e[1])) if e[0] == 0xff else 'channel' for _, e in (a - b) + (b - a)} - {'text'}) or ['order only']


rows = {(r['profile'], r['number']): r for r in json.load(open(REPORT, encoding='utf-8'))['rows']}
print('recorded states of the 400:', dict(collections.Counter((k[0], r['recorded']['state']) for k, r in rows.items())))
print('judged today:', dict(collections.Counter((k[0], r['rejudged']['state']) for k, r in rows.items())))
example = {}
for album in ('funk', 'industrial'):
    count, kinds, texts, hard, gap, moved, disagree = (collections.Counter() for _ in range(7))
    for row in csv.DictReader(open(T + album + '/cli/status.tsv', encoding='utf-8'), delimiter='\t', quoting=csv.QUOTE_NONE):
        folder = row['folder']; mine = SONGS + album + '/' + row['number'] + '/attempt-1/song.mid'
        assert not re.search('holdout|steer', folder, re.I)
        if not os.path.isdir(folder): count['no folder now'] += 1; continue
        if not os.path.exists(mine): count['not built'] += 1; continue
        file = delivered(folder, row['number'], os.path.dirname(mine) + '/chart.mgchart')
        if not file: count['no file with this chart now'] += 1; continue
        a, b = open(file, 'rb').read(), open(mine, 'rb').read()
        v = judge(a, b); count[v] += 1
        told = rows[(album, row['number'])]; said = 'credit text only' if 'midi_credit_text_only' in told['notes'] else 'conductor only' if 'midi_conductor_only' in told['notes'] else 'same bytes' if told['midi_equal'] else 'other'
        if said != v: disagree[(said, v)] += 1
        (pa, ta), (pb, tb) = tracks(a), tracks(b)
        for name, tr in (('delivered', ta[0]), ('rebuilt', tb[0])):
            for t, e in tr:
                if e[:2] == b'\xff\x01': texts[(name, re.sub(r'\d+', 'N', e[2:].decode('utf-8', 'replace'))[:70])] += 1
        if v == 'conductor only':
            kinds['+'.join(names(ta[0], tb[0]))] += 1
            x, y = seconds(pa, ta), seconds(pb, tb); d = max(abs(p - q) for p, q in zip(x, y)); moved['notes start at other times' if d > 0.001 else 'same start times'] += 1; gap['max'] = max(gap['max'], round(d, 3))
        hard['songs with more than one tempo mark'] += sum(e[:2] == b'\xff\x51' for _, e in tb[0]) > 1
        hard['songs with a metre change'] += sum(e[:2] == b'\xff\x58' for _, e in tb[0]) > 1
        hard['songs with bends'] += any(e[0] >> 4 == 14 for tr in tb for _, e in tr); hard['songs with controllers'] += any(e[0] >> 4 == 11 for tr in tb for _, e in tr)
        example.setdefault((album, v), (a, b))
    print('\n==', album); print('verdicts:', dict(count)); print('against the report:', dict(disagree) or 'no difference')
    print('conductor events that differ:', dict(kinds)); print('timing in seconds:', dict(moved), dict(gap)); print('hard cases:', dict(hard)); print('conductor text:', texts.most_common(8))

print('\n== planted faults, one song of each verdict')
def join(ppq, trk):
    def var(v):
        out = [v & 127]; v >>= 7
        while v: out.append(v & 127 | 128); v >>= 7
        return bytes(reversed(out))
    out = b'MThd' + struct.pack('>IHHH', 6, 1, len(trk), ppq)
    for tr in trk:
        body, last = b'', 0
        for t, e in tr:
            body += var(t - last) + (e[:2] + var(len(e) - 2) + e[2:] if e[0] == 0xff else e if e[0] != 0xf0 else e[:1] + var(len(e) - 1) + e[1:]); last = t
        out += b'MTrk' + struct.pack('>I', len(body)) + body
    return out
for key, (a, b) in example.items():
    p, trk = tracks(b); assert judge(a, join(p, trk)) in (key[1], 'credit text only')
    def plant(change):
        t2 = [list(tr) for tr in trk]; change(t2); return judge(a, join(p, t2))
    def pitch(t):
        for tr in t[1:]:
            for i, (k, e) in enumerate(tr):
                if e[0] >> 4 == 9 and e[2]: tr[i] = (k, bytes([e[0], e[1] ^ 1, e[2]])); return
    def tempo(t):
        i = next(i for i, (k, e) in enumerate(t[0]) if e[:2] == b'\xff\x51'); t[0][i] = (t[0][i][0], b'\xff\x51' + (int.from_bytes(t[0][i][1][2:], 'big') * 2).to_bytes(3, 'big'))
    def text(t): t[0].insert(0, (0, b'\xff\x01wrong composer'))
    print(key, '| one pitch:', plant(pitch), '| half tempo:', plant(tempo), '| wrong credit:', plant(text))
