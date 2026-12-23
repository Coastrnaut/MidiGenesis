"""Row 13: bar of the lead's first note and of the first chorus in the recorded paid songs, read from the MIDI files only.
python -I -X utf8 lead_entry.py [--selftest] > lead-entry.tsv      (summary on stderr)
Lead = a track whose name has lead, melody, vocal, vox or theme. Chorus = first marker with chorus, drop, hook or refrain."""
import collections, glob, hashlib, re, statistics, struct, sys

OUT = 'C:/GIT/MidiGenesis-out/'
LEAD = re.compile(r'lead|melod|vocal|vox|theme', re.I)
CHORUS = re.compile(r'(?<!pre)(?<!pre[-_ ])(chorus|drop|hook|refrain)', re.I)


def number(b, i):
    v = 0
    while True:
        c = b[i]
        i += 1
        v = v << 7 | c & 127
        if c < 128:
            return v, i


def read(b):
    """ticks per quarter, [(tick, numerator, denominator)], [(tick, marker)], [(track name, first note tick, last tick)]"""
    i, tpq, metres, marks, tracks = 8 + struct.unpack('>I', b[4:8])[0], struct.unpack('>H', b[12:14])[0], [], [], []
    while i + 8 <= len(b):
        k, t, status, first, name = i + 8, 0, 0, None, ''
        end = k + struct.unpack('>I', b[i + 4:i + 8])[0]
        while k < end:
            d, k = number(b, k)
            t += d
            if b[k] == 0xFF:
                kind = b[k + 1]
                n, q = number(b, k + 2)
                data, k = b[q:q + n], q + n
                if kind == 3:
                    name = data.decode('utf8', 'replace')
                elif kind == 6:
                    marks.append((t, data.decode('utf8', 'replace')))
                elif kind == 0x58:
                    metres.append((t, data[0], 2 ** data[1]))
            elif b[k] in (0xF0, 0xF7):
                n, q = number(b, k + 1)
                k = q + n
            else:
                if b[k] >= 128:
                    status, k = b[k], k + 1
                size = 1 if status >> 4 in (12, 13) else 2
                if status >> 4 == 9 and b[k + 1] and first is None:
                    first = t
                k += size
        tracks.append((name, first, t))
        i = end
    return tpq, metres or [(0, 4, 4)], marks, tracks


def bar(tick, tpq, metres):
    """1-based bar of a tick, metre changes counted"""
    metres = sorted(metres)
    if metres[0][0] > 0:
        metres = [(0, 4, 4)] + metres
    n = 0
    for (at, num, den), nxt in zip(metres, metres[1:] + [(None, 0, 0)]):
        size = tpq * 4 * num / den
        if nxt[0] is None or tick < nxt[0]:
            return n + int((tick - at) // size) + 1
        n += round((nxt[0] - at) / size)


def song(b):
    tpq, metres, marks, tracks = read(b)
    leads = [t[1] for t in tracks if LEAD.search(t[0]) and t[1] is not None]
    chorus = [t for t, m in sorted(marks) if CHORUS.search(m)]
    last = bar(max(max(t[2] for t in tracks) - 1, 0), tpq, metres)
    return bar(min(leads), tpq, metres) if leads else None, bar(chorus[0], tpq, metres) if chorus else None, last, len(marks)


def selftest():
    def track(events):
        body = b''.join(events) + b'\x00\xff\x2f\x00'
        return b'MTrk' + struct.pack('>I', len(body)) + body
    def var(n):
        out = [n & 127]
        while n := n >> 7:
            out.append(n & 127 | 128)
        return bytes(reversed(out))
    def meta(d, kind, data):
        return var(d) + bytes([0xFF, kind, len(data)]) + data
    q = 480
    three = meta(0, 0x58, bytes([3, 2, 24, 8]))
    head = b'MThd' + struct.pack('>IHHH', 6, 1, 2, q)
    note = lambda d: var(d) + b'\x90\x3c\x50' + var(10) + b'\x90\x3c\x00'
    planted = head + track([three, meta(4 * 3 * q, 6, b'PRECHORUS'), meta(3 * q, 6, b'CHORUS1')]) + track([meta(0, 3, b'LEAD'), note(8 * 3 * q)])
    assert song(planted)[:2] == (9, 6), song(planted)  # the lead enters in bar 9 of a song in 3/4; the prechorus is no chorus
    none = head + track([three]) + track([meta(0, 3, b'BASS'), note(0)])
    assert song(none)[:2] == (None, None)
    change = [(0, 4, 4), (4 * 4 * q, 3, 4)]
    assert bar(4 * 4 * q + 3 * q, q, change) == 6 and bar(0, q, change) == 1
    print('selftest ok')


def main():
    seen, per = set(), collections.defaultdict(list)
    print('lane\tfile\tlead_bar\tchorus_bar\tbars')
    for lane in ('rp031', 'rc1-supp', 'midi', 'midi-production'):
        for f in sorted(glob.glob(OUT + lane + '/**/*.mid', recursive=True)):
            f = f.replace('\\', '/')
            if re.search('holdout|steer|blind', f, re.I):
                continue
            b = open(f, 'rb').read()
            h = hashlib.sha256(b).hexdigest()
            if h in seen:
                continue
            seen.add(h)
            lead, chorus, bars, marks = song(b)
            per[lane].append((lead, chorus, bars, marks))
            print('\t'.join([lane, f[len(OUT):], str(lead or ''), str(chorus or ''), str(bars)]))
    for lane, rows in per.items():
        both = [r for r in rows if r[0] and r[1]]
        lead = sorted(r[0] for r in rows if r[0])
        say = [f'{lane}: different files {len(rows)}, with markers {sum(r[3] > 0 for r in rows)}, with a lead track {len(lead)}, with a chorus {sum(bool(r[1]) for r in rows)}']
        if both:
            say.append(f'lead bar median {statistics.median(lead)}, 90th percentile {lead[int(.9 * (len(lead) - 1))]}, latest {lead[-1]}; '
                       f'chorus bar median {statistics.median(r[1] for r in both)}; lead first heard before the chorus {sum(r[0] < r[1] for r in both)}, '
                       f'in or after its first bar {sum(r[0] >= r[1] for r in both)} of {len(both)}')
        print('; '.join(say), file=sys.stderr)


selftest() if '--selftest' in sys.argv else main()
