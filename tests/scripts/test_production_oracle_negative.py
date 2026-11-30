#!/usr/bin/env python3
"""MG-295 negative control for the independent production oracle: tampered copies of a reference export
(changed metadata value, flipped byte in a stem, wrong keyswitch count, swapped stem conductor) must all be
reported as mismatches or failures.

Usage: python -I test_production_oracle_negative.py EXPORT_DIR PROJECT.mgproj LANES.json"""
import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("smf_reader_independent", HERE.parent / "oracles" / "smf_reader_independent.py")
R = importlib.util.module_from_spec(spec)
spec.loader.exec_module(R)

src, project, lanes = Path(sys.argv[1]), R.load_project(sys.argv[2]), json.loads(Path(sys.argv[3]).read_text(encoding="utf-8"))
bad, *_ = R.check_export(src, project, lanes)
if bad:
    print("reference export does not pass: " + "; ".join(bad))
    sys.exit(1)


def meta_edit(fn):
    def apply(d):
        p = d / "stems.json"
        m = json.loads(p.read_text(encoding="utf-8"))
        fn(m)
        p.write_text(json.dumps(m), encoding="utf-8")
    return apply


def first_stem(d):
    m = json.loads((d / "stems.json").read_text(encoding="utf-8"))
    return d / next(s["file"] for s in m["stems"] if s["file"])


def flip_byte(d):
    f = first_stem(d)
    b = bytearray(f.read_bytes())
    b[-6] ^= 0x01
    f.write_bytes(bytes(b))


def swap_conductor(d):
    # Replace the first stem with the song file itself (other track count, other chunks).
    shutil.copyfile(d / json.loads((d / "stems.json").read_text(encoding="utf-8"))["song"]["file"], first_stem(d))


def inc(key):
    def f(m):
        s = next(s for s in m["stems"] if s["file"])
        s[key] = (s[key] or 0) + 1
    return f


cases = {
    "note_count": meta_edit(inc("note_count")),
    "keyswitch_count": meta_edit(inc("keyswitch_count")),
    "last_tick": meta_edit(inc("last_tick")),
    "end_tick": meta_edit(lambda m: m.__setitem__("end_tick", m["end_tick"] + 1)),
    "flipped stem byte": flip_byte,
    "stem is not conductor+track": swap_conductor,
}
missed = []
with tempfile.TemporaryDirectory() as tmp:
    for name, edit in cases.items():
        d = Path(tmp) / name.replace(" ", "_")
        shutil.copytree(src, d)
        edit(d)
        try:
            found, *_ = R.check_export(d, project, lanes)
        except (R.SmfError, KeyError, ValueError) as e:
            found = [str(e)]
        if not found:
            missed.append(name)
if missed:
    print("oracle missed: " + ", ".join(missed))
    sys.exit(1)
print("production_oracle_negative: OK (%d tampered exports rejected)" % len(cases))
