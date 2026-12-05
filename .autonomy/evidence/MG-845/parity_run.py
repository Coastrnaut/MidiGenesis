#!/usr/bin/env python3
"""MG-845 (R6-269) parity driver (evidence only; run with `python -I` before the Python checks are deleted).

Runs each old Python check and its mg_repo_check subcommand on the current tree and on every planted case of the old
negative harnesses (tests/scripts/test_design_tokens.py, test_ux_wireframes.py, test_ux_baseline.py) and of the
palette oracle (tests/scripts/pianoroll_palette_oracle.py). Each planted tree is built twice at the same path (once per
side), so the old and the new check see byte-identical input and identical paths. Mutations that the old harness
followed with a regeneration (`design_tokens.py report`, `ux_wireframes.py render`) are followed by the old generator
on the old side and the new subcommand (`design-tokens report`, `ux-wireframes render`) on the new side, so the
generators are compared too. Tool-driven checks (ux-baseline check, design-tokens oracle) get the same tool output on
both sides: the old script starts a stand-in program that prints a saved output, the new subcommand reads the saved
file through --raw/--tool-exit/--tool-stderr/--elapsed-s (as the CTest driver passes it); the current-tree case runs
the real program (the studio replay offscreen with a timeout, the palette dump) once per side.

Writes parity.md (exit codes and defect lines) beside this file and tests/repo_check/parity/r6-269.json (exit codes,
defect counts, the first 16 hex digits of the sha256 of the sorted defect lines). Paths in both are repo-relative.

  python -I parity_run.py <repo root> <build dir with mg_repo_check, mg_core_tests, mg_studio_tests> <Qt bin dir>
"""
import copy
import hashlib
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(sys.argv[1]).resolve()
BIN = Path(sys.argv[2]).resolve()
QT_BIN = Path(sys.argv[3]).resolve()
EXE = BIN / "mg_repo_check.exe"
CORE_TESTS = BIN / "mg_core_tests.exe"
STUDIO_TESTS = BIN / "mg_studio_tests.exe"
HERE = Path(__file__).resolve().parent
PY = sys.executable
DESIGN = "docs/lab/engineering/rounds/round3/design"
UX = "docs/lab/engineering/rounds/round3/ux"
PLAN = ROOT / "tests/fixtures/mgl/workbench/plan.mgl"

spec = importlib.util.spec_from_file_location("ux_baseline", ROOT / "scripts/ux_baseline.py")
UB = importlib.util.module_from_spec(spec)
spec.loader.exec_module(UB)


def run(argv, cwd=None, env=None, timeout=600):
    r = subprocess.run(argv, capture_output=True, text=True, encoding="utf-8", errors="replace", cwd=cwd, env=env,
                       timeout=timeout)
    return r.returncode, r.stdout + r.stderr


def defects(out, prefixes):
    return sorted(l for l in out.splitlines() if l.startswith(prefixes))


def verdict(rc, out, prefixes):
    d = defects(out, prefixes)
    return {"exit": rc, "defects": len(d), "defects_digest": hashlib.sha256("\n".join(d).encode("utf-8")).hexdigest()[:16]}, d


def redact(text, tmp):
    return text.replace(str(tmp), "<tmp>").replace(str(ROOT), "<root>").replace(str(BIN), "<build>")


def sub1(path, pattern, repl):
    text = path.read_text(encoding="utf-8")
    new, n = re.subn(pattern, repl, text, count=1)
    if n != 1:
        raise SystemExit(f"pattern not found: {pattern} in {path.name}")
    path.write_text(new, encoding="utf-8")


# ---------------------------------------------------------------- design tokens (tests/scripts/test_design_tokens.py)
def dt_case(mutate=None, report=True, icon=None):
    """Returns plant(root, side): copies the design folder, applies one mutation, regenerates with that side's tool."""
    def plant(root, side):
        shutil.copytree(ROOT / DESIGN, root / DESIGN)
        tok = root / DESIGN / "tokens.json"
        if mutate:
            d = json.loads(tok.read_text(encoding="utf-8"))
            mutate(d)
            tok.write_text(json.dumps(d, indent=2), encoding="utf-8")
            if report:
                if side == "old":
                    run([PY, "-I", "-X", "utf8", str(ROOT / "scripts/design_tokens.py"), "report", "--root", str(root)])
                else:
                    run([str(EXE), "design-tokens", "--root", str(root), "report"])
        if icon:
            icon(root / DESIGN / "icons")
    return plant


def colors(d, theme):
    return d["themes"][theme]["colors"]


def palette_dup(d):
    p = d["trackPalette"]["dark"]
    p[5] = p[4]


def icon_edit(name, old, new, count=-1):
    def f(icons):
        p = icons / name
        t = p.read_text(encoding="utf-8")
        p.write_text(t.replace(old, new) if count < 0 else t.replace(old, new, count), encoding="utf-8")
    return f


DT_CASES = [
    ("baseline_passes", dt_case()),
    ("low_contrast_text", dt_case(lambda d: colors(d, "light").update(textSecondary="#B0B0B8"))),
    ("low_contrast_ui", dt_case(lambda d: colors(d, "dark").update(border="#3A3B40"))),
    ("high_contrast_text_needs_seven", dt_case(lambda d: colors(d, "high-contrast").update(link="#3D7BD9"))),
    ("missing_token_in_one_theme", dt_case(lambda d: colors(d, "dark").pop("statusDraft"))),
    ("pair_unknown_token", dt_case(lambda d: d["pairs"].append({"fg": "nope", "bg": "window", "kind": "text", "use": "x"}))),
    ("palette_low_contrast", dt_case(lambda d: d["trackPalette"]["light"].__setitem__(3, "#E8E8F0"))),
    ("palette_cvd_collision", dt_case(palette_dup)),
    ("palette_length", dt_case(lambda d: d["trackPalette"]["light"].pop())),
    ("status_without_icon", dt_case(lambda d: d["status"]["saved"].update(icon="missing-icon"))),
    ("status_label_not_glossary", dt_case(lambda d: d["status"]["saved"].update(label="Synced"))),
    ("icon_raster", dt_case(icon=icon_edit("play.svg", "</svg>", '<image width="1" height="1"/></svg>'))),
    ("icon_external_href", dt_case(icon=icon_edit("stop.svg", "</svg>", '<use href="https://example.invalid/a.svg#x"/></svg>'))),
    ("icon_fixed_colour", dt_case(icon=icon_edit("lock.svg", 'stroke="currentColor"', 'stroke="#FF0000"', 1))),
    ("icon_missing_file", dt_case(icon=lambda icons: (icons / "loop.svg").unlink())),
    ("font_too_small", dt_case(lambda d: d["typography"]["ramp"]["caption"].update(size=10))),
    ("spacing_grid", dt_case(lambda d: d["spacing"].update(sm=6))),
    ("control_min", dt_case(lambda d: d["sizes"].update(controlMin=20))),
    ("motion_reduced", dt_case(lambda d: d["motion"]["panel"].update(reducedMs=120))),
    ("unknown_qt_role", dt_case(lambda d: d["qt"].update(Fancy="text"))),
    ("missing_windows_mapping", dt_case(lambda d: d["windowsHighContrast"].pop("link"))),
    ("focus_pair_required", dt_case(lambda d: d.__setitem__("pairs", [p for p in d["pairs"] if p["fg"] != "focus"]))),
    ("stale_table", dt_case(lambda d: colors(d, "light").update(text="#111114"), report=False)),
    ("malformed_tokens_json", dt_case(icon=lambda icons: (icons.parent / "tokens.json").write_text("{", encoding="utf-8"))),
]


def dt_old(root):
    return run([PY, "-I", "-X", "utf8", str(ROOT / "scripts/design_tokens.py"), "check", "--root", str(root)])


def dt_new(root):
    return run([str(EXE), "design-tokens", "--root", str(root), "check"])


# ---------------------------------------------------------------- wireframes (tests/scripts/test_ux_wireframes.py)
def wf_case(svg_subs=(), spec=None, doc_sub=None, remove=None):
    def plant(root, side):
        shutil.copytree(ROOT / UX, root / UX)
        wd = root / UX / "wireframes"
        if spec:
            p = wd / "screens.json"
            data = json.loads(p.read_text(encoding="utf-8"))
            spec(data)
            p.write_text(json.dumps(data, indent=1), encoding="utf-8")
            if side == "old":
                run([PY, "-I", "-X", "utf8", str(ROOT / "scripts/ux_wireframes.py"), "render", "--root", str(root)])
            else:
                run([str(EXE), "ux-wireframes", "--root", str(root), "render"])
        for name, pat, repl in svg_subs:
            sub1(wd / name, pat, repl)
        if doc_sub:
            sub1(root / UX / "wireframes.md", *doc_sub)
        if remove:
            (wd / remove).unlink()
    return plant


def screen(d, sid):
    return next(s for s in d["screens"] if s["id"] == sid)


def wf_recovery(d):
    for c in screen(d, "recovery")["callouts"]:
        for k in ("action", "result"):
            c[k] = re.sub("nothing is sent", "it waits", c[k], flags=re.I)


def wf_keyboard(d):
    for c in screen(d, "arrange")["callouts"]:
        c["action"] = c["action"].replace("Ctrl+", "Control ")
        c["result"] = c["result"].replace("Ctrl+", "Control ")


def wf_collapse(d):
    for e in screen(d, "compose")["regions"]["right"]:
        e.pop("collapse", None)


def wf_malformed(root, side):
    shutil.copytree(ROOT / UX, root / UX)
    (root / UX / "wireframes/screens.json").write_text("{", encoding="utf-8")


C = "compose-1280x720.svg"
WF_CASES = [
    ("baseline_passes", wf_case()),
    ("missing_file", wf_case(remove="history-1920x1080.svg")),
    ("wrong_size", wf_case([(C, r'width="1280"', 'width="1200"')])),
    ("viewbox_mismatch", wf_case([(C, r'viewBox="0 0 1280 720"', 'viewBox="0 0 1280 800"')])),
    ("missing_title_label", wf_case([(C, r"<title>Conceptual wireframe", "<title>Wireframe")])),
    ("missing_visible_label", wf_case([(C, r'id="conceptual-label"', 'id="other-label"')])),
    ("missing_header_item", wf_case([(C, r'data-item="save"', 'data-item="unknown"')])),
    ("unmatched_callout", wf_case([(C, r'<text class="annotation" data-n="1"', '<text class="annotation" data-n="99"')])),
    ("unknown_capability", wf_case(spec=lambda d: screen(d, "edit")["callouts"][0].update(capability="actionDoesNotExist"))),
    ("too_few_callouts", wf_case(spec=lambda d: screen(d, "analyze").update(callouts=screen(d, "analyze")["callouts"][:3]))),
    ("font_too_small", wf_case([(C, r'font-size="12"', 'font-size="9"')])),
    ("coloured_fill", wf_case([(C, r'fill="#FFFFFF"', 'fill="#FF0000"')])),
    ("stale_render", wf_case([(C, r"</svg>", "<!-- hand edit --></svg>")])),
    ("recovery_keyword_missing", wf_case(spec=wf_recovery)),
    ("keyboard_route_missing", wf_case(spec=wf_keyboard)),
    ("responsive_rule_violated", wf_case([(C, r'data-collapsed="[^"]*"', 'data-collapsed="alternatives,session,mgl,generators"')],
                                         spec=wf_collapse)),
    ("recovery_banner_missing", wf_case([("recovery-1920x1080.svg", r'<g class="banner"', '<g class="box"')])),
    ("doc_not_listing_screen", wf_case(doc_sub=(r"<!-- wireframes:begin -->", "<!-- wireframes:begun -->"))),
    ("malformed_screens_json", wf_malformed),
]


def wf_old(root):
    return run([PY, "-I", "-X", "utf8", str(ROOT / "scripts/ux_wireframes.py"), "check", "--root", str(root)])


def wf_new(root):
    return run([str(EXE), "ux-wireframes", "--root", str(root), "check"])


# ---------------------------------------------------------------- usability baseline (tests/scripts/test_ux_baseline.py)
TASKS_TEXT = UB.TASKS.read_text(encoding="utf-8")
INVENTORY = json.loads(UB.INVENTORY.read_text(encoding="utf-8"))
GESTURE = {"menu": "PBB", "button": "PBB", "selection": "PBB", "dialog": "PBB", "shortcut": "KK", "typing": "KKKK", "view": ""}


def synthetic_raw(runs=3):  # verbatim from tests/scripts/test_ux_baseline.py
    plans = []
    mg = UB.mg303_plans(TASKS_TEXT)
    text = TASKS_TEXT.replace("\r\n", "\n")
    doc = UB.TA.parse(text)
    for n, j in sorted(doc["journeys"].items()):
        for level in UB.LEVELS:
            steps = []
            for row, e in zip(j[level], mg[f"J{n}/{level}"]):
                g = GESTURE[row[3]]
                counts = {"steps": 1, "primary": int(e["primary"]), "clicks": g.count("P"), "points": g.count("P"),
                          "button_presses": g.count("B"), "command_keys": 1 if row[3] == "shortcut" else 0,
                          "text_keys": len(g) if row[3] == "typing" else 0, "klm_keys": g.count("K"), "dialogs": 0}
                steps.append({"id": e["id"], "refs": e["refs"], "method": row[3], "primary": e["primary"], "counts": counts,
                              "gestures": g, "discoverability": {"visible": True, "via_menu": row[3] == "menu",
                                                                 "hidden": False, "accessible_name": True, "shortcut": False},
                              "assist": ""})
            totals = {f: sum(s["counts"][f] for s in steps) for f in UB.COUNT_FIELDS}
            plans.append({"journey": f"J{n}", "level": level, "outcome": "not_possible" if n == 4 else "completed",
                          "evidence": "synthetic", "steps": steps, "totals": totals, "assists": 0, "errors": [],
                          "elapsed_ms": [100.0 + k for k in range(runs)], "setup_ms": [50.0] * runs})
    probes = [{"id": p, "action": "synthetic", "observed": "synthetic", "reproduced": True} for p in UB.PROBES]
    env = {"qt_version": "6.x", "platform": "offscreen", "compiler": "MSVC", "build_type": "Release", "cpu": "test cpu",
           "logical_cores": 8, "os": "Windows"}
    return {"tool": "ux_baseline", "schema": 1, "runs": runs, "environment": env, "plans": plans, "probes": probes}


RAW = synthetic_raw()
BASE = UB.build_baseline(RAW, "abc1234", "2026-11-30")
MD = UB.render(BASE)


def plan(b, key):
    return next(p for p in b["plans"] if UB.plan_key(p) == key)


def ub_mut(fn, md_fn=None):
    b = copy.deepcopy(BASE)
    if fn:
        fn(b)
    md = md_fn(MD) if md_fn else (UB.render(b) if fn else MD)
    return b, md


def _label(b):
    b["label"] = "measurement"


def _refs(b):
    plan(b, "J2/novice")["steps"][0]["refs"] = ["dock:dockDoesNotExist"]


def _flip(b):
    s = plan(b, "J1/novice")["steps"][0]
    s["primary"] = not s["primary"]


def _ceiling(b):
    p = plan(b, "J1/novice")
    p["elapsed_ms"][0] = UB.PLAN_RUN_CEILING_MS + 1
    p["timing"] = UB.stats(p["elapsed_ms"])


def _incr(key, path, by):
    def f(b):
        o = plan(b, key)
        for k in path[:-1]:
            o = o[k]
        o[path[-1]] += by
    return f


def _set(key, path, v):
    def f(b):
        o = plan(b, key)
        for k in path[:-1]:
            o = o[k]
        o[path[-1]] = v
    return f


VERIFY_CASES = [
    ("synthetic_baseline_is_clean", ub_mut(None)),
    ("missing_label_in_json", ub_mut(_label)),
    ("missing_label_in_markdown", ub_mut(None, lambda m: m.replace("utomated measurement - not user research", "utomated run"))),
    ("stale_markdown", ub_mut(None, lambda m: m.replace("| J1 First song | novice |", "| J1 First song | novice  |"))),
    ("unknown_inventory_reference", ub_mut(_refs)),
    ("step_ids_differ_from_mg303", ub_mut(lambda b: plan(b, "J6/novice")["steps"].pop())),
    ("primary_flag_differs_from_mg303", ub_mut(_flip)),
    ("primary_total_differs_from_summary", ub_mut(_incr("J3/novice", ["totals", "primary"], 1))),
    ("totals_not_sum_of_steps", ub_mut(_incr("J5/experienced", ["totals", "clicks"], 2))),
    ("timing_over_ceiling", ub_mut(_ceiling)),
    ("timing_summary_mismatch", ub_mut(_set("J2/novice", ["timing", "median"], 1.0))),
    ("klm_mismatch", ub_mut(_set("J2/novice", ["klm", "seconds"], 0.1))),
    ("script_error_outcome", ub_mut(_set("J6/experienced", ["outcome"], "script_error"))),
    ("missing_environment_field", ub_mut(lambda b: b["environment"].pop("cpu"))),
    ("missing_probe", ub_mut(lambda b: b.__setitem__("probes", b["probes"][1:]))),
    ("user_path_leak", ub_mut(lambda b: b["probes"][0].__setitem__("observed", "wrote C:\\Users\\someone\\song.mgproj"))),
    ("targets_table_mismatch", ub_mut(lambda b: b["targets"][0].__setitem__("measured_primary", 99))),
    ("cli_verify_reports_defect", ub_mut(_incr("J1/experienced", ["totals", "dialogs"], 1))),
]


def _raw_clicks(r):
    plan(r, "J4/novice")["totals"]["clicks"] += 1


def _raw_outcome(r):
    p = plan(r, "J3/experienced")
    p["outcome"] = "not_possible"
    p["steps"][0]["discoverability"]["hidden"] = True


def _raw_probe(r):
    r["probes"][2]["reproduced"] = False


def _raw_slow(r):
    for p in r["plans"]:
        p["elapsed_ms"] = [ms * 5 for ms in p["elapsed_ms"]]


def raw_mut(fn):
    r = copy.deepcopy(RAW)
    if fn:
        fn(r)
    return json.dumps(r)


# (case, raw stdout, tool exit, tool stderr)
CHECK_CASES = [
    ("rerun_clean", raw_mut(None), 0, ""),
    ("rerun_count_drift_detected", raw_mut(_raw_clicks), 0, ""),
    ("rerun_outcome_and_discoverability_drift_detected", raw_mut(_raw_outcome), 0, ""),
    ("rerun_probe_drift_detected", raw_mut(_raw_probe), 0, ""),
    ("rerun_timing_below_ceiling_is_not_a_defect", raw_mut(_raw_slow), 0, ""),
    ("rerun_tool_exit_3", "", 3, "studio failed\n"),
    ("rerun_output_not_json", "not json", 0, ""),
]

FAKE_TOOL = '''import os, sys
sys.stdout.write(open(os.environ["MG845_FAKE_OUT"], encoding="utf-8").read())
sys.stderr.write(open(os.environ["MG845_FAKE_ERR"], encoding="utf-8").read())
sys.exit(int(os.environ["MG845_FAKE_EXIT"]))
'''


def qt_env():
    env = dict(os.environ)
    env["PATH"] = f"{QT_BIN}{os.pathsep}{env.get('PATH', '')}"
    env["QT_QPA_PLATFORM"] = "offscreen"
    env["QT_PLUGIN_PATH"] = str(QT_BIN.parent / "plugins")
    return env


# ---------------------------------------------------------------- palette oracle (tests/scripts/pianoroll_palette_oracle.py)
def oracle_mutations(dump):
    def m(fn):
        d = json.loads(dump)
        fn(d)
        return json.dumps(d)

    def contrast(d):
        d["themes"]["light"]["contrast"][2][0] += 0.01

    def colour(d):
        d["themes"]["dark"]["colors"][0] = "#000000"

    def style(d):
        d["themes"]["high-contrast"]["styles"][3][2] = "Wrong"

    def worst(d):
        v = next(iter(d["themes"]["light"]["minDeltaE"]))
        d["themes"]["light"]["minDeltaE"][v][1] += 1

    def many(d):
        for row in d["themes"]["dark"]["contrast"]:
            for k in range(len(row)):
                row[k] += 1.0

    return [
        ("real_dump", dump, 0, ""),
        ("contrast_value_off", m(contrast), 0, ""),
        ("palette_colour_differs", m(colour), 0, ""),
        ("track_style_label_differs", m(style), 0, ""),
        ("worst_pair_index_differs", m(worst), 0, ""),
        ("many_mismatches_first_20_listed", m(many), 0, ""),
        ("dump_exit_3", "", 3, "dump failed\n"),
    ]


def main():
    tmp = Path(tempfile.mkdtemp(prefix="mg845_parity_"))
    md = ["# MG-845 (R6-269) parity record", "",
          "Old: the Python check (`python -I scripts/<file> ...`). New: `mg_repo_check <subcommand> --root DIR <op> ...`. "
          "The old scripts run with `-X utf8` so that both sides print UTF-8 (on a Windows pipe Python would otherwise "
          "print the em dash of the wireframe label in the ANSI code page; the CTest pass expressions match ASCII only). "
          "Planted trees are rebuilt at the same path for each side; defect lines are compared sorted. "
          "`<tmp>` stands for the temporary folder, `<root>` for the repository root, `<build>` for the build folder. "
          "Produced by `python -I .autonomy/evidence/MG-845/parity_run.py <root> <build>/Release <Qt bin>`.", ""]
    record = {"batch": "R6-269", "mg": "MG-845",
              "note": "exit codes, defect counts and the first 16 hex digits of the sha256 of the sorted defect lines; full lines in .autonomy/evidence/MG-845/parity.md",
              "checks": []}
    all_equal = True
    fake = tmp / "fake_tool.py"
    fake.write_text(FAKE_TOOL, encoding="utf-8")

    def compare(section, name, old, new, prefixes, entry, detail):
        nonlocal all_equal
        (old_rc, old_out), (new_rc, new_out) = old, new
        old_v, old_d = verdict(old_rc, old_out, prefixes)
        new_v, new_d = verdict(new_rc, new_out, prefixes)
        equal = old_v == new_v and old_d == new_d
        all_equal &= equal
        entry["cases"].append({"case": name, "old": old_v, "new": new_v})
        section.append(f"| {name} | {old_rc} | {new_rc} | {len(old_d)} | {len(new_d)} | {'yes' if equal else 'NO'} |")
        last_old = [l for l in old_out.splitlines() if l.strip()][-1:] or [""]
        last_new = [l for l in new_out.splitlines() if l.strip()][-1:] or [""]
        detail += [f"### {entry['check']} / {name}", "", "Old defect lines:", "```text", *[redact(l, tmp) for l in old_d], "```",
                   "New defect lines:", "```text", *[redact(l, tmp) for l in new_d], "```",
                   f"Old last line: `{redact(last_old[0], tmp)}`  ", f"New last line: `{redact(last_new[0], tmp)}`", ""]

    def planted(sub, cases, old_fn, new_fn, prefixes, entry, section, detail):
        for name, plant in cases:
            root = tmp / f"{sub}-{name}"
            results = []
            for side, fn in (("old", old_fn), ("new", new_fn)):
                shutil.rmtree(root, ignore_errors=True)
                root.mkdir(parents=True)
                plant(root, side)
                results.append(fn(root))
            compare(section, name, results[0], results[1], prefixes, entry, detail)

    def header(title):
        return [f"## {title}", "", "| Case | Old exit | New exit | Old defects | New defects | Equal |", "|---|---|---|---|---|---|"]

    try:
        # ---- design-tokens: check, planted cases, oracle
        entry = {"check": "design-tokens", "tests": ["design.tokens", "design.tokens_negative", "core.pianoroll_palette_oracle"],
                 "replaces": ["scripts/design_tokens.py", "tests/scripts/test_design_tokens.py",
                              "tests/scripts/pianoroll_palette_oracle.py"], "cases": []}
        section, detail = header("design-tokens (replaces scripts/design_tokens.py, tests/scripts/test_design_tokens.py, "
                                 "tests/scripts/pianoroll_palette_oracle.py)"), []
        compare(section, "current-tree", dt_old(ROOT), dt_new(ROOT), ("ERROR ",), entry, detail)
        planted("design-tokens", DT_CASES, dt_old, dt_new, ("ERROR ",), entry, section, detail)
        # oracle current tree: the real dump, once per side
        oracle_py = str(ROOT / "tests/scripts/pianoroll_palette_oracle.py")
        old = run([PY, "-I", "-X", "utf8", oracle_py, str(CORE_TESTS), "--program", "pianoroll_palette_check"], cwd=ROOT)
        dump = subprocess.run([str(CORE_TESTS), "pianoroll_palette_check", "--dump"], capture_output=True, timeout=120).stdout.decode("utf-8")
        df = tmp / "oracle.dump"
        df.write_text(dump, encoding="utf-8")
        new = run([str(EXE), "design-tokens", "--root", str(ROOT), "oracle", "--dump", str(df)])
        compare(section, "oracle-current-tree", old, new, ("ERROR ",), entry, detail)
        for name, out, code, err in oracle_mutations(dump):
            of, ef = tmp / "o.out", tmp / "o.err"
            of.write_text(out, encoding="utf-8")
            ef.write_text(err, encoding="utf-8")
            env = dict(os.environ, MG845_FAKE_OUT=str(of), MG845_FAKE_ERR=str(ef), MG845_FAKE_EXIT=str(code))
            old = run([PY, "-I", "-X", "utf8", oracle_py, PY, "--program", str(fake)], cwd=ROOT, env=env)
            new = run([str(EXE), "design-tokens", "--root", str(ROOT), "oracle", "--raw", str(of), "--tool-exit", str(code),
                       "--tool-stderr", str(ef), "--elapsed-s", "0.5"])
            compare(section, f"oracle-{name}", old, new, ("ERROR ",), entry, detail)
        md += section + [""] + detail
        record["checks"].append(entry)

        # ---- ux-wireframes
        entry = {"check": "ux-wireframes", "tests": ["ux.wireframes", "ux.wireframes_negative"],
                 "replaces": ["scripts/ux_wireframes.py", "tests/scripts/test_ux_wireframes.py"], "cases": []}
        section, detail = header("ux-wireframes (replaces scripts/ux_wireframes.py, tests/scripts/test_ux_wireframes.py)"), []
        compare(section, "current-tree", wf_old(ROOT), wf_new(ROOT), ("ERROR ",), entry, detail)
        planted("ux-wireframes", WF_CASES, wf_old, wf_new, ("ERROR ",), entry, section, detail)
        md += section + [""] + detail
        record["checks"].append(entry)

        # ---- ux-baseline
        entry = {"check": "ux-baseline", "tests": ["ux.usability_baseline", "ux.usability_baseline_negative"],
                 "replaces": ["scripts/ux_baseline.py", "tests/scripts/test_ux_baseline.py"], "cases": []}
        section, detail = header("ux-baseline (replaces scripts/ux_baseline.py, tests/scripts/test_ux_baseline.py)"), []
        ub_py = str(ROOT / "scripts/ux_baseline.py")
        # current tree: the real studio replay (offscreen, timeout 600 s), once per side, against the committed baseline
        env = qt_env()
        t0 = time.monotonic()
        old = run([PY, "-I", "-X", "utf8", ub_py, "check", "--tool", str(STUDIO_TESTS), "--program", "ux_baseline", "--plan", str(PLAN),
                   "--runs", "3"], cwd=ROOT, env=env)
        of, ef = tmp / "studio.out", tmp / "studio.err"
        t1 = time.monotonic()
        r = subprocess.run([str(STUDIO_TESTS), "ux_baseline", "--plan", str(PLAN), "--runs", "3"], capture_output=True,
                           cwd=ROOT, env=env, timeout=600)
        elapsed = time.monotonic() - t1
        of.write_bytes(r.stdout)
        ef.write_bytes(r.stderr)
        new = run([str(EXE), "ux-baseline", "--root", str(ROOT), "check", "--runs", "3", "--raw", str(of), "--tool-exit",
                   str(r.returncode), "--tool-stderr", str(ef), "--elapsed-s", f"{elapsed:.3f}"])
        compare(section, "current-tree", old, new, ("DEFECT ",), entry, detail)
        compare(section, "committed-baseline-verifies", run([PY, "-I", "-X", "utf8", ub_py, "verify"], cwd=ROOT),
                run([str(EXE), "ux-baseline", "--root", str(ROOT), "verify"]), ("DEFECT ",), entry, detail)
        j, m = tmp / "b.json", tmp / "b.md"
        for name, (b, mdt) in VERIFY_CASES:
            j.write_text(json.dumps(b), encoding="utf-8")
            with open(m, "w", encoding="utf-8", newline="\n") as fh:
                fh.write(mdt)
            old = run([PY, "-I", "-X", "utf8", ub_py, "verify", "--json", str(j), "--md", str(m)], cwd=ROOT)
            new = run([str(EXE), "ux-baseline", "--root", str(ROOT), "verify", "--json", str(j), "--md", str(m)])
            compare(section, f"verify-{name}", old, new, ("DEFECT ",), entry, detail)
        j.write_text(json.dumps(BASE), encoding="utf-8")
        with open(m, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(MD)
        for name, out, code, err in CHECK_CASES:
            of, ef = tmp / "r.out", tmp / "r.err"
            of.write_text(out, encoding="utf-8")
            ef.write_text(err, encoding="utf-8")
            env = dict(os.environ, MG845_FAKE_OUT=str(of), MG845_FAKE_ERR=str(ef), MG845_FAKE_EXIT=str(code))
            old = run([PY, "-I", "-X", "utf8", ub_py, "check", "--tool", PY, "--program", str(fake), "--runs", "3", "--json", str(j), "--md",
                       str(m)], cwd=ROOT, env=env)
            new = run([str(EXE), "ux-baseline", "--root", str(ROOT), "check", "--runs", "3", "--json", str(j), "--md", str(m),
                       "--raw", str(of), "--tool-exit", str(code), "--tool-stderr", str(ef), "--elapsed-s", "0.5"])
            compare(section, f"check-{name}", old, new, ("DEFECT ",), entry, detail)
        # render: the Markdown of the synthetic baseline, byte for byte
        old = run([PY, "-I", "-X", "utf8", ub_py, "render", "--json", str(j)], cwd=ROOT)
        new = run([str(EXE), "ux-baseline", "--root", str(ROOT), "render", "--json", str(j)])
        same = old == new
        all_equal &= same
        section.append(f"| render-synthetic (stdout byte-equal: {'yes' if same else 'NO'}) | {old[0]} | {new[0]} | 0 | 0 | "
                       f"{'yes' if same else 'NO'} |")
        entry["cases"].append({"case": "render-synthetic", "old": verdict(old[0], old[1] if not same else "", ())[0],
                               "new": verdict(new[0], new[1] if not same else "", ())[0]})
        md += section + [""] + detail
        record["checks"].append(entry)

        md += ["## Result", "", f"All cases equal: {'yes' if all_equal else 'NO'}", ""]
        (HERE / "parity.md").write_text("\n".join(md), encoding="utf-8")
        out = ROOT / "tests/repo_check/parity/r6-269.json"
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print(f"parity: {'all equal' if all_equal else 'DIFFERENCES'}")
    return 0 if all_equal else 1


if __name__ == "__main__":
    sys.exit(main())
