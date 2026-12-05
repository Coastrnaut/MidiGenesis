#!/usr/bin/env python3
"""MG-862 (R6-280) parity driver (evidence only; run with `python -I` while the Python checks still exist).

Runs each old Python check and its mg_repo_check subcommand side by side on the current tree and on planted cases
built in a scratch folder (no harness under tests/scripts/ drives these checks, so the planted cases are new):
  metric-validity-table  <- scripts/metric_validity_table.py   (planted registry/table trees; write bytes)
  role-toolsets-doc      <- scripts/role_toolsets_doc.py       (planted role tables; write bytes)
  daw-reaper-reports     <- scripts/daw/reaper_report_compare.py   (copies of committed REAPER run files, mutated reports)
  daw-ableton-reports    <- scripts/daw/ableton_report_compare.py  (planted Live reports derived from committed inputs)
Writes parity.md beside this file (exit codes, sorted defect lines, full-output and written-bytes equality) and
tests/repo_check/parity/r6-280.json (exit codes, defect counts, the first 16 hex digits of the sha256 of the sorted
defect lines). Defect lines: every output line except per-check "agree" lines and "== <run>" headers.

  python -I parity_run.py <repo root> <mg_repo_check executable> <mg_core_tests executable>
"""
import copy
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(sys.argv[1]).resolve()
EXE = Path(sys.argv[2]).resolve()
CORE = Path(sys.argv[3]).resolve()
HERE = Path(__file__).resolve().parent
PY = sys.executable
SCRATCH = Path(tempfile.mkdtemp(prefix="mg862_parity_"))


def run(argv, cwd=None):
    r = subprocess.run(argv, capture_output=True, text=True, encoding="utf-8", errors="replace", cwd=cwd, timeout=900)
    return r.returncode, (r.stdout + r.stderr).splitlines()


def defects(lines):
    return sorted(l for l in lines if not l.endswith(" agree") and not l.startswith("== "))


def verdict(rc, lines):
    d = defects(lines)
    return {"exit": rc, "defects": len(d), "defects_digest": hashlib.sha256("\n".join(d).encode("utf-8")).hexdigest()[:16]}


RESULTS = {}  # check -> list of case dicts


def record(check, case, old, new, extra=None):
    (orc, olines), (nrc, nlines) = old, new
    entry = {"case": case, "old": verdict(orc, olines), "new": verdict(nrc, nlines),
             "old_lines": defects(olines), "new_lines": defects(nlines), "same_output": sorted(olines) == sorted(nlines),
             "old_last": olines[-1] if olines else "", "new_last": nlines[-1] if nlines else ""}
    if extra:
        entry.update(extra)
    RESULTS.setdefault(check, []).append(entry)


def write(p: Path, text, binary=False):
    p.parent.mkdir(parents=True, exist_ok=True)
    if binary:
        p.write_bytes(text)
    else:
        p.write_bytes(text.encode("utf-8"))


# ------------------------------------------------------------------ metric-validity-table
MVT = ROOT / "scripts" / "metric_validity_table.py"
REGISTRY = {"schema": "mg.metrics.v1", "metrics": [
    {"id": "a.one", "family": "fam|a", "card": {"construct": "c1", "evidence_status": "checked",
     "reference": "docs/lab/paper/experiments.md X6", "known_failure_modes": "k1", "interpretation": "diagnostic, not quality"}},
    {"id": "a.two", "family": "fam", "card": {"construct": "c2\nline é", "evidence_status": "unchecked", "reference": "none",
     "known_failure_modes": "k2", "interpretation": "diagnostic, not quality"}},
    {"id": "a.three", "card": {"construct": "c3", "evidence_status": "unchecked", "reference": "none",
     "known_failure_modes": "k3", "interpretation": "diagnostic, not quality"}},
    {"id": "a.four", "family": "x", "card": {"construct": "c4", "evidence_status": "literature-only",
     "reference": "docs/lab/paper/claims.md", "known_failure_modes": "k4", "interpretation": "diagnostic, not quality"}}]}


def mvt_tree(name, registry, table_text=None):
    root = SCRATCH / "mvt" / name
    write(root / "CMakePresets.json", "{}\n")
    shutil.copy2(MVT, (root / "scripts").mkdir(parents=True, exist_ok=True) or root / "scripts" / "metric_validity_table.py")
    write(root / "docs/metrics/metric-registry.json", json.dumps(registry, indent=2))
    if table_text is not None:
        write(root / "docs/lab/engineering/rounds/round6/metric-validity.md", table_text)
    return root


def mvt_both(root, mode):
    old = run([PY, "-X", "utf8", "-I", str(root / "scripts" / "metric_validity_table.py"), mode])
    new = run([str(EXE), "metric-validity-table", "--root", str(root), mode])
    return old, new


def metric_cases():
    check = "metric-validity-table"
    record(check, "current-tree", run([PY, "-X", "utf8", "-I", str(MVT), "check"]),
           run([str(EXE), "metric-validity-table", "--root", str(ROOT), "check"]))
    # write bytes: both generators on the same registry
    a, b = mvt_tree("write_old", REGISTRY), mvt_tree("write_new", REGISTRY)
    old = run([PY, "-X", "utf8", "-I", str(a / "scripts" / "metric_validity_table.py"), "write"])
    new = run([str(EXE), "metric-validity-table", "--root", str(b), "write"])
    ta = (a / "docs/lab/engineering/rounds/round6/metric-validity.md").read_bytes()
    tb = (b / "docs/lab/engineering/rounds/round6/metric-validity.md").read_bytes()
    record(check, "write-bytes", old, new, {"bytes_equal": ta == tb, "bytes": len(ta)})
    real = (ROOT / "docs/lab/engineering/rounds/round6/metric-validity.md").read_bytes()
    c = mvt_tree("write_real_new", json.loads((ROOT / "docs/metrics/metric-registry.json").read_text(encoding="utf-8")))
    run([str(EXE), "metric-validity-table", "--root", str(c), "write"])
    tc = (c / "docs/lab/engineering/rounds/round6/metric-validity.md").read_bytes()
    record(check, "write-bytes-real-registry", (0, ["committed table"]), (0, ["committed table"]),
           {"bytes_equal": tc.replace(b"\r\n", b"\n") == real.replace(b"\r\n", b"\n"), "bytes": len(tc)})
    table = ta.decode("utf-8")
    plants = {
        "clean": (REGISTRY, table),
        "missing_table": (REGISTRY, None),
        "row_removed": (REGISTRY, table.replace(table.split("\n")[10] + "\n", "", 1)),
        "status_changed_in_table": (REGISTRY, table.replace("| literature-only |", "| unchecked |", 1)),
        "crlf_table_passes": (REGISTRY, table.replace("\n", "\r\n")),
    }
    def mutated(fn):
        r = copy.deepcopy(REGISTRY)
        fn(r)
        return r
    added = mutated(lambda r: r["metrics"].append(dict(copy.deepcopy(r["metrics"][-1]), id="extra.metric")))
    plants["metric_added_without_regenerating"] = (added, table)
    plants["card_missing"] = (mutated(lambda r: r["metrics"][0].pop("card")), table)
    plants["card_field_blank"] = (mutated(lambda r: r["metrics"][1]["card"].__setitem__("known_failure_modes", "  ")), table)
    plants["bad_status"] = (mutated(lambda r: r["metrics"][1]["card"].__setitem__("evidence_status", "maybe")), table)
    plants["checked_without_cited_check"] = (mutated(lambda r: r["metrics"][0]["card"].__setitem__("reference", "x")), table)
    plants["bad_interpretation"] = (mutated(lambda r: r["metrics"][2]["card"].__setitem__("interpretation", "quality")), table)
    long_line = mutated(lambda r: r["metrics"][1]["card"].__setitem__("construct", "é" * 300))
    plants["stale_long_unicode_line"] = (long_line, table)
    for name, (reg, tab) in plants.items():
        root = mvt_tree(name, reg, tab)
        record(check, name, *mvt_both(root, "check"))
    root = mvt_tree("write_refused", plants["card_missing"][0])
    record(check, "write_refused", *mvt_both(root, "write"))


# ------------------------------------------------------------------ role-toolsets-doc
RTD = ROOT / "scripts" / "role_toolsets_doc.py"


def rtd_case(name, table, doc_text=None, mode="check"):
    d = SCRATCH / "rtd" / name
    d.mkdir(parents=True, exist_ok=True)
    write(d / "table.json", json.dumps(table))
    write(d / "printer.py", "import sys, pathlib\nsys.stdout.write((pathlib.Path(__file__).parent / 'table.json').read_text(encoding='utf-8'))\n")
    doc_old, doc_new = d / "old" / "role-toolsets.md", d / "new" / "role-toolsets.md"
    if doc_text is not None:
        write(doc_old, doc_text)
        write(doc_new, doc_text)
    old = run([PY, "-X", "utf8", "-I", str(RTD), mode, "--exe", PY, "--program", str(d / "printer.py"), "--doc", str(doc_old)])
    new = run([str(EXE), "role-toolsets-doc", "--root", str(ROOT), mode, "--table", str(d / "table.json"), "--doc", str(doc_new)])
    # the doc path differs (old/ vs new/): compare with the folder name neutralised
    def neutral(lines, tag):
        s1, s2 = os.sep + tag + os.sep, (os.sep * 2) + tag + (os.sep * 2)
        return [l.replace(s2, (os.sep * 2) + "X" + (os.sep * 2)).replace(s1, os.sep + "X" + os.sep) for l in lines]
    old = (old[0], neutral(old[1], "old"))
    new = (new[0], neutral(new[1], "new"))
    extra = None
    if mode == "write":
        extra = {"bytes_equal": doc_old.read_bytes() == doc_new.read_bytes(), "bytes": len(doc_old.read_bytes())}
    record("role-toolsets-doc", name, old, new, extra)


def role_cases():
    record("role-toolsets-doc", "current-tree",
           run([PY, "-X", "utf8", "-I", str(RTD), "check", "--exe", str(CORE), "--program", "role_tool_use_check"]),
           (lambda t: run([str(EXE), "role-toolsets-doc", "--root", str(ROOT), "check", "--table", str(t)]))(
               (lambda p: (p.write_bytes(subprocess.run([str(CORE), "role_tool_use_check", "--json"], capture_output=True).stdout), p)[1])(
                   SCRATCH / "real-table.json")))
    real = json.loads(subprocess.run([str(CORE), "role_tool_use_check", "--json"], capture_output=True, text=True).stdout)
    rtd_case("write-bytes", real, mode="write")
    good = (SCRATCH / "rtd" / "write-bytes" / "old" / "role-toolsets.md").read_text(encoding="utf-8")
    rtd_case("clean", real, good)
    rtd_case("stale_doc", real, good.replace("| lead_composer |", "| lead_composr |", 1))
    rtd_case("missing_doc", real, None)
    t = copy.deepcopy(real)
    t["roles"].append({"role": "newbie", "kind": "analysis", "tools": []})
    rtd_case("provider_role_without_rationale", t, good)
    t = copy.deepcopy(real)
    off = [r for r in t["roles"] if r["kind"] == "offline"][0]
    off["tools"] = [{"tool": "song.summary", "availability": "both", "class": "read", "source": "song"}]
    rtd_case("offline_role_with_tools", t, good)
    t = copy.deepcopy(real)
    t["roles"] = [r for r in t["roles"] if r["role"] != "orchestrator"]
    rtd_case("rationale_for_unknown_role", t, good)


# ------------------------------------------------------------------ REAPER
REAPER_SRC = ROOT / ".autonomy/evidence/MG-104/reaper-20261201T2140Z"
REAPER_PY = ROOT / "scripts/daw/reaper_report_compare.py"
PICK = ["bundle-tempo-meter__full_composition.mid", "bundle-trance-104__tracks__02_bass.mid",
        "prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid", "trance-104.mid"]


def reaper_run(dst: Path, version=2, mutate=None, files=PICK):
    src_manifest = json.loads((REAPER_SRC / "inputs/manifest.json").read_text(encoding="utf-8"))
    (dst / "inputs").mkdir(parents=True, exist_ok=True)
    (dst / "reports").mkdir(parents=True, exist_ok=True)
    manifest = {"files": {f: src_manifest["files"][f] for f in files}, "smf_export_version": version}
    for f in files:
        shutil.copy2(REAPER_SRC / "inputs" / f, dst / "inputs" / f)
        rep = json.loads((REAPER_SRC / "reports" / (Path(f).stem + ".json")).read_text(encoding="utf-8"))
        if mutate:
            rep = mutate(f, rep)
        if rep is not None:
            write(dst / "reports" / (Path(f).stem + ".json"), json.dumps(rep, indent=1))
    if mutate and mutate("__manifest__", manifest) is not None:
        manifest = mutate("__manifest__", manifest)
    write(dst / "inputs/manifest.json", json.dumps(manifest, indent=2))
    return dst


def reaper_both(target, extra=()):
    old = run([PY, "-X", "utf8", "-I", str(REAPER_PY), str(target), *extra])
    new = run([str(EXE), "daw-reaper-reports", "--root", str(ROOT), str(target), *extra])
    return old, new


def only(fname, fn):
    def m(f, rep):
        if f == fname:
            fn(rep)
        return rep
    return m


def first_midi_track(rep):
    return [t for t in rep["tracks"] if t["items"]][0]


def reaper_cases():
    check = "daw-reaper-reports"
    record(check, "current-tree", *reaper_both(ROOT / ".autonomy/evidence/MG-104"))
    for run_name in ("reaper-20261201T2020Z", "reaper-20261201T2140Z"):
        record(check, "current-tree-" + run_name, *reaper_both(ROOT / ".autonomy/evidence/MG-104" / run_name))
    # write bytes (single run, --write) on two identical copies
    a = reaper_run(SCRATCH / "reaper/write_old/reaper-a")
    b = reaper_run(SCRATCH / "reaper/write_new/reaper-a")
    old = run([PY, "-X", "utf8", "-I", str(REAPER_PY), str(a), "--write"])
    new = run([str(EXE), "daw-reaper-reports", "--root", str(ROOT), str(b), "--write"])
    record(check, "write-bytes", old, new, {"bytes_equal": (a / "comparison.json").read_bytes() == (b / "comparison.json").read_bytes(),
                                            "bytes": len((a / "comparison.json").read_bytes())})
    cc_file = PICK[2]

    def cc_mut(rep):
        for t in rep["tracks"]:
            for it in t["items"]:
                lanes = it.get("midi", {}).get("cc_lanes", [])
                if lanes:
                    lanes[0]["last_value"] += 1
                    return
    plants = {
        "note_count_changed": only(PICK[0], lambda r: first_midi_track(r)["items"][0]["midi"].__setitem__("notes", first_midi_track(r)["items"][0]["midi"]["notes"] + 1)),
        "pitch_changed": only(PICK[1], lambda r: first_midi_track(r)["items"][0]["midi"].__setitem__("pitch_max", 127)),
        "first_note_moved": only(PICK[1], lambda r: first_midi_track(r)["items"][0]["midi"].__setitem__("first_note_qn", 0.5)),
        "seconds_moved": only(PICK[1], lambda r: first_midi_track(r)["items"][0]["midi"].__setitem__("last_note_end_sec", 1.25)),
        "channels_changed": only(PICK[1], lambda r: first_midi_track(r)["items"][0]["midi"].__setitem__("note_channels", [3, 1])),
        "program_changed": only(PICK[2], lambda r: [first_midi_track(r)["items"][0]["midi"].__setitem__("program_changes", [{"qn": 0, "channel": 0, "program": 99}])]),
        "controller_changed": only(cc_file, cc_mut),
        "pitch_bend_count": only(PICK[2], lambda r: first_midi_track(r)["items"][0]["midi"].__setitem__("other_channel_events", {"pitch_bend": {"count": 3}})),
        "tempo_changed": only(PICK[0], lambda r: r["tempo_timesig_markers"][0].__setitem__("bpm", r["tempo_timesig_markers"][0]["bpm"] + 2)),
        "meter_changed": only(PICK[0], lambda r: r["tempo_timesig_markers"][0].__setitem__("timesig_num", 7)),
        "extra_time_signature": only(PICK[0], lambda r: r["tempo_timesig_markers"].append({"qn": 3.5, "bpm": r["tempo_timesig_markers"][0]["bpm"], "timesig_num": 5, "timesig_den": 8})),
        "marker_renamed": only(PICK[0], lambda r: r["project_markers"][0].__setitem__("name", "Renamed") if r["project_markers"]
                               else r["project_markers"].append({"qn": 2, "name": "Planted", "region": False})),
        "region_ignored": only(PICK[0], lambda r: r["project_markers"].append({"qn": 2, "name": "Region", "region": True})),
        "track_renamed": only(PICK[0], lambda r: first_midi_track(r).__setitem__("name", "other")),
        "empty_track_added": only(PICK[0], lambda r: r["tracks"].append({"name": "empty", "items": []})),
        "item_end_info": only(PICK[0], lambda r: first_midi_track(r)["items"][0].__setitem__("end_qn", 12)),
    }
    for name, mut in plants.items():
        d = reaper_run(SCRATCH / "reaper" / name / "reaper-a", mutate=mut)
        record(check, name, *reaper_both(d, ("--write",)))
    # sha mismatch and missing report
    def sha_mut(f, obj):
        if f == "__manifest__":
            obj["files"][PICK[1]] = "0" * 64
            return obj
        return obj if f != "__manifest__" else None
    d = reaper_run(SCRATCH / "reaper/sha_mismatch/reaper-a", mutate=sha_mut)
    record(check, "sha_mismatch", *reaper_both(d, ("--write",)))
    d = reaper_run(SCRATCH / "reaper/missing_report/reaper-a", mutate=lambda f, r: None if f == PICK[2] else (r if f != "__manifest__" else None))
    record(check, "missing_report", *reaper_both(d, ("--write",)))
    # stale comparison in root mode
    root = SCRATCH / "reaper/stale_root"
    d = reaper_run(root / "reaper-a")
    run([PY, "-X", "utf8", "-I", str(REAPER_PY), str(d), "--write"])
    (d / "comparison.json").write_bytes((d / "comparison.json").read_bytes().replace(b'"agree": true', b'"agree": false', 1))
    record(check, "stale_comparison", *reaper_both(root))
    # crlf comparison passes
    root = SCRATCH / "reaper/crlf_root"
    d = reaper_run(root / "reaper-a")
    run([PY, "-X", "utf8", "-I", str(REAPER_PY), str(d), "--write"])
    (d / "comparison.json").write_bytes((d / "comparison.json").read_bytes().replace(b"\n", b"\r\n"))
    record(check, "crlf_comparison_passes", *reaper_both(root))
    # version 1 known finding (single-track file named after the song) plus a version 2 newest run
    root = SCRATCH / "reaper/v1_findings"
    ren = only(PICK[1], lambda r: first_midi_track(r).__setitem__("name", "trance-104"))
    reaper_run(root / "reaper-1", version=1, mutate=ren)
    reaper_run(root / "reaper-2", version=2)
    for d in (root / "reaper-1", root / "reaper-2"):
        run([PY, "-X", "utf8", "-I", str(REAPER_PY), str(d), "--write"])
    record(check, "v1_known_finding_accepted", *reaper_both(root))
    root2 = SCRATCH / "reaper/v2_finding_differs"
    d = reaper_run(root2 / "reaper-2", version=2, mutate=ren)
    record(check, "v2_finding_differs", *reaper_both(root2))
    root3 = SCRATCH / "reaper/newest_v1"
    d = reaper_run(root3 / "reaper-1", version=1)
    run([PY, "-X", "utf8", "-I", str(REAPER_PY), str(d), "--write"])
    record(check, "newest_run_version_1", *reaper_both(root3))
    empty = SCRATCH / "reaper/no_runs"
    empty.mkdir(parents=True, exist_ok=True)
    record(check, "no_run_directories", *reaper_both(empty))


# ------------------------------------------------------------------ Ableton
ABL_PY = ROOT / "scripts/daw/ableton_report_compare.py"
sys.path.insert(0, str(ROOT / "scripts" / "daw"))
import ableton_report_compare as abl  # noqa: E402


def live_report(mid: Path, tweak=None):
    exp = abl.expected(mid)
    tracks = [{"name": t["name"], "clips": [{"is_midi_clip": True, "notes": [[n[0], n[1], n[2], n[3], False] for n in t["notes"]]}]}
              for t in exp["tracks"]]
    meter0 = exp["meter0"]
    rep = {"modes": {m: {"tracks": copy.deepcopy(tracks), "before": {"tempo": 120.0, "signature": [4, 4]},
                         "after": {"tempo": exp["tempo0"], "signature": list(meter0)}} for m in ("arrangement", "session")}}
    if tweak:
        tweak(rep)
    return rep


def live_run(root: Path, tweak=None, with_reports=True, files=PICK[:3]):
    inputs = root / "inputs"
    reaper_run(root / "src", files=files)
    shutil.copytree(root / "src" / "inputs", inputs, dirs_exist_ok=True)
    run_dir = root / "runs" / "ableton-a"
    write(run_dir / "inputs.json", json.dumps({"inputs_dir": "../../inputs"}))
    if with_reports:
        for f in files:
            write(run_dir / "reports" / (Path(f).stem + ".json"), json.dumps(live_report(inputs / f, tweak if f == files[0] else None)))
    return run_dir


def abl_both(target, extra=()):
    old = run([PY, "-X", "utf8", "-I", str(ABL_PY), str(target), *extra])
    new = run([str(EXE), "daw-ableton-reports", "--root", str(ROOT), str(target), *extra])
    return old, new


def ableton_cases():
    check = "daw-ableton-reports"
    record(check, "current-tree", *abl_both(ROOT / ".autonomy/evidence/MG-295"))
    a = live_run(SCRATCH / "abl/write_old")
    b = live_run(SCRATCH / "abl/write_new")
    old = run([PY, "-X", "utf8", "-I", str(ABL_PY), str(a), "--write"])
    new = run([str(EXE), "daw-ableton-reports", "--root", str(ROOT), str(b), "--write"])
    record(check, "write-bytes", old, new, {"bytes_equal": (a / "comparison.json").read_bytes() == (b / "comparison.json").read_bytes(),
                                            "bytes": len((a / "comparison.json").read_bytes())})
    def t0(rep):
        return rep["modes"]["session"]["tracks"][0]
    plants = {
        "note_changed": lambda r: t0(r)["clips"][0]["notes"][0].__setitem__(0, t0(r)["clips"][0]["notes"][0][0] + 1),
        "note_moved": lambda r: t0(r)["clips"][0]["notes"][-1].__setitem__(1, t0(r)["clips"][0]["notes"][-1][1] + 0.25),
        "note_count_changed": lambda r: t0(r)["clips"][0]["notes"].pop(),
        "velocity_float_rounds": lambda r: t0(r)["clips"][0]["notes"][0].__setitem__(3, t0(r)["clips"][0]["notes"][0][3] + 0.4),
        "muted_note": lambda r: t0(r)["clips"][0]["notes"][0].__setitem__(4, True),
        "tempo_changed": lambda r: r["modes"]["arrangement"]["after"].__setitem__("tempo", 87.5),
        "signature_changed": lambda r: r["modes"]["session"]["after"].__setitem__("signature", [6, 8]),
        "load_error": lambda r: r["modes"]["session"].__setitem__("error", "browser item not found"),
        "track_renamed_info": lambda r: t0(r).__setitem__("name", "Renamed"),
        "two_clips": lambda r: t0(r)["clips"].append({"is_midi_clip": True, "notes": []}),
        "track_missing": lambda r: r["modes"]["session"]["tracks"].pop(0),
    }
    for name, tw in plants.items():
        d = live_run(SCRATCH / "abl" / name, tw)
        record(check, name, *abl_both(d, ("--write",)))
    d = live_run(SCRATCH / "abl/missing_comparison")
    record(check, "missing_comparison", *abl_both(d.parent))
    d = live_run(SCRATCH / "abl/stale_comparison")
    run([PY, "-X", "utf8", "-I", str(ABL_PY), str(d), "--write"])
    (d / "comparison.json").write_bytes((d / "comparison.json").read_bytes().replace(b'"agree": true', b'"agree": false', 1))
    record(check, "stale_comparison", *abl_both(d.parent))
    d = live_run(SCRATCH / "abl/pending", with_reports=False)
    record(check, "pending_run", *abl_both(d.parent))
    d = live_run(SCRATCH / "abl/missing_report")
    (d / "reports" / (Path(PICK[1]).stem + ".json")).unlink()
    record(check, "missing_report", *abl_both(d, ("--write",)))
    empty = SCRATCH / "abl/no_runs"
    empty.mkdir(parents=True, exist_ok=True)
    record(check, "no_run_directories", *abl_both(empty))


# ------------------------------------------------------------------ outputs
TESTS = {
    "metric-validity-table": (["governance.r6_metric_validity_table"], ["scripts/metric_validity_table.py"]),
    "role-toolsets-doc": (["core.role_toolsets_doc"], ["scripts/role_toolsets_doc.py"]),
    "daw-reaper-reports": (["governance.daw_reaper_reports"], ["scripts/daw/reaper_report_compare.py", "tests/oracles/smf_reader_independent.py"]),
    "daw-ableton-reports": (["governance.daw_ableton_reports"], ["scripts/daw/ableton_report_compare.py"]),
}


def main():
    metric_cases()
    role_cases()
    reaper_cases()
    ableton_cases()
    rec = {"batch": "R6-280", "mg": "MG-862",
           "note": "exit codes, defect counts and the first 16 hex digits of the sha256 of the sorted defect lines (every output "
                   "line except per-check agree lines and run headers); full lines in .autonomy/evidence/MG-862/parity.md",
           "checks": []}
    md = ["# MG-862 (R6-280) parity record", "",
          "Old: the Python script (`python -I scripts/...`). New: the `mg_repo_check` subcommand (`--root` the repository). "
          "Run by `.autonomy/evidence/MG-862/parity_run.py` on the branch before the Python files were deleted. Defect lines: "
          "every output line except per-check `agree` lines and `== <run>` headers, compared sorted. `Same output` compares all "
          "output lines sorted (stdout and stderr). `Bytes equal` compares the files the write modes produced. The Python "
          "scripts run with `-X utf8` so their console output is UTF-8 (without it Windows prints non-ASCII defect text in "
          "the console code page, an output-encoding difference, not a verdict difference).", ""]
    total = equal = 0
    for check, cases in RESULTS.items():
        tests, replaces = TESTS[check]
        rec["checks"].append({"check": check, "tests": tests, "replaces": replaces,
                              "cases": [{"case": c["case"], "old": c["old"], "new": c["new"]} for c in cases]})
        md += [f"## {check} (replaces {', '.join(replaces)})", "",
               "| Case | Old exit | New exit | Old defects | New defects | Same defect lines | Same output | Bytes equal |",
               "|---|---|---|---|---|---|---|---|"]
        for c in cases:
            same = c["old"] == c["new"]
            total += 1
            equal += same and c["same_output"] and c.get("bytes_equal", True)
            md.append(f"| {c['case']} | {c['old']['exit']} | {c['new']['exit']} | {c['old']['defects']} | {c['new']['defects']} | "
                      f"{'yes' if same else 'NO'} | {'yes' if c['same_output'] else 'NO'} | "
                      f"{('yes' if c['bytes_equal'] else 'NO') + ' (' + str(c['bytes']) + ' bytes)' if 'bytes_equal' in c else '-'} |")
        md.append("")
        for c in cases:
            md += [f"### {check} / {c['case']}", ""]
            if len(c["old_lines"]) > 40:
                md.append(f"{len(c['old_lines'])} old / {len(c['new_lines'])} new defect lines (digests {c['old']['defects_digest']} / "
                          f"{c['new']['defects_digest']}); first 10 old lines:")
                md += ["```text", *c["old_lines"][:10], "```"]
            else:
                md += ["Old defect lines:", "```text", *c["old_lines"], "```", "New defect lines:", "```text", *c["new_lines"], "```"]
            md += [f"Old last line: `{c['old_last']}`  ", f"New last line: `{c['new_last']}`", ""]
    md.insert(4, f"Result: {equal}/{total} cases equal (exit, defect lines, full output and written bytes).\n")
    (HERE / "parity.md").write_text("\n".join(md) + "\n", encoding="utf-8", newline="\n")
    out = ROOT / "tests/repo_check/parity/r6-280.json"
    out.write_text(json.dumps(rec, indent=2) + "\n", encoding="utf-8", newline="\n")
    print(f"parity: {equal}/{total} cases equal")
    shutil.rmtree(SCRATCH, ignore_errors=True)
    return 0 if equal == total else 1


if __name__ == "__main__":
    sys.exit(main())
