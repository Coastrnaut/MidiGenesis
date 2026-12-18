"""MG-3640 (owner decision 160): the E1 decision on the scorer's melody.interval_entropy values, its fail and pass
cases, hook survival (decisions 161 and 163) on synthetic MIDI, and the registration order that decides whether it blocks (built-in list, --grandfathered file, step.json, default new).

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


FLAT = song([60, 62, 60, 62, 60, 62, 60, 62])        # a lead stuck on one interval (used by the hook tests)

# E1 is the scorer's CHART term melody.interval_entropy (normalised, 0..1); the decision reads the two values.
import math   # noqa: E402
r = ev.entropy_check(0.2742488341, 0.8079991080)     # 148-s006 against O (Music's ent160: -0.5338)
assert r["outcome"] == "fail" and r["codes"] == ["e1_entropy_drop"] and r["blocking"] and r["blocking_mode"]
assert r["delta"] == round(0.2742488341 - 0.8079991080, 12) and r["rule"]["term"] == "melody.interval_entropy"
assert abs(r["final"]["bits"] - 0.2742488341 * math.log2(13)) < 1e-12 and r["delta_bits"] < r["delta"]
# Grandfathered (not a new step) or report-only: the same failure is reported and never blocks.
assert not ev.entropy_check(0.27, 0.81, new_step=False)["blocking"]
ro = ev.entropy_check(0.27, 0.81, dict(report_only=True))
assert ro["outcome"] == "fail" and not ro["blocking"] and not ro["blocking_mode"]
# Pass fixtures: equal, a rise, a small drop; a drop of exactly the limit passes (rounded to 12 decimals first).
assert ev.entropy_check(0.6, 0.6)["outcome"] == "pass" and ev.entropy_check(0.9, 0.6)["outcome"] == "pass"
assert ev.entropy_check(0.45, 0.6)["outcome"] == "pass" and ev.entropy_check(0.4, 0.6)["outcome"] == "pass"
assert ev.entropy_check(0.4, 0.6)["delta"] == -0.2 and ev.entropy_check(0.4 - 1e-9, 0.6)["outcome"] == "fail"
# The scorer reports the term unknown (a melody under five notes): unmeasured, never blocking.
for a, b in ((None, 0.6), (0.6, None), (None, None)):
    um = ev.entropy_check(a, b)
    assert um["outcome"] == "unmeasured" and um["codes"] == ["e1_unmeasured"] and not um["blocking"] and um["delta"] is None

# Registration order (FR-3, narrowed by decision 184): built-in list, then --grandfathered; everything else is new.
# step.json beside the final MIDI supplies the id and time (reported as registered_before_since), never grandfathering.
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
    assert (old["status"], old["source"], old["utc"], old["registered_before_since"]) == (
        "new", "step_record", "2026-12-17T03:00:00Z", True)                           # decision 184: early is still new
    record(utc=accept.E1_SINCE)                                                       # at the instant: still new
    assert reg({"id": "200-s001"})["status"] == "new" and reg({"id": "200-s001"})["registered_before_since"]
    record(utc="2026-12-17T17:00:01Z")                                                # after: new, reported late
    late = reg({"id": "200-s001"})
    assert (late["status"], late["source"], late["registered_before_since"]) == ("new", "step_record", False)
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
assert e1["functions"] == ["review_evidence.entropy_check", "accept.registration", "accept.suggest",
                           "accept.analyze_known", "accept.moving_intervals"] and e1["blocking_mode"] is True
import inspect   # noqa: E402
text = "\n".join(inspect.getsource(f) for f in (ev.entropy_check, accept.registration, accept.suggest,
                                                accept.analyze_known, accept.moving_intervals))
assert e1["code_sha256"] == ev.bytes_hash(text.encode("utf-8")) and len(e1["code_sha256"]) == 64
# Research r7 M3: the constants the rules read are hashed too; the list, a --grandfathered id or the cut-off change it.
assert h["constants"]["GRANDFATHERED"] == list(accept.GRANDFATHERED) and len(h["constants_sha256"]) == 64
assert h["constants_sha256"] == ev.fingerprint(accept.rule_constants())
assert accept.rule_hashes(accept.rule_modes(e1_blocking=True), ("200-s001",))["constants_sha256"] != h["constants_sha256"]
saved = accept.E1_SINCE
accept.E1_SINCE = "2026-12-17T18:00:00Z"
assert accept.rule_hashes(accept.rule_modes(e1_blocking=True))["constants_sha256"] != h["constants_sha256"]
accept.E1_SINCE = saved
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
# Decision 171: source lines may be added or removed; blocks are aligned against the recorded spans (parent numbering).
with tempfile.TemporaryDirectory() as tmp:
    par, fin = Path(tmp) / "p.txt", Path(tmp) / "f.txt"
    base = [b"A", b"B", b"C", b"D", b"E", b"F"]
    par.write_bytes(b"\n".join(base) + b"\n")

    def src(lines, spans):
        fin.write_bytes(b"\n".join(lines) + b"\n")
        return accept.source_bytes(fin, par, spans)
    assert src(base[:3] + [b"N"] + base[3:], [[3, 4]])["outside_spans"] == []          # inserted between 3 and 4
    assert src(base[:3] + [b"N"] + base[3:], [[5, 6]])["outside_spans"] == [3]         # inserted outside the spans
    assert src(base[:2] + base[3:], [[3, 3]])["outside_spans"] == []                   # line 3 removed, inside
    assert src(base[:2] + base[3:], [[5, 6]])["outside_spans"] == [3]
    assert src(base[:1] + [b"# note"] + base[1:], [[5, 6]])["outside_spans"] == []     # comment-only insertion
    assert src(base[:3] + [b"N", b"M"] + base[4:], [[4, 4]])["aligned"]["method"] == "difflib"
    assert "aligned" not in src(base[:3] + [b"X"] + base[4:], [[4, 4]])               # same count: the old path

# Decision 171 report: per-lane note counts and notes-per-bar against O.
lc = accept.lane_counts(song([60, 62, 64, 65, 67, 69, 71, 72]), song([60, 62, 64, 65]),
                        {LEAD: [0] * 8, "08 Bass": [0] * 3}, {LEAD: [0] * 4, "08 Bass": [0] * 3})
assert lc["lanes"][LEAD]["delta"] == 4 and lc["lanes"]["08 Bass"]["delta"] == 0 and lc["bars"]["o"] < lc["bars"]["cand"]
assert lc["lanes"][LEAD]["density_delta"] == 8 / lc["bars"]["cand"] - 4 / lc["bars"]["o"]
assert abs(accept.bars(song([60, 62, 64, 65])) - (3 * 480 + 1) / 1920) < 1e-12              # 4/4 by default

# Decision 168 fallback count: moving (non-zero) intervals of the top line.
with tempfile.TemporaryDirectory() as tmp:
    mf = Path(tmp) / "m.mid"
    mf.write_bytes(song([60, 60, 62, (1440, 62), (1440, 50), 64]))
    assert accept.moving_intervals(mf, LEAD) == 2 and accept.SHORT_LEAD == 24
# RG7 exempts lane 27 (funk's "27 Percussion pickup", FX on channel 13, sample keys like 06 and 07); 10 still guarded.
def lanes27(pickup, scratch):
    return smf(track("10 Scratch guitar", [(i * 480, k) for i, k in enumerate(scratch)]),
               track("27 Percussion pickup", [(i * 480, k) for i, k in enumerate(pickup)], 12))
o27 = lanes27([60, 62, 64, 65], [52, 55, 57, 59])
far27 = ev.register_check(lanes27([100, 102, 104, 105], [52, 55, 57, 59]), o27)
assert far27["codes"] == [] and not far27["blocking"] and "27 Percussion pickup" not in far27["lanes"]
far10 = ev.register_check(lanes27([60, 62, 64, 65], [92, 95, 97, 99]), o27)
assert "register_out_of_range" in far10["codes"] and far10["blocking"] and far10["flagged"] == ["10 Scratch guitar"]
assert "27" in ev.REGISTER_RULE["exempt_lane_codes"] and ev.HARMONY_RULE["exempt_lane_codes"] == ev.REGISTER_RULE["exempt_lane_codes"]
# Decision 184: the F29 aggregate's E1 column on planted rows. The grandfathered strict passes stay counted and read
# "grandfathered (E1 not applied)" even with a measured drop; new steps show pass, fail or unmeasured with the delta.
rule = dict(ev.E1_RULE)
planted = [("057-s005", dict(outcome="fail", delta=-0.318392857599, registration=dict(status="grandfathered"))),
           ("900-s001", dict(outcome="fail", delta=-0.25, registration=dict(status="new"), rule=rule)),
           ("901-s002", dict(outcome="pass", delta=-0.05, registration=dict(status="new"), rule=rule)),
           ("902-s003", dict(outcome="unmeasured", delta=None, registration=dict(status="new"), rule=rule)),
           ("903-s004", None),                                            # no E1 measurement on file
           ("904-s005", dict(outcome="fail", delta=-0.4, registration=dict(status="grandfathered", source="grandfathered_file")))]
cols = [accept.e1_column(step, e1) for step, e1 in planted]
assert [c["e1"] for c in cols] == ["grandfathered (E1 not applied)", "E1 fail (delta -0.250000)", "E1 pass (delta -0.050000)",
                                   "E1 unmeasured", "E1 unmeasured", "grandfathered (E1 not applied)"], cols
assert cols[0]["e1_outcome"] == "fail" and cols[0]["e1_delta"] == -0.318392857599 and cols[3]["e1_delta"] is None
assert accept.e1_column("169-s004")["e1"] == "grandfathered (E1 not applied)"   # built-in list, even unmeasured
assert all(accept.e1_column(s)["e1_status"] == "grandfathered" for s in accept.GRANDFATHERED) and len(accept.GRANDFATHERED) == 8
assert accept.e1_counts(cols) == dict(e1_grandfathered=2, e1_pass=1, e1_fail=1, e1_unmeasured=2), accept.e1_counts(cols)
print("decision 184 E1 column: OK")
print("entropy_rule_test: OK")
