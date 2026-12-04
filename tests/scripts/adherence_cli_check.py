#!/usr/bin/env python3
"""CLI check of `midigenesis adherence` (research mismatch item 11a: MG-084 / MG-271 product route).

usage: python -I adherence_cli_check.py MIDIGENESIS_EXE WORK_DIR

Generates a song offline, then checks it against JSON and MGL briefs: a matching brief has no hard violation, a
mismatching one does (tempo, key, excluded role with its region), refusals use the documented exit codes (2 usage,
3 I/O, 4 parse, 5 validation) and the file is never changed. Prints `adherence_cli_check: OK`.
"""
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path


def run(exe, *args):
    p = subprocess.run([exe, *args], capture_output=True, text=True, timeout=240)
    return p.returncode, p.stdout, p.stderr


def fail(msg):
    print("adherence_cli_check: FAIL " + msg)
    sys.exit(1)


def item(part, constraint):
    for i in part["items"]:
        if i["constraint"] == constraint:
            return i
    fail("no item " + constraint)


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    exe, work = sys.argv[1], Path(sys.argv[2])
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    mid, proj = work / "song.mid", work / "song.mgproj"
    rc, out, err = run(exe, "generate", "--preset", "progressive_trance", "--tempo", "128", "--key", "D:minor", "--seed", "7",
                       "--out", str(mid), "--project", str(proj))
    if rc != 0:
        fail("generate rc=%d %s" % (rc, err))
    digest = hashlib.sha256(proj.read_bytes()).hexdigest()

    good = work / "good.json"
    good.write_text(json.dumps({"schema": "midigenesis.brief/1", "tempo": 128, "key": "D minor", "meter": "4/4",
                                "required_roles": ["drums", "bass"]}), encoding="utf-8")
    rc, out, err = run(exe, "adherence", str(proj), "--brief", str(good))
    if rc != 0:
        fail("good brief rc=%d %s" % (rc, err))
    doc = json.loads(out)
    if doc["schema"] != "midigenesis.adherence/1" or doc["source"] != "json":
        fail("schema/source " + out[:200])
    if doc["prompt"]["hard_violations"] or doc["structure"]["hard_violations"] != 0:
        fail("matching brief reported a hard violation")
    if not item(doc["prompt"], "tempo")["satisfied"]:
        fail("tempo not satisfied")

    bad = work / "bad.json"
    bad.write_text(json.dumps({"prompt": "jazz at 90 bpm in F# major", "excluded_roles": ["drums"]}), encoding="utf-8")
    rc, out, err = run(exe, "adherence", str(mid), "--brief", str(bad))
    if rc != 0:
        fail("bad brief rc=%d %s" % (rc, err))
    doc = json.loads(out)
    if not doc["prompt"]["hard_violations"] or item(doc["prompt"], "tempo")["satisfied"]:
        fail("mismatching tempo not reported")
    ex = item(doc["structure"], "song.excluded_role")
    if ex["satisfied"] or ex["region"]["track"] < 0 or not ex["region"]["note_ids"]:
        fail("excluded role without region")

    rc, out, err = run(exe, "adherence", str(proj), "--prompt", "progressive trance at 128 bpm in D minor")
    if rc != 0 or json.loads(out)["prompt"]["hard_violations"]:
        fail("prompt form rc=%d" % rc)

    mgl = work / "brief.mgl"
    mgl.write_text("MGL 1\nCOMPOSITION \"Brief\"\nKEY D_MINOR\nTEMPO 128\nMETER 4/4\nSECTION A 16 BARS\n"
                   "TRACK BASS { ROLE bass; ENGINE bass_octave }\n", encoding="utf-8")
    rc, out, err = run(exe, "adherence", str(proj), "--brief", str(mgl))
    if rc != 0:
        fail("mgl brief rc=%d %s" % (rc, err))
    doc = json.loads(out)
    if doc["source"] != "mgl" or doc["prompt"]["hard_violations"] or not doc["structure"]["items"]:
        fail("mgl brief " + out[:300])

    unknown = work / "unknown.json"
    unknown.write_text(json.dumps({"tempo": 120, "actor": "user"}), encoding="utf-8")
    expected = [
        ((), 2),
        ((str(proj),), 2),
        ((str(proj), "--brief", str(good), "--prompt", "x"), 2),
        ((str(proj), "--brief", str(work / "missing.json")), 3),
        ((str(work / "missing.mgproj"), "--brief", str(good)), 3),
        ((str(proj), "--brief", str(unknown)), 5),
    ]
    for args, code in expected:
        rc, out, err = run(exe, "adherence", *args)
        if rc != code:
            fail("args %r rc=%d expected %d (%s)" % (args, rc, code, err.strip()))
    if "adherence.brief.field" not in run(exe, "adherence", str(proj), "--brief", str(unknown))[2]:
        fail("unknown field not named")
    rc, out, err = run(exe)
    if "midigenesis adherence" not in out:
        fail("usage does not list the adherence verb")
    if hashlib.sha256(proj.read_bytes()).hexdigest() != digest:
        fail("the project changed")
    print("adherence_cli_check: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
