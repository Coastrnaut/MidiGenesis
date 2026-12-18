"""MG-3685: the pinned industrial kit key map (kit full5, the album-1 render kit) in the product (`studio sound check --keymap-profile
industrial`, the embedded copy) against the review scripts' oracle (silent_new, length_check) given the same file
through accept.profile_keymap, on planted industrial MIDI: every field of both sections equal, the same keymap hash.
Cases: Storm's silent key 47 on a guitar lane, a lead note outside the triggers both lead octaves reach (unknown), new
keys on unmapped lanes (01 Kick, 24 Piano and bells: unknown, never cleared), a note shorter than O's lane minimum, and
an all-mapped step that passes. Also: --keymap with --keymap-profile, and an unknown profile, are usage errors (2).
Usage: python -I industrial_keymap_test.py BIN_DIR"""
from pathlib import Path
import json
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import accept                  # noqa: E402
import review_evidence as ev   # noqa: E402

BIN = Path(sys.argv[1])
STUDIO = BIN / ("midigenesis_studio_core.exe" if (BIN / "midigenesis_studio_core.exe").exists() else "midigenesis_studio_core")
KEYMAP = accept.profile_keymap("industrial")


def track(name, notes):
    """One MTrk: a track name, then notes (tick, key[, length]) at velocity 100 on channel 1."""
    raw = name.encode("latin-1")
    events = [(0, 0, b"\xff\x03" + bytes([len(raw)]) + raw)]
    for spec in notes:
        tick, key, length = spec if len(spec) == 3 else (spec[0], spec[1], 1)
        events += [(tick, 2, bytes([0x90, key, 100])), (tick + length, 0, bytes([0x80, key, 0]))]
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


def product(tmp, final, parent, original, extra=("--keymap-profile", "industrial")):
    for name, raw in (("final", final), ("parent", parent), ("original", original)):
        (tmp / (name + ".mid")).write_bytes(raw)
    p = subprocess.run([str(STUDIO), "studio", "sound", "check", str(tmp / "final.mid"), "--parent", str(tmp / "parent.mid"),
                        "--original", str(tmp / "original.mid"), *extra, "--json"], capture_output=True, timeout=120,
                       stdin=subprocess.DEVNULL)
    doc = json.loads(p.stdout) if p.stdout.strip() else {}
    return p.returncode, doc.get("result", doc)


def norm(x):
    return json.loads(json.dumps(x))


CASES = 0


def same(tmp, name, final, parent):
    """O = parent; both sections equal field by field with the pinned map."""
    global CASES
    py_s = ev.silent_new(KEYMAP, final, parent, parent, False, (), None)
    py_s["unclearable"] = ev.controller_unclearable(py_s)
    py_s, py_l = norm(py_s), norm(ev.length_check(final, parent, False, (), KEYMAP))
    rc, r = product(tmp, final, parent, parent)
    assert rc == 0, (name, rc, r)
    for key in sorted(set(py_s) | set(r["silent"])):
        assert py_s.get(key) == r["silent"].get(key), (name, "silent", key, py_s.get(key), r["silent"].get(key))
    for key in sorted(set(py_l) | set(r["lengths"])):
        assert py_l.get(key) == r["lengths"].get(key), (name, "lengths", key, py_l.get(key), r["lengths"].get(key))
    assert r["keymap_sha256"] == ev.fingerprint(KEYMAP) == py_s["keymap_sha256"], name
    assert r["keymap_profile"] == "industrial", name
    CASES += 1
    return r


with tempfile.TemporaryDirectory() as d:
    tmp = Path(d)
    chug = lambda notes: track("12 Guitar left chug", notes)
    lead = lambda notes: track("17 Lead synth", notes)
    kick = lambda notes: track("01 Kick", notes)
    keys = lambda notes: track("24 Piano and bells", notes)
    bass = lambda notes: track("09 Picked bass", notes)
    parent = smf(kick([(0, 36)]), chug([(0, 30), (480, 31)]), lead([(0, 50), (480, 52)]), keys([(0, 60)]), bass([(0, 40, 10)]))
    r = same(tmp, "silent 47", smf(kick([(0, 36)]), chug([(0, 23), (480, 31)]), lead([(0, 50), (480, 52)]), keys([(0, 60)]),
                                   bass([(0, 40, 10)])), parent)
    assert r["silent"]["silent_new"] == 1 and r["status"] == "fail", r["silent"]
    r = same(tmp, "lead outside both octaves", smf(kick([(0, 36)]), chug([(0, 30), (480, 31)]), lead([(0, 50), (480, 81)]),
                                                   keys([(0, 60)]), bass([(0, 40, 10)])), parent)
    assert r["silent"]["unknown_new"] == 1 and r["silent"]["silent_new"] == 0 and r["status"] == "pending", r["silent"]
    # full5's lane 18 (Ruby, shift 12, 48..93 under both lead octaves): written 81 sounds, 82 is unknown (full4 would take it)
    ruby = lambda notes: track("18 Lead double or harmony", notes)
    r = same(tmp, "ruby lane 18", smf(ruby([(0, 60), (480, 82)])), smf(ruby([(0, 60), (480, 81)])))
    assert r["silent"]["unknown_new"] == 1 and r["status"] == "pending", r["silent"]
    r = same(tmp, "unmapped lanes", smf(kick([(0, 37)]), chug([(0, 30), (480, 31)]), lead([(0, 50), (480, 52)]), keys([(0, 61)]),
                                        bass([(0, 40, 10)])), parent)
    assert r["silent"]["unknown_new"] == 2 and r["status"] == "pending", r["silent"]
    r = same(tmp, "length below", smf(kick([(0, 36)]), chug([(0, 30), (480, 31)]), lead([(0, 50), (480, 52)]), keys([(0, 60)]),
                                      bass([(0, 40, 8)])), parent)
    assert r["lengths"]["below"] == 1 and r["status"] == "pending", r["lengths"]
    r = same(tmp, "all mapped", smf(kick([(0, 36)]), chug([(0, 31), (480, 32)]), lead([(0, 52), (480, 55)]), keys([(0, 60)]),
                                    bass([(0, 40, 10)])), parent)
    assert r["status"] == "pass", r
    (tmp / "k.json").write_text(json.dumps(KEYMAP), encoding="utf-8")
    rc, r = product(tmp, parent, parent, parent, extra=("--keymap", str(tmp / "k.json"), "--keymap-profile", "industrial"))
    assert rc == 2, (rc, r)
    rc, r = product(tmp, parent, parent, parent, extra=("--keymap-profile", "funk"))
    assert rc == 2, (rc, r)
    # The file route gives the same hash as the profile route.
    rc, r = product(tmp, parent, parent, parent, extra=("--keymap", str(tmp / "k.json")))
    assert rc == 0 and r["keymap_sha256"] == ev.fingerprint(KEYMAP) and "keymap_profile" not in r, r
print("industrial keymap: %d planted cases equal on every field" % CASES)
