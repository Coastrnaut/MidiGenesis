"""Shared helpers for the RP-398 and RP-400 fixtures: a hand-written song, a small MIDI reader, a program starter."""
import collections, hashlib, json, os, pathlib, shutil, subprocess

BIN = pathlib.Path("C:/GIT/MidiGenesis-tmp/studio-5a4c65af3e/bin")
WORK = pathlib.Path("C:/GIT/MidiGenesis-tmp/research-r/chk-r79")
ENV = dict(os.environ, QT_QPA_PLATFORM="offscreen", MIDIGENESIS_CONSENT_STORE=str(WORK / "consent.json"))


def start(program, *args):
    return subprocess.Popen([str(BIN / program), *map(str, args)], stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                            stdin=subprocess.DEVNULL, env=ENV, cwd=WORK)


def run(program, *args):
    """Exit code and all text that the program shows."""
    p = start(program, *args)
    out, err = p.communicate(timeout=60)
    return p.returncode, (out + err).decode("utf-8", "replace").replace("\r", "")


def fresh(name):
    path = WORK / name
    assert path.parent == WORK
    shutil.rmtree(path, ignore_errors=True)
    path.mkdir(parents=True)
    return path


def song(**changes):
    """Eight bars of 4/4, two tracks, verse and chorus. Note: [id, start, length, pitch, loudness, release, locked, sign]."""
    piano = [[10 + i, i * 960, 480, 60 + i % 5, 80, 0, False, ""] for i in range(32)]
    bass = [[60 + i, i * 1920, 960, 36 + i % 3, 90, 0, False, ""] for i in range(16)]

    def track(number, name, role, channel, notes):
        return {"id": number, "name": name, "role": role, "channel": channel, "program": 0, "engine": "", "locked": False,
                "muted": False, "solo": False, "notes": notes, "controls": []}

    def section(label, first):
        return {"label": label, "type": label, "startBar": first, "bars": 4, "energy": 0.5, "tension": 0.5, "locked": False}

    s = {"schema": "midigenesis.composition", "schemaVersion": 1, "title": "Fixture", "seed": 0, "nextId": 100,
         "key": {"tonic": 0, "scale": "major"}, "keyChanges": [], "chords": [], "motifs": [], "metadata": {},
         "time": {"ppq": 480, "meters": [{"bar": 0, "numerator": 4, "denominator": 4}],
                  "tempos": [{"tick": 0, "microsPerQuarter": 500000}]},
         "sections": [section("verse", 0), section("chorus", 4)],
         "tracks": [track(1, "piano", "piano", 0, piano), track(2, "bass", "bass", 1, bass)]}
    s.update(changes)
    return s


def write_project(path, s):
    body = json.dumps(s, indent=1).encode()
    head = {"contentSha256": hashlib.sha256(body).hexdigest(), "format": "midigenesis.project", "formatVersion": 1}
    path.write_bytes(json.dumps(head, separators=(",", ":")).encode() + b"\n" + body + b"\n")


def read_project(path):
    return json.loads(path.read_bytes().split(b"\n", 1)[1])


def midi(path):
    """Everything in a MIDI file: Counter of notes (track, start, length, key, loudness) and a list of all other events."""
    data = pathlib.Path(path).read_bytes()
    count, at = int.from_bytes(data[10:12], "big"), 14
    notes, other = collections.Counter(), []

    def number(i):
        value = 0
        while True:
            value = value << 7 | data[i] & 127
            i += 1
            if data[i - 1] < 128:
                return value, i

    for track in range(count):
        size = int.from_bytes(data[at + 4:at + 8], "big")
        i, end, tick, status, waiting = at + 8, at + 8 + size, 0, 0, {}
        while i < end:
            delta, i = number(i)
            tick += delta
            if data[i] >= 128:
                status, i = data[i], i + 1
            if status == 255:
                kind = data[i]
                length, i = number(i + 1)
                other.append((track, tick, "meta%02x" % kind, data[i:i + length].decode("latin-1") if kind < 16 else data[i:i + length].hex()))
                i += length
            elif status in (240, 247):
                length, i = number(i)
                other.append((track, tick, "sysex", data[i:i + length].hex()))
                i += length
            else:
                wide = status >> 4 not in (12, 13)
                a, b = data[i], data[i + 1] if wide else 0
                i += 1 + wide
                kind = status >> 4
                if kind == 9 and b:
                    waiting.setdefault((status & 15, a), []).append((tick, b))
                elif kind in (8, 9):
                    begin, loud = waiting[(status & 15, a)].pop(0)
                    notes[(track, begin, tick - begin, a, loud)] += 1
                else:
                    other.append((track, tick, {10: "polypressure", 11: "cc", 12: "program", 13: "pressure", 14: "bend"}[kind],
                                  (status & 15, a, b)))
        at = end
    return notes, other
