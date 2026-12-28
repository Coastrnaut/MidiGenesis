"""MG-3678: the product's must-sound guards (`studio sound check`, analysis/must_sound.cpp) against the review scripts'
silent_new and length_check (the parity oracle) on planted fixtures: every field of both sections must be equal.
Also: the keymap hash equals review_evidence.fingerprint, a missing keymap is pending (never pass), --enforce refuses,
invalid keymaps are refused by both, and the absolute (factory) mode counts silent and unknown notes.
Usage: python -I sound_parity_test.py BIN_DIR"""
from pathlib import Path
import json
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import review_evidence as ev

BIN = Path(sys.argv[1])
STUDIO = BIN / ("midigenesis_studio_core.exe" if (BIN / "midigenesis_studio_core.exe").exists() else "midigenesis_studio_core")


def track(name, notes, cc=()):
    """One MTrk: a track-name meta event (Latin-1), controller events (tick, number, value), then notes
    (tick, key[, length[, velocity]]) on channel 1."""
    raw = name.encode("latin-1")
    events = [(0, 0, b"\xff\x03" + bytes([len(raw)]) + raw)]
    events += [(t, 1, bytes([0xB0, n, v])) for t, n, v in cc]
    for spec in notes:
        tick, key, length, vel = tuple(spec) + (None, None, 1, 100)[len(spec):]
        events += [(tick, 2, bytes([0x90, key, vel])), (tick + length, 0, bytes([0x80, key, 0]))]
    data, now = b"", 0
    for tick, _, body in sorted(events, key=lambda e: (e[0], e[1])):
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


def norm(x):
    return json.loads(json.dumps(x))


def product(tmp, final, parent=None, original=None, chain=(), keymap=None, proven=None, extra=()):
    paths = {}
    for name, raw in [("final", final), ("parent", parent), ("original", original)] + [("c%d" % i, c) for i, c in enumerate(chain)]:
        if raw is not None:
            paths[name] = tmp / (name + ".mid")
            paths[name].write_bytes(raw)
    args = [str(STUDIO), "studio", "sound", "check", str(paths["final"])] + [str(paths["c%d" % i]) for i in range(len(chain))]
    if parent is not None:
        args += ["--parent", str(paths["parent"])]
    if original is not None:
        args += ["--original", str(paths["original"])]
    if keymap is not None:
        (tmp / "k.json").write_text(keymap if isinstance(keymap, str) else json.dumps(keymap), encoding="utf-8")
        args += ["--keymap", str(tmp / "k.json")]
    if proven is not None:
        (tmp / "p.json").write_text(json.dumps([dict(track=t, key=k, velocity=v, cc7=c7, cc11=c11, gate_ticks=g)
                                                for t, k, v, c7, c11, g in proven]), encoding="utf-8")
        args += ["--proven", str(tmp / "p.json")]
    p = subprocess.run(args + list(extra) + ["--json"], capture_output=True, timeout=120, stdin=subprocess.DEVNULL)
    doc = json.loads(p.stdout) if p.stdout.strip() else {}
    return p.returncode, doc.get("result", doc), doc


CASES = 0


def same(tmp, name, keymap, final, parent, original=None, chain=None, proven=(), report_only=False):
    """Both sections equal, field by field."""
    global CASES
    # As in accept.py: key receipts (no gate) go to silent_new, gate receipts to length_check; the product gets both.
    keys, gates = [c for c in proven if c[5] is None], [c for c in proven if c[5] is not None]
    py_s = ev.silent_new(keymap, final, parent, original, report_only, keys, chain)
    py_s["unclearable"] = ev.controller_unclearable(py_s)
    py_s = norm(py_s)
    py_l = norm(ev.length_check(final, original if original is not None else parent, report_only, gates, keymap))
    extra = ["--report-only"] if report_only else []
    rc, r, doc = product(tmp, final, parent, original, chain or (), keymap, list(proven), extra)
    assert rc == 0, (name, rc, doc)
    for key in sorted(set(py_s) | set(r["silent"])):
        assert py_s.get(key) == r["silent"].get(key), (name, "silent", key, py_s.get(key), r["silent"].get(key))
    for key in sorted(set(py_l) | set(r["lengths"])):
        assert py_l.get(key) == r["lengths"].get(key), (name, "lengths", key, py_l.get(key), r["lengths"].get(key))
    assert r["keymap_sha256"] == ev.fingerprint(keymap) == py_s["keymap_sha256"], name
    CASES += 1
    return r


KEYMAP = {"schema": "mg.kit.keymap/1", "note": "synthetic map, no kit data é—",
          "sources": {"render": "planted ü"},
          "lanes": {"23 FX hits": {"keys": [60]}, "09 Pad": {"shift": -12, "ranges": [[40, 72]], "probed": [[30, 90]]},
                    "Bass": {"ranges": [[28, 60]]}, "bass": {"keys": [1]}}}

with tempfile.TemporaryDirectory() as d:
    tmp = Path(d)
    fx = lambda notes, cc=(): track("23 FX hits", notes, cc)
    pad = lambda notes: track("09 Pad", notes)
    parent = smf(fx([(0, 60), (480, 60)]), pad([(0, 60), (480, 50)]))
    child = smf(fx([(0, 28), (481, 60)]), pad([(0, 104), (480, 49)]))
    r = same(tmp, "moved", KEYMAP, child, parent)
    assert r["silent"]["silent_new"] == 1 and r["silent"]["unknown_new"] == 1 and r["status"] == "fail"
    same(tmp, "proven", KEYMAP, child, parent, proven=[("23 FX hits", 28, 100, None, None, None),
                                                       ("09 Pad", 104, 100, None, None, None)])
    same(tmp, "report only", KEYMAP, child, parent, report_only=True)
    same(tmp, "already silent", KEYMAP, smf(fx([(0, 60)]), pad([(0, 49)])), smf(fx([(0, 60)]), pad([(0, 50)])))
    o = smf(fx([(0, 60)]), pad([(0, 62)]))
    r = same(tmp, "o reference", KEYMAP, smf(fx([(0, 60)]), pad([(0, 49)])), smf(fx([(0, 60)]), pad([(0, 50)])), o)
    assert r["silent"]["by_reference"] == {"parent": 0, "original": 1}
    r = same(tmp, "added", KEYMAP, smf(fx([(0, 60), (480, 60), (960, 28)]), pad([(0, 60), (480, 50)])), parent)
    assert r["silent"]["unresolved_new"] == 1 and r["status"] == "pending"
    # A chord moved as a whole by 1 tick: the group bound resolves it without naming a counterpart.
    p2 = smf(fx([(0, 60)]), pad([(0, 60), (0, 64), (0, 67)]))
    c2 = smf(fx([(0, 60)]), pad([(1, 30), (1, 64), (1, 67)]))
    r = same(tmp, "group moved", KEYMAP, c2, p2)
    # The chain carries O's identity step by step (O first, then the steps before the parent).
    step1 = smf(fx([(0, 60)]), pad([(0, 61)]))
    r = same(tmp, "chain", KEYMAP, smf(fx([(0, 60)]), pad([(0, 49)])), smf(fx([(0, 60)]), pad([(0, 50)])), o, chain=[o, step1])
    assert r["silent"]["pairing"].endswith("O carried along the parent chain")
    # Unmapped lane: a key O's lane plays sounds; any other is unknown. MG-4847: "Synth Bass" is not the
    # lane "Bass": words are never compared.
    lead = lambda notes: track("Lead 'solo' \"x\" é", notes)
    p3 = smf(lead([(0, 70), (480, 72)]), track("Synth Bass", [(0, 30)]))
    c3 = smf(lead([(0, 72), (480, 75)]), track("Synth Bass", [(0, 20)]))
    r = same(tmp, "unmapped, no word match", KEYMAP, c3, p3)
    assert r["silent"]["unknown_new"] == 2 and r["silent"]["silent_new"] == 0
    # MG-4847: lanes by exact code, by number, two entries with one number, and a map of the other dialect.
    guitar = lambda keys: smf(track("11 Chord chops guitar", [(i * 480, k) for i, k in enumerate(keys)]), track("09 Synth bass", [(0, 40)]))
    sounds = {"ranges": [[40, 80]], "probed": [[40, 84]]}
    for name, lanes, silent, unknown in (
            ("by code", {"GTR": sounds, "BASS": {"keys": [1]}}, 1, 0),
            ("by number", {"11 Made-up chord guitar": sounds, "13 Guitar": {"keys": [1]}}, 1, 0),
            ("one number twice", {"11 One": sounds, "011 Two": sounds}, 0, 1),
            ("other dialect", {"09 Picked bass": {"keys": [1]}, "11 Sequenced synth bass": {"keys": [1]}}, 0, 1)):
        r = same(tmp, name, {"schema": "mg.kit.keymap/1", "lanes": lanes}, guitar([80, 81]), guitar([80, 79]))
        assert (r["silent"]["silent_new"], r["silent"]["unknown_new"]) == (silent, unknown), (name, r["silent"])
        assert ("keymap_unused" in r) == (name == "other dialect"), (name, r)
    # Controller context at the attack goes into the cells.
    r = same(tmp, "cc context", KEYMAP, smf(fx([(0, 28), (480, 27)], cc=[(0, 7, 90), (240, 11, 64)])), smf(fx([(0, 60), (480, 60)])))
    assert {c["cc7"] for c in r["silent"]["cells"]} == {90}
    # Amendment 001: those cells are reported as unclearable (controller state) beside the silent count, which still
    # blocks; a key receipt (no controller state) does not clear them; a cell without controllers is not listed.
    u = r["silent"]["unclearable"]
    assert u["reason"] == "controller state" and u["count"] == len(r["silent"]["cells"]) == 2, u
    assert r["silent"]["silent_new"] == 2 and r["status"] == "fail"
    cc_child, cc_parent = smf(fx([(0, 28), (480, 27)], cc=[(0, 7, 90), (240, 11, 64)])), smf(fx([(0, 60), (480, 60)]))
    r = same(tmp, "cc receipt", KEYMAP, cc_child, cc_parent, proven=[("23 FX hits", 28, 100, None, None, None)])
    assert r["silent"]["unclearable"]["count"] == 2 and r["silent"]["silent_new"] == 2
    r = same(tmp, "no controllers", KEYMAP, smf(fx([(0, 28)])), smf(fx([(0, 60)])))
    assert r["silent"]["unclearable"] == {"reason": "controller state", "count": 0, "cells": []}
    # Decision 141: 2 ticks short is below; exactly 1 tick short is exempt; a gate receipt clears its cell.
    po = smf(track("Bass", [(0, 40, 10), (480, 41, 12)]), track("Keys", [(0, 60, 30)]))
    pc = smf(track("Bass", [(0, 40, 8), (480, 41, 9), (960, 42, 8)]), track("Keys", [(0, 60, 29)]), track("New", [(0, 1, 1)]))
    r = same(tmp, "lengths", KEYMAP, pc, po, po)
    assert r["lengths"]["below"] == 2 and r["lengths"]["exempt_one_tick"] == 2 and r["status"] == "pending"
    r = same(tmp, "length receipt", KEYMAP, pc, po, po, proven=[("Bass", 40, 100, None, None, 8)])
    assert r["lengths"]["lanes"]["Bass"]["cleared"] == 1 and r["lengths"]["below"] == 1
    same(tmp, "no change", KEYMAP, parent, parent, parent)

    # A missing keymap: pending, never pass; --enforce refuses (exit 7) and still prints the result.
    rc, r, _ = product(tmp, parent, parent, parent)
    assert rc == 0 and r["status"] == "pending" and r["reason"] == "no keymap" and r["silent"] is None, r
    rc, r, doc = product(tmp, parent, parent, parent, extra=["--enforce"])
    assert rc == 7, (rc, doc)
    rc, r, _ = product(tmp, parent, parent, parent, keymap={"schema": "mg.kit.keymap/1", "lanes": {"23 FX hits": {"keys": [60]}, "09 Pad": {"ranges": [[0, 127]]}}}, extra=["--enforce"])
    assert rc == 0 and r["status"] == "pass", r
    # Absolute mode (no parent, the factory): each note's own key state; an unlisted lane is unknown.
    rc, r, _ = product(tmp, child, keymap=KEYMAP)
    assert rc == 0 and r["mode"] == "absolute" and r["absolute"]["silent"] == 2 and r["absolute"]["unknown"] == 1, r
    assert r["status"] == "fail" and r["keymap_sha256"] == ev.fingerprint(KEYMAP)
    rc, r, _ = product(tmp, smf(track("Other", [(0, 60)])), keymap=KEYMAP)
    assert r["status"] == "pending" and r["absolute"]["unknown"] == 1, r
    # Invalid keymaps are refused by both (usage, exit 2).
    for bad in ({"schema": "mg.kit.keymap/2", "lanes": {}}, {"schema": "mg.kit.keymap/1", "lanes": {}, "extra": 1},
                {"schema": "mg.kit.keymap/1", "lanes": {"A": {"shift": 128}}}, {"schema": "mg.kit.keymap/1", "lanes": {"A": {"keys": [128]}}},
                {"schema": "mg.kit.keymap/1", "lanes": {"A": {"ranges": [[5, 4]]}}}, {"schema": "mg.kit.keymap/1", "lanes": {"A": {"shift": True}}},
                {"schema": "mg.kit.keymap/1", "lanes": {"A": {"keys": [1.0]}}}, {"schema": "mg.kit.keymap/1", "lanes": {"A": {"gain": 1}}}):
        try:
            ev.read_keymap(bad)
        except ValueError:
            pass
        else:
            raise AssertionError("oracle accepted %r" % bad)
        rc, r, doc = product(tmp, parent, parent, keymap=bad)
        assert rc == 2, (bad, rc, doc)
    # An unreadable candidate is an input error (3), never a pass.
    (tmp / "junk.mid").write_bytes(b"not midi")
    p = subprocess.run([str(STUDIO), "studio", "sound", "check", str(tmp / "junk.mid"), "--json"], capture_output=True, timeout=60)
    assert p.returncode == 3, p.returncode
print("sound parity: %d planted cases equal on every field" % CASES)
