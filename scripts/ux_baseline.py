#!/usr/bin/env python3
"""MG-314: usability baseline runner, renderer and checker.

Usage:
  python -I scripts/ux_baseline.py write  --tool UX_BASELINE_EXE [--program NAME] --plan PLAN.mgl [--runs 10]
  python -I scripts/ux_baseline.py check  --tool UX_BASELINE_EXE [--program NAME] --plan PLAN.mgl [--runs 3] [--json J] [--md M]
  python -I scripts/ux_baseline.py verify [--json J] [--md M]
  python -I scripts/ux_baseline.py render [--json J]

The tool (tests/tools/ux_baseline.cpp) replays the MG-303 journeys J1..J6 on the real studio window offscreen and
prints raw JSON. `write` adds environment provenance, timing statistics and a keystroke-level-model prediction and
writes docs/lab/engineering/rounds/round3/ux/usability-baseline.json plus the Markdown rendering. `check` reruns the tool and compares every
count, outcome, discoverability flag, assist and probe with the committed baseline, then applies `verify`. `verify`
needs no tool: label, Markdown freshness, MG-302 inventory references, agreement with the MG-303 plan tables,
derived values, timing ceilings and path leaks. Every defect prints one 'DEFECT ...' line; exit 0 ok, 1 defects,
2 usage or unreadable input. Standard library only, no network. This is automated measurement, not user research.
"""
import argparse
import datetime
import importlib.util
import json
import os
import re
import statistics
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
UX = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux"
JSON_PATH = UX / "usability-baseline.json"
MD_PATH = UX / "usability-baseline.md"
TASKS = UX / "task-analysis.md"
INVENTORY = UX / "inventory.json"
LABEL = "automated measurement - not user research"
PLAN_RUN_CEILING_MS = 30000
CHECK_TOTAL_CEILING_S = 120
LEVELS = ("novice", "experienced")
JOURNEY_NAMES = {"J1": "First song", "J2": "Edit", "J3": "Revise", "J4": "Pause and resume", "J5": "Recover", "J6": "Export"}
PROBES = ("J1-F5", "J3-F1", "J4-F2", "J5-F1", "J6-F3")
ENV_FIELDS = ("qt_version", "platform", "compiler", "build_type", "cpu", "logical_cores", "os", "source_revision", "date")
COUNT_FIELDS = ("steps", "primary", "clicks", "points", "button_presses", "command_keys", "text_keys", "klm_keys", "dialogs")
DISC_FIELDS = ("visible", "via_menu", "hidden", "accessible_name", "shortcut")
# Keystroke-level model operators in seconds: Kieras (1993), S431, refining Card, Moran and Newell (1980), S430.
KLM = {"K": 0.28, "P": 1.10, "B": 0.10, "H": 0.40, "M": 1.20}
KLM_SOURCES = {"K": "S431 (average non-secretarial typist, 40 wpm; modifier keys count as keystrokes)",
               "P": "S431 (average pointing with a mouse)", "B": "S431 (press or release; a click is BB = 0.20 s)",
               "H": "S430, S431 (home hands between mouse and keyboard)",
               "M": "S431 (routine mental preparation; S430 used 1.35 s), placed before each primary step"}
# AutoCreator section 7 targets with a baseline journey: (target, plan key, step ids or None for the whole plan, limit)
TARGETS = (
    ("First song in at most 3 primary actions after setup (compose only)", "J1/experienced", ("E1", "E2", "E3"), 3),
    ("Active track switch in at most 1 action", "J2/experienced", ("E1",), 1),
    ("Audition in at most 1 action", "J2/experienced", ("E3",), 1),
    ("Resume in at most 2 actions", "J4/experienced", None, 2),
    ("Restore in at most 3 actions", "J5/experienced", None, 3),
)
LEAK_RE = re.compile(r"(?i)([a-z]:[\\/]+users[\\/]|/home/|appdata|[\\/]temp[\\/]|"
                     r"[a-z0-9._%+-]+@[a-z0-9.-]+\.[a-z]{2,})")


def _load_task_parser():
    spec = importlib.util.spec_from_file_location("task_analysis_check", ROOT / "scripts" / "task_analysis_check.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


TA = _load_task_parser()


def plan_key(p):
    return f"{p['journey']}/{p['level']}"


def mg303_plans(text):
    """{'J1/novice': [{'id','refs','primary'}...]} from the MG-303 plan tables."""
    doc = TA.parse(text)
    out = {}
    for n, j in doc["journeys"].items():
        for level in LEVELS:
            out[f"J{n}/{level}"] = [{"id": r[0], "refs": TA.REF_RE.findall(r[2]), "primary": r[4] == "yes"}
                                    for r in j[level] if len(r) == 5]
    return out


def klm_of(plan):
    ops = {k: 0 for k in KLM}
    hand = "mouse"
    for s in plan["steps"]:
        if s["primary"]:
            ops["M"] += 1
        for g in s["gestures"]:
            dev = "keyboard" if g == "K" else "mouse"
            if dev != hand:
                ops["H"] += 1
                hand = dev
            ops[g] += 1
    secs = round(sum(KLM[k] * v for k, v in ops.items()), 2)
    return {"seconds": secs, "operators": ops}


def stats(samples):
    if not samples:
        return {"samples": 0, "min": 0, "median": 0, "max": 0, "stdev": 0}
    return {"samples": len(samples), "min": round(min(samples), 1), "median": round(statistics.median(samples), 1),
            "max": round(max(samples), 1), "stdev": round(statistics.pstdev(samples), 1)}


def targets_of(plans):
    by = {plan_key(p): p for p in plans}
    rows = []
    for name, key, steps, limit in TARGETS:
        p = by.get(key)
        if p is None:
            continue
        if steps is None:
            measured = p["totals"]["primary"]
        else:
            measured = sum(s["counts"]["primary"] for s in p["steps"] if s["id"] in steps)
        if p["outcome"] == "not_possible":
            verdict = "not possible today"
        else:
            verdict = "met" if measured <= limit else "not met"
        rows.append({"target": name, "plan": key, "steps": list(steps) if steps else "all", "limit": limit,
                     "measured_primary": measured, "verdict": verdict})
    return rows


def git_revision():
    try:
        r = subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=ROOT, capture_output=True, text=True, timeout=30)
        return r.stdout.strip() or "unknown"
    except (OSError, subprocess.SubprocessError):
        return "unknown"


def run_tool(tool, plan, runs, program=None):
    env = dict(os.environ)
    env["QT_QPA_PLATFORM"] = "offscreen"
    t0 = time.monotonic()
    r = subprocess.run([str(tool), *([program] if program else []), "--plan", str(plan), "--runs", str(runs)], capture_output=True, text=True,
                       timeout=600, env=env, cwd=ROOT)
    elapsed = time.monotonic() - t0
    if r.returncode != 0:
        sys.stdout.write(r.stderr)
        raise RuntimeError(f"tool exit {r.returncode}")
    return json.loads(r.stdout), elapsed


def build_baseline(raw, revision, date):
    base = {"feature": "MG-314", "label": LABEL, "schema": 1,
            "method": "Scripted replay of the MG-303 journeys on the real studio window (offscreen) with synthetic "
                      "QTest input; counts are the input events the script delivered and the dialogs that opened; "
                      "times are software wall-clock times without human think time.",
            "runs": raw["runs"], "environment": dict(raw["environment"]),
            "ceilings": {"plan_run_ms": PLAN_RUN_CEILING_MS, "check_total_s": CHECK_TOTAL_CEILING_S},
            "klm_constants": {k: {"seconds": v, "source": KLM_SOURCES[k]} for k, v in KLM.items()}}
    base["environment"]["source_revision"] = revision
    base["environment"]["date"] = date
    plans = []
    for p in raw["plans"]:
        q = dict(p)
        q["timing"] = stats(p["elapsed_ms"])
        q["setup_timing"] = stats(p["setup_ms"])
        q["klm"] = klm_of(p)
        plans.append(q)
    base["plans"] = plans
    base["probes"] = raw["probes"]
    base["targets"] = targets_of(plans)
    return base


# ---------------------------------------------------------------------------------------------------- rendering
def _yn(b):
    return "yes" if b else "no"


def _cell(s):
    return str(s).replace("|", "\\|").replace("\n", " ")


def render(base):
    env = base["environment"]
    L = []
    L.append("# MG-314 Usability baseline")
    L.append("")
    L.append(f"**{LABEL[0].upper() + LABEL[1:]}.** No person took part. The studio was driven by a script with "
             "synthetic mouse and keyboard events, so these numbers describe the software under a fixed script, "
             "not how people use it.")
    L.append("")
    L.append(f"Generated by `python -I scripts/ux_baseline.py write` from `{base['feature']}` "
             "measurements; do not edit by hand. Journeys and step ids come from the "
             "[MG-303 task analysis](task-analysis.md); control ids come from the [MG-302 inventory](inventory.md). "
             "Research note: [mg-314-usability-baseline.md](../research/mg-314-usability-baseline.md).")
    L.append("")
    L.append("## Method")
    L.append("")
    L.append(base["method"])
    L.append("")
    L.append("- Each plan runs in a fresh studio window with temporary settings, journal, library and output folders, "
             "an empty in-memory credential store, no audio device and no network. Preconditions (for example an "
             "existing song or a written recovery journal) are prepared before timing starts and are not counted.")
    L.append("- *Primary* steps follow the MG-303 tables. *Clicks* count mouse button presses (a double-click is 2). "
             "*Command keys* count key chords such as Ctrl+G or Enter; *text keys* count typed characters. "
             "*Dialogs* count dialog windows that opened. An *assist* is a hidden panel the harness had to raise so a "
             "step could run; a person would have to find it first.")
    L.append("- Discoverability is read when a step starts: *visible* (the control is on screen, or the command is in a "
             "top-level menu), *via menu*, *hidden* (in a closed panel or an unraised tab), *accessible name* and "
             "*shortcut*.")
    L.append(f"- Time runs from the first input event to the moment the step's end condition holds, including waits for "
             f"background jobs. Window construction is timed separately. Ceiling: {base['ceilings']['plan_run_ms']} ms "
             "per plan run; below it times are reported, never asserted.")
    L.append("- *KLM* is a keystroke-level-model **prediction** of expert, error-free human time (S430, S431), not a "
             "measurement. It adds operator times for the recorded gestures and one mental operator before each "
             "primary step; system waits are not included. S430 reports about 21% prediction error for single tasks.")
    L.append("- Harness adjustments (not counted as user input): the offscreen platform does not hand activation back "
             "to the studio window when a modal dialog closes, so the harness reactivates it before a shortcut, as a "
             "desktop window manager would. In J2 N4 a synthetic double-click selected the chord cell but did not open "
             "its editor, so the measured path is click the cell and type the new symbol (the first key opens the "
             "editor), which the table also supports for people. File dialogs open in the run's output folder.")
    L.append("")
    L.append("## Environment")
    L.append("")
    L.append("| Field | Value |")
    L.append("|---|---|")
    for k in ("cpu", "logical_cores", "os", "build_type", "compiler", "qt_version", "platform", "source_revision", "date"):
        L.append(f"| {k} | {_cell(env.get(k, ''))} |")
    L.append(f"| runs per plan | {base['runs']} |")
    L.append("")
    L.append("## Summary")
    L.append("")
    L.append("| Journey | Level | Outcome | Steps | Primary | Clicks | Command keys | Text keys | Dialogs | Assists | "
             "Median ms | Min ms | Max ms | Stdev ms | KLM s (model) |")
    L.append("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    for p in base["plans"]:
        t, c = p["timing"], p["totals"]
        L.append(f"| {p['journey']} {JOURNEY_NAMES.get(p['journey'], '')} | {p['level']} | {p['outcome']} | {c['steps']} | "
                 f"{c['primary']} | {c['clicks']} | {c['command_keys']} | {c['text_keys']} | {c['dialogs']} | "
                 f"{p['assists']} | {t['median']} | {t['min']} | {t['max']} | {t['stdev']} | {p['klm']['seconds']} |")
    L.append("")
    L.append("## Round 3 targets")
    L.append("")
    L.append("Targets from AutoCreator section 7, compared with the measured primary actions.")
    L.append("")
    L.append("| Target | Plan | Steps | Limit | Measured primary | Verdict |")
    L.append("|---|---|---|---|---|---|")
    for r in base["targets"]:
        steps = r["steps"] if isinstance(r["steps"], str) else " ".join(r["steps"])
        L.append(f"| {_cell(r['target'])} | {r['plan']} | {steps} | {r['limit']} | {r['measured_primary']} | {r['verdict']} |")
    L.append("")
    L.append("## Failure probes")
    L.append("")
    L.append("MG-303 failure points replayed by the script. *Reproduced* means the scripted action showed the effect "
             "MG-303 describes.")
    L.append("")
    L.append("| Probe | Action | Observed | Reproduced |")
    L.append("|---|---|---|---|")
    for pr in base["probes"]:
        L.append(f"| {pr['id']} | {_cell(pr['action'])} | {_cell(pr['observed'])} | {_yn(pr['reproduced'])} |")
    L.append("")
    L.append("## Steps")
    for p in base["plans"]:
        L.append("")
        L.append(f"### {p['journey']} {JOURNEY_NAMES.get(p['journey'], '')}, {p['level']}")
        L.append("")
        L.append(f"Outcome: **{p['outcome']}**. Evidence: {_cell(p['evidence'])}. Setup median "
                 f"{p['setup_timing']['median']} ms. KLM operators: "
                 + ", ".join(f"{k} {v}" for k, v in p["klm"]["operators"].items()) + ".")
        L.append("")
        L.append("| Step | Method | Primary | Clicks | Command keys | Text keys | Dialogs | Visible | Via menu | Hidden | "
                 "Accessible name | Shortcut | Assist | References |")
        L.append("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|")
        for s in p["steps"]:
            c, d = s["counts"], s["discoverability"]
            refs = " ".join(f"`{r}`" for r in s["refs"])
            L.append(f"| {s['id']} | {s['method']} | {_yn(s['primary'])} | {c['clicks']} | {c['command_keys']} | "
                     f"{c['text_keys']} | {c['dialogs']} | {_yn(d['visible'])} | {_yn(d['via_menu'])} | {_yn(d['hidden'])} | "
                     f"{_yn(d['accessible_name'])} | {_yn(d['shortcut'])} | {_cell(s['assist']) or '-'} | {refs} |")
    L.append("")
    L.append("## KLM operator values")
    L.append("")
    L.append("| Operator | Seconds | Source |")
    L.append("|---|---|---|")
    for k, v in base["klm_constants"].items():
        L.append(f"| {k} | {v['seconds']} | {_cell(v['source'])} |")
    L.append("")
    L.append("## What this measurement cannot show")
    L.append("")
    L.append("- Whether people can find, learn or understand these paths: the script already knows every step (S434).")
    L.append("- Human task time: there is no reading, searching, thinking or hesitation; the KLM column is a model.")
    L.append("- Errors people make: the script makes none, so error counts here are script errors (0) and replayed "
             "failure points, not observed mistakes.")
    L.append("- Satisfaction, trust or musical quality, and whether playback sounded right (no audio device was used).")
    L.append("- Behaviour on other hosts, screen sizes, DPI settings or with assistive technology.")
    L.append("")
    L.append("## Reproduce")
    L.append("")
    L.append("```powershell")
    L.append("cmake --build --preset windows-msvc-release --target mg_studio_tests -j 16")
    L.append("python -I scripts/ux_baseline.py write --tool <build>/Release/mg_studio_tests.exe --program ux_baseline "
             "--plan tests/fixtures/mgl/workbench/plan.mgl --runs 10")
    L.append('ctest --preset windows-msvc-release -R "^ux\\.usability_baseline"')
    L.append("```")
    L.append("")
    return "\n".join(L)


# ---------------------------------------------------------------------------------------------------- checking
def verify(base, md_text, tasks_text, inventory):
    errs = []
    if base.get("label") != LABEL:
        errs.append(f"DEFECT label: JSON label must be '{LABEL}'")
    if LABEL not in md_text.replace("Automated measurement", "automated measurement"):
        errs.append("DEFECT label: Markdown does not carry the label")
    env = base.get("environment", {})
    for f in ENV_FIELDS:
        if f not in env or env[f] in ("", None):
            errs.append(f"DEFECT environment: field '{f}' missing")
    ids = TA.inventory_ids(inventory)
    expected = mg303_plans(tasks_text)
    plans = {plan_key(p): p for p in base.get("plans", [])}
    runs = base.get("runs", 0)
    for j in JOURNEY_NAMES:
        for level in LEVELS:
            key = f"{j}/{level}"
            p = plans.get(key)
            if p is None:
                errs.append(f"DEFECT {key}: plan missing")
                continue
            if p.get("outcome") not in ("completed", "not_possible"):
                errs.append(f"DEFECT {key}: outcome '{p.get('outcome')}' (script error or unknown)")
            exp = expected.get(key, [])
            got = [s["id"] for s in p["steps"]]
            if got != [e["id"] for e in exp]:
                errs.append(f"DEFECT {key}: step ids {got} differ from MG-303 {[e['id'] for e in exp]}")
            for s, e in zip(p["steps"], exp):
                if s["id"] != e["id"]:
                    continue
                if sorted(s["refs"]) != sorted(e["refs"]):
                    errs.append(f"DEFECT {key} {s['id']}: references differ from MG-303")
                if s["primary"] != e["primary"]:
                    errs.append(f"DEFECT {key} {s['id']}: primary flag differs from MG-303")
                if s["counts"]["primary"] != int(s["primary"]):
                    errs.append(f"DEFECT {key} {s['id']}: executed primary count does not match the flag")
            for s in p["steps"]:
                for r in s["refs"]:
                    if r not in ids:
                        errs.append(f"DEFECT {key} {s['id']}: unknown inventory reference {r}")
            if p["totals"]["primary"] != sum(e["primary"] for e in exp):
                errs.append(f"DEFECT {key}: primary total {p['totals']['primary']} differs from MG-303 summary "
                            f"{sum(e['primary'] for e in exp)}")
            for f in COUNT_FIELDS:
                if p["totals"].get(f) != sum(s["counts"].get(f, 0) for s in p["steps"]):
                    errs.append(f"DEFECT {key}: totals.{f} is not the sum of its steps")
            if p.get("assists") != sum(1 for s in p["steps"] if s.get("assist")):
                errs.append(f"DEFECT {key}: assists do not match the steps")
            if len(p.get("elapsed_ms", [])) != runs:
                errs.append(f"DEFECT {key}: {len(p.get('elapsed_ms', []))} timing samples, expected {runs}")
            for ms in p.get("elapsed_ms", []):
                if ms > PLAN_RUN_CEILING_MS:
                    errs.append(f"DEFECT {key}: run took {ms} ms, ceiling {PLAN_RUN_CEILING_MS} ms")
            if p.get("timing") != stats(p.get("elapsed_ms", [])):
                errs.append(f"DEFECT {key}: timing summary does not match the samples")
            if p.get("klm") != klm_of(p):
                errs.append(f"DEFECT {key}: KLM prediction does not match the gestures")
    got_probes = [pr.get("id") for pr in base.get("probes", [])]
    for pid in PROBES:
        if pid not in got_probes:
            errs.append(f"DEFECT probe {pid}: missing")
    if base.get("plans") and base.get("targets") != targets_of(base["plans"]):
        errs.append("DEFECT targets: target table does not match the measured plans")
    blob = json.dumps(base, ensure_ascii=False) + md_text
    m = LEAK_RE.search(blob)
    if m:
        errs.append(f"DEFECT leak: output contains a path or address fragment '{m.group(0)}'")
    if md_text != render(base):
        errs.append("DEFECT markdown: usability-baseline.md is stale (re-run write)")
    return errs


def compare(base, raw):
    """Counts, outcomes, discoverability, assists and probes of a fresh tool run against the committed baseline."""
    errs = []
    if raw.get("runs", 0) < 1:
        errs.append("DEFECT rerun: no runs")
    now = {plan_key(p): p for p in raw.get("plans", [])}
    for p in base.get("plans", []):
        key = plan_key(p)
        q = now.get(key)
        if q is None:
            errs.append(f"DEFECT {key}: missing from the rerun")
            continue
        if q["outcome"] != p["outcome"]:
            errs.append(f"DEFECT {key}: outcome {q['outcome']} differs from baseline {p['outcome']}")
        if q["totals"] != p["totals"]:
            for f in COUNT_FIELDS:
                if q["totals"].get(f) != p["totals"].get(f):
                    errs.append(f"DEFECT {key}: {f} {q['totals'].get(f)} differs from baseline {p['totals'].get(f)}")
        if q.get("assists") != p.get("assists"):
            errs.append(f"DEFECT {key}: assists {q.get('assists')} differ from baseline {p.get('assists')}")
        for s, t in zip(p["steps"], q["steps"]):
            if s["counts"] != t["counts"] or s["gestures"] != t["gestures"]:
                errs.append(f"DEFECT {key} {s['id']}: step counts differ from baseline")
            if s["discoverability"] != t["discoverability"]:
                errs.append(f"DEFECT {key} {s['id']}: discoverability differs from baseline")
            if s.get("assist") != t.get("assist"):
                errs.append(f"DEFECT {key} {s['id']}: assist differs from baseline")
        if len(p["steps"]) != len(q["steps"]):
            errs.append(f"DEFECT {key}: step count differs from baseline")
        for ms in q.get("elapsed_ms", []):
            if ms > PLAN_RUN_CEILING_MS:
                errs.append(f"DEFECT {key}: rerun took {ms} ms, ceiling {PLAN_RUN_CEILING_MS} ms")
    probes = {pr["id"]: pr for pr in raw.get("probes", [])}
    for pr in base.get("probes", []):
        q = probes.get(pr["id"])
        if q is None:
            errs.append(f"DEFECT probe {pr['id']}: missing from the rerun")
        elif (q["reproduced"], q["observed"]) != (pr["reproduced"], pr["observed"]):
            errs.append(f"DEFECT probe {pr['id']}: observation differs from baseline")
    return errs


def _read(path):
    return Path(path).read_text(encoding="utf-8")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("command", choices=("write", "check", "verify", "render"))
    ap.add_argument("--tool")
    ap.add_argument("--program", default=None)
    ap.add_argument("--plan", default=str(ROOT / "tests" / "fixtures" / "mgl" / "workbench" / "plan.mgl"))
    ap.add_argument("--runs", type=int)
    ap.add_argument("--json", default=str(JSON_PATH))
    ap.add_argument("--md", default=str(MD_PATH))
    ap.add_argument("--tasks", default=str(TASKS))
    ap.add_argument("--inventory", default=str(INVENTORY))
    a = ap.parse_args(argv)
    if a.command in ("write", "check") and not a.tool:
        print("usage: --tool is required for write and check")
        return 2
    try:
        tasks_text = _read(a.tasks)
        inventory = json.loads(_read(a.inventory))
    except (OSError, ValueError) as e:
        print(f"ERROR cannot read inputs: {e}")
        return 2
    if a.command == "write":
        try:
            raw, _ = run_tool(a.tool, a.plan, a.runs or 10, a.program)
        except (RuntimeError, OSError, ValueError, subprocess.SubprocessError) as e:
            print(f"ERROR tool failed: {e}")
            return 1
        base = build_baseline(raw, git_revision(), datetime.date.today().isoformat())
        Path(a.json).write_text(json.dumps(base, indent=1, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")
        Path(a.md).write_text(render(base), encoding="utf-8", newline="\n")
        errs = verify(base, render(base), tasks_text, inventory)
        for e in errs:
            print(e)
        print(f"wrote {Path(a.json).name} and {Path(a.md).name}: {len(base['plans'])} plans, {len(base['probes'])} probes, "
              f"{base['runs']} runs, {len(errs)} defects")
        return 1 if errs else 0
    try:
        base = json.loads(_read(a.json))
    except (OSError, ValueError) as e:
        print(f"ERROR cannot read baseline: {e}")
        return 2
    if a.command == "render":
        sys.stdout.write(render(base))
        return 0
    try:
        md_text = _read(a.md)
    except OSError as e:
        print(f"ERROR cannot read Markdown: {e}")
        return 2
    errs = verify(base, md_text, tasks_text, inventory)
    runs = base.get("runs", 0)
    if a.command == "check":
        runs = a.runs or 3
        try:
            raw, elapsed = run_tool(a.tool, a.plan, runs, a.program)
        except (RuntimeError, OSError, ValueError, subprocess.SubprocessError) as e:
            print(f"DEFECT tool: {e}")
            return 1
        errs += compare(base, raw)
        if elapsed > CHECK_TOTAL_CEILING_S:
            errs.append(f"DEFECT time: rerun took {elapsed:.1f} s, ceiling {CHECK_TOTAL_CEILING_S} s")
    for e in errs:
        print(e)
    print(f"usability baseline: {len(base.get('plans', []))} plans, {len(base.get('probes', []))} probes, {runs} runs, "
          f"{len(errs)} defects")
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main())
