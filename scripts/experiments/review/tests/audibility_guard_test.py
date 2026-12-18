"""MG-3627: the experiment audibility guard (decisions 108 and 110). Synthetic MIDI; the receipt check is stubbed
with the MG-3608 `studio audibility check` result shape."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
from types import SimpleNamespace
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import experiment as ex


def smf(vels, name=b"Bass"):
    data = b"\x00\xff\x03" + bytes([len(name)]) + name
    for i, v in enumerate(vels):
        data += b"\x00" + bytes([0x90, 40 + i, v]) + b"\x60" + bytes([0x80, 40 + i, 0])
    data += b"\x00\xff\x2f\x00"
    return b"MThd" + struct.pack(">IHHH", 6, 1, 1, 96) + b"MTrk" + struct.pack(">I", len(data)) + data


with tempfile.TemporaryDirectory() as tmp:
    t = Path(tmp)
    (t/"parent.mid").write_bytes(smf([60, 70, 80]))
    (t/"same.mid").write_bytes(smf([60, 90, 80]))       # only raises: no receipt needed
    (t/"low.mid").write_bytes(smf([50, 70, 80]))        # one note below the lane minimum 60
    ok = ex.audibility_guard(t/"parent.mid", t/"same.mid", None, t, False)
    assert ok == dict(outcome="ok", new_low_notes=0, receipts_needed=0)
    lows = ex.low_notes((t/"parent.mid").read_bytes(), (t/"low.mid").read_bytes())
    assert lows == [dict(track="Bass", tick=0, key=40, velocity=50, parent_min=60)]
    r = ex.audibility_guard(t/"parent.mid", t/"low.mid", None, t, False)
    assert r["outcome"] == "refused" and r["notes"][0]["key"] == 40 and r["notes"][0]["velocity"] == 50
    (t/"setup.json").write_text("{}")
    setup = dict(path="setup.json", sha256=ex.digest(t/"setup.json"))
    (t/"receipts").mkdir()
    for status, reason, outcome in (("refused", "no receipt for this cell", "refused"),
                                    ("refused", "no passing receipt (fail)", "refused"), ("proven", None, "ok")):
        note = dict(track="Bass", tick=0, key=40, velocity=50, parent_min=60, cell_id="c"*64, status=status)
        if reason:
            note["reason"] = reason
        out = dict(outcome=outcome, new_low_notes=1, proven=int(status == "proven"), refused=int(status != "proven"),
                   cells=1, invalid_receipts=0, notes=[note])
        done = SimpleNamespace(returncode=0, stdout=json.dumps(dict(result=out)).encode(), stderr=b"")
        with patch.object(ex.subprocess, "run", return_value=done) as run:
            r = ex.audibility_guard(t/"parent.mid", t/"low.mid", dict(setup=setup, receipts="receipts"), t, False)
        args = run.call_args[0][0]
        assert args[1:4] == ["studio", "audibility", "check"] and "--receipts" in args
        assert r["outcome"] == outcome
        if outcome == "refused":
            assert r["notes"][0]["cell_id"] == "c"*64 and r["notes"][0]["reason"] == reason
    failed = SimpleNamespace(returncode=5, stdout=b"", stderr=b"bad setup")
    with patch.object(ex.subprocess, "run", return_value=failed):
        r = ex.audibility_guard(t/"parent.mid", t/"low.mid", dict(setup=setup, receipts="receipts"), t, False)
    assert r["outcome"] == "refused" and r["reason"].startswith("audibility check failed")
    assert r["notes"] == [dict(track="Bass", tick=0, key=40, velocity=50, parent_min=60, status="refused",
                               reason="audibility check failed")]
    # Two parent tracks with the same name: the lane minimum is the lower of the two.
    quiet, loud = smf([45, 70, 80]), smf([60, 70, 80])  # the quieter track first, so "last one wins" would miss it
    two = quiet[:10] + b"\x00\x02" + quiet[12:] + loud[14:]   # header with 2 tracks, then both track chunks
    (t/"two.mid").write_bytes(two)
    assert ex.low_notes((t/"two.mid").read_bytes(), (t/"low.mid").read_bytes()) == []
    for bad in (dict(setup=setup), dict(setup=dict(setup, sha256="0"*64), receipts="receipts")):
        try:
            ex.audibility_guard(t/"parent.mid", t/"low.mid", bad, t, False)
        except ValueError:
            continue
        raise AssertionError("bad audibility binding accepted")
    # Decision 140 in the experiment: a pinned mg.kit.keymap/1 map; a note moved off the kit refuses the row
    # unless the plan's receipts prove it (key receipts are asked through the studio CLI, stubbed here).
    moved = smf([60, 70, 80]).replace(b"\x90\x2a", b"\x90\x1e").replace(b"\x80\x2a", b"\x80\x1e")
    (t/"moved.mid").write_bytes(moved)
    km = {"schema": "mg.kit.keymap/1", "lanes": {"Bass": {"keys": [40, 41, 42]}}}
    (t/"kit.json").write_text(json.dumps(km), encoding="utf-8")
    import review_evidence as ev
    spec = {"path": "kit.json", "sha256": ev.file_hash(t/"kit.json")}
    r = ex.keymap_report(spec, t/"parent.mid", t/"moved.mid", None, t, "T1")
    assert r["silent_new"] == 1 and r["refused"] and r["codes"] == ["silent_new"] and r["receipts"] == "none supplied"
    assert not ex.keymap_report(dict(spec, report_only=True), t/"parent.mid", t/"moved.mid", None, t, "T1")["refused"]
    assert ex.keymap_report(spec, t/"parent.mid", t/"parent.mid", None, t, "T1")["silent_new"] == 0
print("audibility_guard_test: OK")
