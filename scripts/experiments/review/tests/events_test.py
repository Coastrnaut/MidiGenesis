"""`midigenesis events` and `events pair`: stable note ids on exported bytes, and the Python mirror agrees with them.
Fixture: an octave move, a +1-tick nudge, an ambiguous chord, an added and a removed note, a velocity change.
R8-9: planted re-pitch ties label alike in accept.py and the review runner (both through pair_events)."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

folder = Path(sys.argv[1]).resolve()
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import review_evidence as ev
import accept
import chart_review
import experiment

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
    assert ea["schema"] == "mg.events/1" and ea["midi_sha256"] == ev.bytes_hash(A) and ea["notes"] == 7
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

# R8-9: re-pitch ties. match_cost settles a tie by onset order, so the runner read "171-none" while accept.py's
# pair_events left the same notes unpaired and read "171-add-remove". Both now label through pair_events, and an
# unresolved tie with equal counts on both sides is "171-ambiguous". Planted shapes only (no private charts).
def scope_notes(notes):
    return [dict(start=t, duration=100, pitch=k, velocity=v) for t, k, v in notes]


def runner_label(parent, child):
    """The review runner's label from per-lane scope changes (removed and added notes) of the same edit."""
    changes = []
    for lane, (old, new) in enumerate(zip(parent, child)):
        gone = [n for n in old if n not in new]
        came = [n for n in new if n not in old]
        changes.append(dict(lane=["Lead", "Pad"][lane], section=1, removed=scope_notes(gone), added=scope_notes(came)))
    return chart_review.review_label(changes), changes


shapes = {
    # 076-s008: a two-note chord re-voiced in place at one onset (2 removed, 2 added, same onset).
    "076-s008": (([(0, 60, 90), (480, 64, 90), (480, 67, 90)], [(0, 48, 70)]),
                 ([(0, 60, 90), (480, 65, 90), (480, 69, 90)], [(0, 48, 70)]), 2),
    # 133-s018: a triad re-pitched on the lead and a dyad re-pitched on the pad, both at shared onsets.
    "133-s018": (([(0, 60, 90), (0, 64, 90), (0, 67, 90)], [(960, 48, 70), (960, 55, 70)]),
                 ([(0, 62, 90), (0, 65, 90), (0, 69, 90)], [(960, 50, 70), (960, 57, 70)]), 5),
    # 137-s025: a doubled (unison) note re-pitched into two voices, beside an untouched note.
    "137-s025": (([(0, 60, 90), (480, 62, 90), (480, 62, 90)], [(0, 48, 70)]),
                 ([(0, 60, 90), (480, 63, 90), (480, 66, 90)], [(0, 48, 70)]), 2),
}
for name, (parent, child, tied) in shapes.items():
    a_raw, b_raw = smf(*parent), smf(*child)
    got = accept.category(b_raw, a_raw)
    mine, changes = runner_label(parent, child)
    want = dict(category=ev.CATEGORY_AMBIGUOUS, added=0, removed=0, ambiguous=tied)
    assert got == want, (name, got)
    assert mine == got, (name, mine, got)                                      # one rule in both places
    old = [chart_review.match_cost(c["removed"], c["added"]) for c in changes]  # the old runner rule settled the tie
    assert sum(c["added"] + c["removed"] for c in old) == 0 and sum(c["ambiguous_matches"] for c in old) > 0, name
    _, ua, ub = ev.pair_events(ev.note_events(a_raw), ev.note_events(b_raw))
    assert len(ua) == len(ub) == tied, (name, ua, ub)                          # pair_events leaves the tie unpaired

# Controls: an unequal group at one onset is a definite removal; a tie beside a real addition is add-remove with the
# tie still counted; no change at all stays "171-none".
for parent, child, want in (
        (([(480, 64, 90), (480, 67, 90), (480, 71, 90)], []), ([(480, 65, 90), (480, 69, 90)], []),
         dict(category=ev.CATEGORY_ADD_REMOVE, added=2, removed=3, ambiguous=0)),
        (([(480, 64, 90), (480, 67, 90)], []), ([(480, 65, 90), (480, 69, 90), (1440, 72, 90)], []),
         dict(category=ev.CATEGORY_ADD_REMOVE, added=1, removed=0, ambiguous=2)),
        (([(0, 60, 90)], [(0, 48, 70)]), ([(0, 60, 90)], [(0, 48, 70)]),
         dict(category=ev.CATEGORY_NONE, added=0, removed=0, ambiguous=0))):
    got = accept.category(smf(*child), smf(*parent))
    assert got == want and runner_label(parent, child)[0] == got, (got, runner_label(parent, child)[0])
assert ev.category_181_record(0, 0, 2)["category"] == "171-ambiguous" and ev.category_181_record(1, 0, 2)["category"] == "171-add-remove"
assert experiment.GUARDS_NOT_RUN == "guards: not run in the runner (credit needs accept.py)"
print("events_test: OK")
