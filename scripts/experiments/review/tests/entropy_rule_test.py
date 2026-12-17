"""MG-3640 (owner decision 160): E1 lead interval entropy on synthetic MIDI, its fail and pass fixtures, and the
registration order that decides whether it blocks (built-in list, --grandfathered file, step.json, default new).

  python -I -B entropy_rule_test.py --bin-dir DIR   (DIR holds mg_evidence with review-serve)
"""
import json
from pathlib import Path
import struct
import sys
import tempfile

here = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(here))
import accept                      # noqa: E402
import review_evidence as ev       # noqa: E402


def track(name, notes, channel=0):
    """One MTrk with a name and one-tick notes (as in register_test.py)."""
    events = [(0, b"\xff\x03" + bytes([len(name)]) + name.encode())]
    for tick, key in notes:
        events += [(tick, bytes([0x90 | channel, key, 100])), (tick + 1, bytes([0x80 | channel, key, 0]))]
    data, now = b"", 0
    for tick, body in sorted(events, key=lambda e: e[0]):
        d, out = tick - now, [(tick - now) & 0x7F]
        d >>= 7
        while d:
            out.insert(0, 0x80 | d & 0x7F)
            d >>= 7
        data += bytes(out) + body
        now = tick
    data += b"\x00\xff\x2f\x00"
    return b"MTrk" + struct.pack(">I", len(data)) + data


def smf(*tracks):
    return b"MThd" + struct.pack(">IHHH", 6, 1, len(tracks), 480) + b"".join(tracks)

LEAD = "15 Organ"


def song(lead, bass=(40, 40, 40)):
    """lead: a list of (tick, key) notes or of keys one beat apart."""
    notes = [n if isinstance(n, tuple) else (i * 480, n) for i, n in enumerate(lead)]
    return smf(track("08 Bass", [(i * 480, k) for i, k in enumerate(bass)]), track(LEAD, notes))


O = song([60, 62, 65, 60, 67, 64, 72, 60])           # intervals 2 3 5 7 3 8 12: six sizes
FLAT = song([60, 62, 60, 62, 60, 62, 60, 62])        # every interval 2: entropy 0
NEAR = song([60, 62, 65, 60, 67, 64, 72, 60, 62])    # one more 2: 2.5 bits against O's 2.52

# The measure: top note per onset, rests ignored, absolute semitones, bits.
iv, onsets = ev.lead_intervals(O, LEAD)
assert (iv, onsets) == ([2, 3, 5, 7, 3, 8, 12], 8), iv
assert ev.interval_entropy([0, 0, 2, 2]) == 1.0 and ev.interval_entropy([5]) == 0.0 and ev.interval_entropy([]) is None
chord = song([(0, 60), (0, 64), (0, 67), (480, 62), (5000, 59), (5000, 55)])    # chords keep the top; a long rest
assert ev.lead_intervals(chord, LEAD) == ([5, 3], 3)
assert ev.lead_intervals(O, "08 Bass") == ([0, 0], 3) and ev.lead_intervals(O, "no such lane") == ([], 0)

# Fail fixture: the lead collapses to one interval, far more than 0.2 bits below O.
r = ev.entropy_check(FLAT, O, LEAD)
assert r["outcome"] == "fail" and r["codes"] == ["e1_entropy_drop"] and r["blocking"] and r["blocking_mode"]
assert r["final"]["entropy"] == 0.0 and r["delta"] < -0.2 and r["rule"]["log_base"] == 2
# Grandfathered (not a new step) or report-only: the same failure is reported and never blocks.
assert not ev.entropy_check(FLAT, O, LEAD, new_step=False)["blocking"]
ro = ev.entropy_check(FLAT, O, LEAD, dict(report_only=True))
assert ro["outcome"] == "fail" and not ro["blocking"] and not ro["blocking_mode"]
# Pass fixtures: the same lead, and a small change.
assert ev.entropy_check(O, O, LEAD)["outcome"] == "pass" and ev.entropy_check(O, O, LEAD)["delta"] == 0.0
near = ev.entropy_check(NEAR, O, LEAD)
assert near["outcome"] == "pass" and -0.2 <= near["delta"] < 0 and near["codes"] == [], near
# A drop of exactly the limit passes (the delta is rounded to 12 decimals before the comparison).
drop = -ev.entropy_check(FLAT, O, LEAD)["delta"]
assert ev.entropy_check(FLAT, O, LEAD, dict(max_drop=drop))["outcome"] == "pass"
assert ev.entropy_check(FLAT, O, LEAD, dict(max_drop=drop - 1e-9))["outcome"] == "fail"
# Fewer than two onsets on a side: unmeasured, never blocking.
um = ev.entropy_check(song([60]), O, LEAD)
assert um["outcome"] == "unmeasured" and um["codes"] == ["e1_unmeasured"] and not um["blocking"] and um["delta"] is None

# Registration order (FR-3): built-in list, then --grandfathered, then step.json beside the final MIDI, else new.
with tempfile.TemporaryDirectory() as tmp:
    folder = Path(tmp)
    mid = folder / "song.mid"
    mid.write_bytes(FLAT)
    digest = ev.file_hash(mid)
    reg = lambda final, listed=(): accept.registration(final, mid, listed)
    assert reg({"id": "057-s005"})["source"] == "builtin_list" and reg({"id": "057-s005"})["status"] == "grandfathered"
    assert set(accept.GRANDFATHERED) == {"057-s005", "075-s003", "076-s008", "103-s006", "133-s018", "137-s025",
                                         "148-s006", "169-s004"}
    assert reg({"id": "200-s001"}, ("200-s001",))["source"] == "grandfathered_file"
    none = reg({"id": "200-s001"})
    assert (none["status"], none["source"], none["note"]) == ("new", "default_new", "no step.json beside the final MIDI")
    assert reg({})["status"] == "new" and reg({})["step"] is None                      # no id and no record: new

    def record(**kw):
        (folder / "step.json").write_text(json.dumps(dict(dict(step="200-s001", midi_sha256=digest,
                                                               utc="2026-12-17T03:00:00Z"), **kw)), encoding="utf-8")
    record()
    old = reg({"id": "200-s001"})
    assert (old["status"], old["source"], old["utc"]) == ("grandfathered", "step_record", "2026-12-17T03:00:00Z")
    record(utc=accept.E1_SINCE)                                                       # at the instant: grandfathered
    assert reg({"id": "200-s001"})["status"] == "grandfathered"
    record(utc="2026-12-17T17:00:01Z")                                                # after: new
    assert (reg({"id": "200-s001"})["status"], reg({"id": "200-s001"})["source"]) == ("new", "step_record")
    assert reg({})["step"] == "200-s001" and reg({})["status"] == "new"               # the id comes from the record
    assert reg({"id": "200-s001"}, ("200-s001",))["source"] == "grandfathered_file"   # the list wins over the record
    record(midi_sha256="0" * 64)                                                      # another MIDI: ignored
    m = reg({"id": "200-s001"})
    assert (m["status"], m["source"], m["note"]) == ("new", "default_new", "step.json does not match the final pair")
    record(step="200-s002")                                                           # another step: ignored
    assert reg({"id": "200-s001"})["note"] == "step.json does not match the final pair"
    record(step="057-s005", utc="2026-12-18T00:00:00Z")                               # built-in list beats a late record
    assert reg({})["source"] == "builtin_list"
    for bad in ("yesterday", None, "2026-12-17 03:00:00"):
        record(utc=bad)
        b = reg({"id": "200-s001"})
        assert (b["status"], b["note"]) == ("new", "step.json utc missing or malformed"), bad
    (folder / "step.json").write_text("{not json", encoding="utf-8")
    assert reg({"id": "200-s001"})["note"] == "step.json unreadable"

# Rule hashes: every rule listed by id with its source hash; the file hashes are the files' own.
h = accept.rule_hashes(accept.rule_modes(e1_blocking=True))
assert [r["id"] for r in h["rules"]] == sorted(accept.rule_table()) and h["files"]["accept.py"] == ev.file_hash(
    here / "accept.py") and h["files"]["review_evidence.py"] == ev.file_hash(here / "review_evidence.py")
e1 = next(r for r in h["rules"] if r["id"] == "E1")
assert e1["functions"] == ["review_evidence.lead_intervals", "review_evidence.interval_entropy",
                           "review_evidence.entropy_check", "accept.registration"] and e1["blocking_mode"] is True
import inspect   # noqa: E402
text = "\n".join(inspect.getsource(f) for f in (ev.lead_intervals, ev.interval_entropy, ev.entropy_check,
                                                accept.registration))
assert e1["code_sha256"] == ev.bytes_hash(text.encode("utf-8")) and len(e1["code_sha256"]) == 64
silent = next(r for r in h["rules"] if r["id"] == "silent_140")
assert not silent["enabled"] and not silent["blocking_mode"]
assert next(r for r in accept.rule_hashes(accept.rule_modes(keymap={}))["rules"] if r["id"] == "silent_140")["enabled"]
assert next(r for r in h["rules"] if r["id"] == "hook_161") == dict(
    next(r for r in h["rules"] if r["id"] == "hook_161"), enabled=False, blocking_mode=False,
    functions=["review_evidence.lead_top_line", "review_evidence.hook_survival"])

# Hook survival (decisions 161 and 163), report only: Music's frozen map format, two occurrences of a 3-note hook.
HOOK = song([60, 64, 67, 50, 60, 64, 67, 50])                   # the hook 60 64 67 at beats 0 and 4
o_sha = "a" * 64
hmap = dict(id="900", status="mapped", o_midi_sha256=o_sha, lead_track=LEAD, hook_intervals=[4, 3], occurrences=[
    dict(bar=1, beat=1.0, ticks=[0, 480, 960], keys=[60, 64, 67]), dict(bar=2, beat=1.0, ticks=[1920, 2400, 2880], keys=[60, 64, 67])])
full = ev.hook_survival(hmap, HOOK, o_sha)
assert (full["survival"], full["exact"], full["label"], full["lost"]) == (1.0, 2, None, 0), full
moved = ev.hook_survival(hmap, song([60, 64, 67, 50, 62, 66, 69, 50]), o_sha)      # second statement up a tone
assert (moved["survival"], moved["exact"], moved["transposed"]) == (1.0, 1, 1)
half = ev.hook_survival(hmap, song([60, 64, 67, 50, 60, 62, 67, 50]), o_sha)       # second statement broken
assert (half["survival"], half["lost"], half["label"]) == (0.5, 1, None) and half["lost_at"][0].startswith("bar 2 beat 1.0")
nudged = ev.hook_survival(hmap, song([(0, 60), (500, 64), (960, 67), (1920, 60), (2400, 64), (2940, 67)]), o_sha)
assert nudged["survival"] == 1.0                                 # within +-PPQ/8 (60 ticks)
gone = ev.hook_survival(hmap, FLAT, o_sha)
assert (gone["survival"], gone["label"], gone["lost"]) == (0.0, "lead/hook replaced", 2) and ev.HOOK_LABEL == gone["label"]
other = ev.hook_survival(hmap, HOOK, "b" * 64)
assert (other["status"], other["survival"], other["label"]) == ("map_mismatch", None, None)
assert ev.hook_survival(dict(hmap, status="unknown", reason="no hook"), HOOK, o_sha)["reason"] == "no hook"
assert ev.hook_survival(dict(hmap, occurrences=[]), HOOK, o_sha)["survival"] is None
print("entropy_rule_test: OK")
