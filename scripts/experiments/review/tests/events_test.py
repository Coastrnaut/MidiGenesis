"""`midigenesis events` and `events pair`: stable note ids on exported bytes, and the Python mirror agrees with them.
Fixture: an octave move, a +1-tick nudge, an ambiguous chord, an added and a removed note, a velocity change."""
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

folder = Path(sys.argv[1]).resolve()
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import review_evidence as ev

cli = folder/"midigenesis.exe"


def track(name, notes):
    events = [(0, b"\xff\x03" + bytes([len(name)]) + name.encode())]
    for tick, key, vel in notes:
        events += [(tick, bytes([0x90, key, vel])), (tick + 100, bytes([0x80, key, 0]))]
    data, now = b"", 0
    for tick, body in sorted(events, key=lambda e: e[0]):
        d, out = tick - now, [(tick - now) & 0x7F]
        d >>= 7
        while d:
            out.insert(0, 0x80 | d & 0x7F)
            d >>= 7
        data += bytes(out) + body
        now = tick
    return b"MTrk" + struct.pack(">I", len(data) + 4) + data + b"\x00\xff\x2f\x00"


def smf(lead, pad):
    return b"MThd" + struct.pack(">IHHH", 6, 1, 2, 480) + track("Lead", lead) + track("Pad", pad)


A = smf([(0, 60, 90), (480, 62, 90), (960, 64, 90), (960, 67, 90), (1440, 69, 90)], [(0, 48, 70), (0, 48, 70)])
B = smf([(0, 72, 90), (481, 62, 90), (960, 65, 90), (960, 68, 90), (1920, 71, 90)], [(0, 48, 50), (0, 48, 70)])
with tempfile.TemporaryDirectory() as tmp:
    a, b = Path(tmp)/"a.mid", Path(tmp)/"b.mid"
    a.write_bytes(A)
    b.write_bytes(B)
    run = lambda *args: json.loads(subprocess.check_output([cli, "events", *map(str, args), "--json"]))
    ea, eb = run(a), run(b)
    assert ea["schema"] == "mg.events/1" and ea["midi_sha256"] == hashlib.sha256(A).hexdigest() and ea["notes"] == 7
    assert run(a) == ea                                                                     # byte-stable
    mine = ev.note_events(A)
    assert [e["id"] for e in ea["events"]] == [e["id"] for e in mine], "Python mirror ids differ"
    assert [(e["onset"], e["end"], e["pitch"], e["velocity"], e["channel"], e["occurrence"]) for e in ea["events"]] == \
        [(e["onset"], e["end"], e["pitch"], e["velocity"], e["channel"], e["occurrence"]) for e in mine]
    assert len({e["id"] for e in ea["events"]}) == 7                                        # doubled pad note: occurrence 0, 1
    p = run("pair", a, b)
    assert p["schema"] == "mg.events.pair/1" and p["tolerance"] == 2
    byid_a = {e["id"]: e for e in ea["events"]}
    byid_b = {e["id"]: e for e in eb["events"]}
    kinds = sorted((byid_a[x["a"]]["pitch"], byid_b[x["b"]]["pitch"], x["kind"], x["velocity_changed"]) for x in p["pairs"])
    assert kinds == [(48, 48, "exact", False), (48, 48, "exact", True), (60, 72, "register", False),
                     (62, 62, "onset", False)], kinds
    assert sorted(e["pitch"] for e in p["unresolved"]["a"]) == [64, 67, 69]                # chord ambiguous, 69 removed
    assert sorted(e["pitch"] for e in p["unresolved"]["b"]) == [65, 68, 71]                # 71 added
    assert p["counts"]["unresolved_a"] == 3 and p["counts"]["unresolved_b"] == 3
    # The Python mirror pairs exactly as the CLI does.
    pairs, ua, ub = ev.pair_events(mine, ev.note_events(B))
    mb = ev.note_events(B)
    assert sorted((mine[i]["id"], mb[j]["id"], k) for j, (i, k) in pairs.items()) == \
        sorted((x["a"], x["b"], x["kind"]) for x in p["pairs"])
    assert run("pair", a, b, "--tolerance", "0")["counts"].get("onset", 0) == 0
    assert subprocess.run([cli, "events", "pair", a, b, "--tolerance", "x"], capture_output=True).returncode == 2
print("events_test: OK")
