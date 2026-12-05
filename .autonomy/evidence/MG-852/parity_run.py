"""MG-852 (R6-276) parity driver (evidence only; run once before the Python scripts are deleted).

Runs every ported script beside its mg_repo_check subcommand on the recorded reports of its CTests, on every fixture of
tests/fixtures/perf in smoke and strict mode, on the fixture selftest, on unreadable input, without a report, and on
planted over-budget reports written under out/; for the performance gate also `check` on the three recorded summaries
and the five fixtures and `run` on copies of the three recorded run folders (exit code, stdout and the sha256 of
gate.json and gate.md compared). Writes .autonomy/evidence/MG-852/parity.md and tests/repo_check/parity/r6-276.json.

Usage (from the slot root): python -I .autonomy/evidence/MG-852/parity_run.py BUILD_EXE
"""
import copy
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path.cwd()
EXE = str(Path(sys.argv[1]).resolve())
OUT = ROOT / "out" / "mg852" / "parity"
FIX = "tests/fixtures/perf"
EV = ".autonomy/evidence"

CHECKS = [
    # check, script, strict flag, tests, record cases (test, args), fixtures (file, ...)
    ("perf-baseline", "perf_baseline_check.py", "--baseline",
     ["perf.studio_baseline_checker", "perf.studio_baseline_record"],
     [("perf.studio_baseline_record", [f"{EV}/MG-542/baseline-run1.json", f"{EV}/MG-542/baseline-run2.json", "--baseline"])],
     ["baseline_valid.json", "baseline_debug.json", "baseline_missing_journey.json", "baseline_bad_stats.json",
      "baseline_missing_metadata.json"]),
    ("frame-budget", "frame_budget_check.py", "--record",
     ["perf.frame_budget_checker", "perf.frame_budget_record"],
     [("perf.frame_budget_record", [f"{EV}/MG-544/frame-budget.json", "--record"])],
     ["frame_budget_valid.json", "frame_budget_missing_row.json", "frame_budget_bad_label.json",
      "frame_budget_bad_runs.json", "frame_budget_no_overlay.json"]),
    ("interaction-latency", "interaction_latency_check.py", "--record",
     ["perf.interaction_latency_checker", "perf.interaction_latency_fix_record", "perf.interaction_latency_record"],
     [("perf.interaction_latency_fix_record", [f"{EV}/MG-545/fix-after.json", "--record"]),
      ("perf.interaction_latency_record", [f"{EV}/MG-545/latency.json", "--record"])],
     ["interaction_latency_valid.json", "interaction_latency_missing_row.json", "interaction_latency_bad_label.json",
      "interaction_latency_label_on_core.json", "interaction_latency_unverified.json",
      "interaction_latency_v2_valid.json", "interaction_latency_v2_missing_store_row.json",
      "interaction_latency_v2_bad_store_label.json", "interaction_latency_v2_no_store_mode.json"]),
    ("workspace-scale", "workspace_scale_check.py", "--record",
     ["perf.workspace_scale_checker", "perf.workspace_scale_record"],
     [("perf.workspace_scale_record", [f"{EV}/MG-546/scale.json", "--record"])],
     ["workspace_scale_valid.json", "workspace_scale_scan.json", "workspace_scale_pruned.json",
      "workspace_scale_wal.json", "workspace_scale_ratio.json"]),
    ("memory-budget", "memory_budget_check.py", "--record",
     ["perf.memory_budget_checker", "perf.memory_budget_record"],
     [("perf.memory_budget_record", [f"{EV}/MG-548/memory.json", "--record"])],
     ["memory_budget_valid.json", "memory_budget_cap_violated.json", "memory_budget_bad_slope.json",
      "memory_budget_missing_row.json"]),
    ("startup-resume", "startup_resume_check.py", "--record",
     ["perf.startup_resume_checker", "perf.startup_resume_record"],
     [("perf.startup_resume_record", [f"{EV}/MG-550/startup.json", "--record"])],
     ["startup_resume_valid.json", "startup_resume_missing_row.json", "startup_resume_bad_p95.json",
      "startup_resume_promised.json", "startup_resume_no_recovery.json"]),
]
GATE_TESTS = ["perf.performance_gate_checker", "perf.performance_gate_record", "perf.performance_gate_rerun_record"]
GATE_RUNS = ["run-20261201T173942Z", "run-20261201T175404Z", "run-20261201T183644Z"]
GATE_FIXTURES = ["performance_gate_valid.json", "performance_gate_no_host.json", "performance_gate_missing_metric.json",
                 "performance_gate_false_target.json", "performance_gate_hidden_regression.json"]


def run(cmd):
    p = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace")
    out = p.stdout.replace(str(ROOT), "<root>").replace(str(ROOT).replace("\\", "/"), "<root>")
    return p.returncode, out


def verdict(code, out):
    errs = sorted(line for line in out.splitlines() if line.startswith("ERROR"))
    digest = hashlib.sha256("\n".join(errs).encode("utf-8")).hexdigest()[:16]
    return {"exit": code, "defects": len(errs), "defects_digest": digest}


def old_cmd(script, args):
    return [sys.executable, "-I", f"scripts/{script}"] + args


def new_cmd(check, args):
    return [EXE, check, "--root", str(ROOT)] + args


def write_json(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")


def plants():
    """Planted over-budget and malformed reports (written under out/, never committed)."""
    fx = lambda n: json.loads((ROOT / FIX / n).read_text(encoding="utf-8"))
    out = {}

    b = fx("baseline_valid.json")
    b["journeys"][0]["p95_ms"] = 9.5
    out["perf-baseline"] = [("planted-p95-above-max", b, False)]
    d = fx("baseline_valid.json")
    d["metadata"]["build_config"] = "Debug"
    out["perf-baseline"].append(("planted-debug-baseline", d, True))
    pp = fx("baseline_valid.json")
    pp["metadata"]["cpu"] = "C" + ":" + "\\" + "Users" + "\\" + "someone" + "\\" + "cpu"
    out["perf-baseline"].append(("planted-personal-path", pp, False))

    def over(rows, pred, ms, label=None):
        for r in rows:
            if pred(r):
                for run_ in r["runs"]:
                    run_["p95_ms"] = ms
                    run_["max_ms"] = ms + 1.0
                r["p95_median_ms"] = ms
                r["p95_spread_ms"] = 0.0
                if label:
                    r[label] = True
                return
        raise KeyError("row")

    f = fx("frame_budget_valid.json")
    over(f["rows"], lambda r: (r["case"], r["gesture"], r["path"]) == ("song160", "scroll", "raster"), 20.0)
    f2 = fx("frame_budget_valid.json")
    over(f2["rows"], lambda r: (r["case"], r["gesture"], r["path"]) == ("notes100k", "zoom", "raster"), 40.0)
    out["frame-budget"] = [("planted-over-16.7-labelled-met", f, False), ("planted-over-33-labelled-met", f2, True)]

    i = fx("interaction_latency_valid.json")
    over(i["rows"], lambda r: (r["case"], r["interaction"]) == ("song160", "click_select"), 150.0, "meets_100")
    out["interaction-latency"] = [("planted-click-over-100-labelled-met", i, False)]

    w = fx("workspace_scale_valid.json")
    w["memory_ratio"], w["memory_ratio_ok"] = 1.6, True
    w2 = fx("workspace_scale_valid.json")
    w2["sizes"][0] = "not an object"  # the script raises: exit 1, no ERROR line
    out["workspace-scale"] = [("planted-ratio-over-1.25-labelled-ok", w, False), ("planted-size-not-object", w2, False)]

    m = fx("memory_budget_valid.json")
    for r in m["rows"]:
        if (r["case"], r["kind"]) == ("song160", "legacy_history_capped"):
            r["history_bytes_max"] = r["cap_bytes"] + 1
    m2 = fx("memory_budget_valid.json")
    for r in m2["rows"]:
        if (r["case"], r["kind"]) == ("notes100k", "workspace_versions"):
            cb, n, base = r["copy_bytes"], r["versions"], r["private_bytes"][0]
            pb = [base + k * cb for k in range(n)]
            half = n // 2
            ys = pb[half:]
            nn = len(ys)
            sx, sy = sum(range(nn)), sum(ys)
            sxx, sxy = sum(k * k for k in range(nn)), sum(k * y for k, y in enumerate(ys))
            r.update(private_bytes=pb, slope_bytes_per_version=(nn * sxy - sx * sy) / (nn * sxx - sx * sx),
                     retained_growth_bytes=pb[half] - pb[0], peak_growth_bytes=pb[-1] - pb[0], retained_ok=False)
    out["memory-budget"] = [("planted-history-over-cap", m, False), ("planted-retained-per-version", m2, True)]

    s = fx("startup_resume_valid.json")
    s["rows"][0]["meets_target"] = True
    out["startup-resume"] = [("planted-speed-label", s, False)]
    return out


def main():
    if OUT.exists():
        shutil.rmtree(OUT)
    OUT.mkdir(parents=True)
    (OUT / "not-json.json").write_text("{not json\n", encoding="utf-8")
    planted = plants()
    record = {"batch": "R6-276", "mg": "MG-852",
              "note": "exit codes, defect counts and the first 16 hex digits of the sha256 of the sorted ERROR lines; "
                      "full table in .autonomy/evidence/MG-852/parity.md",
              "checks": []}
    md = ["# MG-852 (R6-276) parity: Python scripts vs mg_repo_check subcommands", "",
          f"Driver: `python -I .autonomy/evidence/MG-852/parity_run.py <mg_repo_check>` from the slot root; revision "
          f"{subprocess.run(['git', 'rev-parse', '--short', 'HEAD'], cwd=ROOT, capture_output=True, text=True).stdout.strip()}.",
          "Verdict = exit code, number of `ERROR` lines, first 16 hex digits of the sha256 of the sorted `ERROR` lines;",
          "`stdout` = the whole standard output is byte-identical. Planted reports live under out/ (not committed).", ""]
    total = differ = 0

    def add(entry, rows, case, old_args, new_args, script, check):
        nonlocal total, differ
        oc, oo = run(old_cmd(script, old_args))
        nc, no = run(new_cmd(check, new_args))
        ov, nv = verdict(oc, oo), verdict(nc, no)
        same = ov == nv
        total += 1
        differ += 0 if same else 1
        entry["cases"].append({"case": case, "old": ov, "new": nv})
        rows.append(f"| {case} | {ov['exit']} / {ov['defects']} / {ov['defects_digest']} | "
                    f"{nv['exit']} / {nv['defects']} / {nv['defects_digest']} | {'yes' if oo == no else 'no'} | "
                    f"{'equal' if same else 'DIFFERENT'} |")
        if oo != no:
            rows.append(f"|  | old: `{oo.strip()[:300]}` | new: `{no.strip()[:300]}` | | |")

    for check, script, strict, tests, records, fixtures in CHECKS:
        entry = {"check": check, "tests": tests, "replaces": [f"scripts/{script}"], "cases": []}
        rows = [f"## {check} (was scripts/{script})", "", "| Case | Old exit / defects / digest | New | stdout | Verdict |",
                "|---|---|---|---|---|"]
        first = True
        for test, args in records:
            add(entry, rows, "current-tree" if first else f"record:{test}", args, args, script, check)
            first = False
        add(entry, rows, "selftest", ["--selftest", FIX], ["--selftest", FIX], script, check)
        for fx in fixtures:
            for mode in ([], [strict]):
                a = [f"{FIX}/{fx}"] + mode
                add(entry, rows, f"{fx}{' ' + strict if mode else ''}", a, a, script, check)
        for name, data, strict_mode in planted.get(check, []):
            p = OUT / f"{name}.json"
            write_json(p, data)
            a = [str(p.relative_to(ROOT))] + ([strict] if strict_mode else [])
            add(entry, rows, name, a, a, script, check)
        add(entry, rows, "unreadable-missing", ["out/mg852/parity/missing.json"], ["out/mg852/parity/missing.json"], script, check)
        add(entry, rows, "unreadable-not-json", ["out/mg852/parity/not-json.json"], ["out/mg852/parity/not-json.json"], script, check)
        add(entry, rows, "no-report", [], [], script, check)
        add(entry, rows, "both-modes", [f"{FIX}/{fixtures[0]}", strict, "--smoke"], [f"{FIX}/{fixtures[0]}", strict, "--smoke"], script, check)
        record["checks"].append(entry)
        md += rows + [""]

    # performance gate
    script, check = "performance_gate.py", "performance-gate"
    entry = {"check": check, "tests": GATE_TESTS, "replaces": [f"scripts/{script}"], "cases": []}
    rows = [f"## {check} (was scripts/{script})", "", "| Case | Old exit / defects / digest | New | stdout | Verdict |",
            "|---|---|---|---|---|"]
    add(entry, rows, "current-tree", ["check", f"{EV}/MG-551/run-20261201T175404Z/gate.json"],
        ["check", f"{EV}/MG-551/run-20261201T175404Z/gate.json"], script, check)
    for r in ("run-20261201T183644Z", "run-20261201T173942Z"):
        add(entry, rows, f"check:{r}", ["check", f"{EV}/MG-551/{r}/gate.json"], ["check", f"{EV}/MG-551/{r}/gate.json"], script, check)
    add(entry, rows, "selftest", ["--selftest", FIX], ["--selftest", FIX], script, check)
    for fx in GATE_FIXTURES:
        add(entry, rows, f"check:{fx}", ["check", f"{FIX}/{fx}"], ["check", f"{FIX}/{fx}"], script, check)
    add(entry, rows, "check-unreadable", ["check", "out/mg852/parity/missing.json"], ["check", "out/mg852/parity/missing.json"], script, check)
    add(entry, rows, "manifest-unreadable", ["check", f"{FIX}/{GATE_FIXTURES[0]}", "--manifest", "out/mg852/parity/not-json.json"],
        ["check", f"{FIX}/{GATE_FIXTURES[0]}", "--manifest", "out/mg852/parity/not-json.json"], script, check)
    add(entry, rows, "no-mode", [], [], script, check)
    run_rows = ["", "Gate `run` on copies of the recorded run folders (gate.json/gate.md removed first; old and new each",
                "write into their own copy):", "", "| Run | Args | Old exit | New exit | stdout | gate.json sha256 old = new | gate.md sha256 old = new |",
                "|---|---|---|---|---|---|---|"]
    for rname in GATE_RUNS:
        for extra in ([], ["--contaminated", "frame=planted concurrent load", "--contaminated", "studio=second"]):
            dirs = {}
            for side in ("old", "new"):
                d = OUT / side / rname
                if d.exists():
                    shutil.rmtree(d)
                shutil.copytree(ROOT / EV / "MG-551" / rname, d)
                for g in ("gate.json", "gate.md"):
                    (d / g).unlink(missing_ok=True)
                dirs[side] = d
            oc, oo = run(old_cmd(script, ["run", str(dirs["old"].relative_to(ROOT))] + extra))
            nc, no = run(new_cmd(check, ["run", str(dirs["new"].relative_to(ROOT))] + extra))
            h = {s: {g: hashlib.sha256((dirs[s] / g).read_bytes()).hexdigest() for g in ("gate.json", "gate.md")} for s in dirs}
            same = oc == nc and oo == no and h["old"] == h["new"]
            total += 1
            differ += 0 if same else 1
            case = f"run:{rname}{':contaminated' if extra else ''}"
            v = {"exit": oc, "defects": 0, "defects_digest": h["old"]["gate.json"][:16]}
            w = {"exit": nc, "defects": 0, "defects_digest": h["new"]["gate.json"][:16]}
            entry["cases"].append({"case": case, "old": v, "new": w})
            run_rows.append(f"| {rname} | {' '.join(extra) or '-'} | {oc} | {nc} | {'yes' if oo == no else 'no'} | "
                            f"{h['old']['gate.json'][:16]} {'=' if h['old']['gate.json'] == h['new']['gate.json'] else '!='} "
                            f"{h['new']['gate.json'][:16]} | {h['old']['gate.md'][:16]} "
                            f"{'=' if h['old']['gate.md'] == h['new']['gate.md'] else '!='} {h['new']['gate.md'][:16]} |")
    record["checks"].append(entry)
    md += rows + run_rows + [""]
    md += [f"Total cases: {total}; verdicts that differ: {differ}.", ""]
    (ROOT / EV / "MG-852" / "parity.md").write_text("\n".join(md), encoding="utf-8")
    write_json(ROOT / "tests" / "repo_check" / "parity" / "r6-276.json", record)
    print(f"parity: {total} cases, {differ} differ")
    return 1 if differ else 0


if __name__ == "__main__":
    sys.exit(main())
