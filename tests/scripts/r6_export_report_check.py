"""MG-648 (R6-027): `midigenesis export` writes the export report sidecar and it equals the golden report.

Usage: r6_export_report_check.py CLI_EXE FIXTURE GOLDEN OUT_DIR [--write-golden]
Exports the planted fixture (tempo change after the last measure, a rounded tempo, a key change after the last measure,
a dorian key change, a chord with different lengths, a duplicate pitch and a same-pitch overlap) twice with
`--no-audio` and checks: exit 0; export_report.json equals GOLDEN exactly (missing and extra items are named); the two
reports are byte-identical; manifest.json lists the report sha256; musicxmlStructure.checked is true with no issues;
the `export_report: <path> items=<n>` line and one `export_drop: <kind>=<count>` line per kind (sorted) match the
report; and, as a self-check of the comparison, removing any one golden item makes the comparison fail and name the
item. `--write-golden` writes GOLDEN from the export (an explicit, reviewed change). Prints
"r6_export_report_check: OK items=N" on success; exits 1 with "FAIL ..." lines otherwise. Standard library only;
offline.
"""
import hashlib
import json
import os
import shutil
import subprocess
import sys

FAILS = []


def check(cond, what):
    if not cond:
        FAILS.append(what)
        print("FAIL " + what)


def item_key(it):
    return json.dumps(it, sort_keys=True)


def compare(report, golden):
    """Returns the list of differences between a report and the golden report (empty when equal)."""
    diffs = []
    got = [item_key(i) for i in report.get("items", [])]
    want = [item_key(i) for i in golden.get("items", [])]
    for w in want:
        if w not in got:
            diffs.append("missing item " + w)
    for g in got:
        if g not in want:
            diffs.append("extra item " + g)
    if not diffs and got != want:
        diffs.append("item order differs")
    for k in sorted(set(report) | set(golden)):
        if k != "items" and report.get(k) != golden.get(k):
            diffs.append("field %s differs: %r != %r" % (k, report.get(k), golden.get(k)))
    return diffs


def export(exe, fixture, out_dir, name):
    p = subprocess.run([exe, "export", fixture, "--dir", out_dir, "--name", name, "--no-audio"], capture_output=True, timeout=300)
    out = p.stdout.decode("utf-8", "replace")
    check(p.returncode == 0, "export %s exit %d: %s" % (name, p.returncode, p.stderr.decode("utf-8", "replace").strip()))
    return out, os.path.join(out_dir, name)


def main(argv):
    args = [a for a in argv[1:] if not a.startswith("--")]
    write = "--write-golden" in argv
    if len(args) != 4:
        print(__doc__)
        return 2
    exe, fixture, golden_path, out_dir = args
    shutil.rmtree(out_dir, ignore_errors=True)
    os.makedirs(out_dir, exist_ok=True)
    out1, b1 = export(exe, fixture, out_dir, "planted")
    out2, b2 = export(exe, fixture, out_dir, "planted_again")
    if FAILS:
        return 1
    with open(os.path.join(b1, "export_report.json"), "rb") as f:
        raw1 = f.read()
    with open(os.path.join(b2, "export_report.json"), "rb") as f:
        raw2 = f.read()
    check(raw1 == raw2, "repeat export gives a byte-identical report")
    report = json.loads(raw1.decode("utf-8"))
    if write:
        with open(golden_path, "wb") as f:
            f.write(raw1)
        print("wrote golden " + golden_path)
    with open(golden_path, encoding="utf-8") as f:
        golden = json.load(f)
    for d in compare(report, golden):
        check(False, "golden: " + d)
    # manifest hash and structure check
    with open(os.path.join(b1, "manifest.json"), encoding="utf-8") as f:
        manifest = json.load(f)
    check(manifest["files"].get("export_report.json") == hashlib.sha256(raw1).hexdigest(), "manifest lists the report sha256")
    st = report.get("musicxmlStructure", {})
    check(st.get("checked") is True and st.get("issues") == [], "structure check ran on the bundle score with no issues")
    # planted kinds present
    for kind in ("tempo_change", "key_change", "chord_duration", "duplicate_pitch", "same_pitch_overlap"):
        check(report.get("counts", {}).get(kind, 0) >= 1, "planted kind %s listed" % kind)
    check(report.get("total") == len(report.get("items", [])) == sum(report.get("counts", {}).values()), "total equals items and counts")
    # CLI lines (US2 AS1)
    lines = out1.splitlines()
    rep_lines = [l for l in lines if l.startswith("export_report: ")]
    check(len(rep_lines) == 1, "one export_report line")
    if rep_lines:
        check(rep_lines[0].endswith("export_report.json items=%d" % report["total"]), "export_report line: " + rep_lines[0])
    drop_lines = [l[len("export_drop: "):] for l in lines if l.startswith("export_drop: ")]
    want_lines = ["%s=%d" % (k, v) for k, v in sorted(report.get("counts", {}).items())]
    check(drop_lines == want_lines, "export_drop lines %r == %r" % (drop_lines, want_lines))
    check(any(l.startswith("midi_rewritten: ") for l in lines), "existing midi_rewritten lines kept")
    # self-check: a removed planted item must be detected and named (AS7)
    for i, it in enumerate(golden.get("items", [])):
        cut = dict(report)
        cut["items"] = [x for j, x in enumerate(report["items"]) if item_key(x) != item_key(it)]
        d = compare(cut, golden)
        check(any(x.startswith("missing item") and it["kind"] in x for x in d), "self-check: removing golden item %d (%s) is detected" % (i, it["kind"]))
    if FAILS:
        print("r6_export_report_check: %d failure(s)" % len(FAILS))
        return 1
    print("r6_export_report_check: OK items=%d" % report["total"])
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
