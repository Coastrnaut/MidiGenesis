#!/usr/bin/env python3
"""MG-846 (R6-270) parity driver (evidence only; run with `python -I` before the Python checks are deleted).

Runs each old Python check and its mg_repo_check subcommand side by side on the current tree and on every planted case
of the old negative harnesses and self-tests, replayed with the harnesses' own mutation code:
  ux_glossary_check.py   - tests/scripts/test_ux_glossary_check.py (run_check intercepted)
  ux_trust_check.py      - tests/scripts/test_ux_trust_check.py (run_check intercepted; plus render byte parity)
  task_analysis_check.py - tests/scripts/test_task_analysis_check.py (run_doc intercepted)
  keyboard_journey_check.py - its --self-test plants (check() intercepted)
  task_success_check.py  - the eight recorded reports with their CTest arguments, each fixture of tests/fixtures/usability
                           with the self-test's arguments, and the --selftest mode
Planted trees are created under <out dir> (never in a user profile folder). Writes parity.md beside this file (exit codes,
defect lines, last lines) and tests/repo_check/parity/r6-270.json (exit codes, defect counts, the first 16 hex digits
of the sha256 of the sorted defect lines). Unreadable-input lines keep only their prefix up to the first ': ' (Python
exception texts are not reproduced verbatim; plan Assumptions).

  python -I parity_run.py <repo root> <mg_repo_check executable> <out dir>
"""
import contextlib
import hashlib
import io
import json
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(sys.argv[1]).resolve()
EXE = Path(sys.argv[2]).resolve()
OUT = Path(sys.argv[3]).resolve()
HERE = Path(__file__).resolve().parent
PY = [sys.executable, "-I"]
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, str(ROOT / "tests" / "scripts"))

shutil.rmtree(OUT, ignore_errors=True)
OUT.mkdir(parents=True)
_counter = [0]


def mkdtemp(prefix="t", **_kw):
    _counter[0] += 1
    p = OUT / f"{prefix}{_counter[0]:03d}"
    p.mkdir(parents=True)
    return str(p)


class TempDir:
    def __init__(self, *a, **k):
        self.name = mkdtemp("kj_")

    def __enter__(self):
        return self.name

    def __exit__(self, *a):
        return False


tempfile.mkdtemp = mkdtemp
tempfile.TemporaryDirectory = TempDir

DEFECT_PREFIXES = ("ERROR", "FAIL", "task_success_check: FAIL", "task_success_check: selftest FAIL")


def run(argv, cwd=None):
    r = subprocess.run([str(a) for a in argv], capture_output=True, text=True, encoding="utf-8", errors="replace",
                       cwd=cwd or ROOT, timeout=600)
    return r.returncode, r.stdout + r.stderr


def norm(line):
    if line.startswith("ERROR cannot read") or line.startswith("ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: unreadable"):
        return line.split(": ", 1)[0]
    return line


def redact(text):
    return re.sub(r"[A-Za-z]:[\\/]+Users[\\/]+[^\\/\s'\"]+", "%USERPROFILE%", text)


def verdict(rc, out):
    lines = [l for l in out.splitlines() if l.strip()]
    d = sorted(norm(l) for l in lines if l.startswith(DEFECT_PREFIXES))
    digest = hashlib.sha256("\n".join(d).encode("utf-8")).hexdigest()[:16]
    return {"exit": rc, "defects": len(d), "defects_digest": digest}, d, (lines[-1] if lines else "")


RESULTS = {}  # check -> list of (case, old, new, old_lines, new_lines, old_last, new_last)


def record(check, case, old, new):
    ov, od, ol = verdict(*old)
    nv, nd, nl = verdict(*new)
    RESULTS.setdefault(check, []).append((case, ov, nv, od, nd, ol, nl))
    return old


# ---------- ux-glossary ----------
def glossary():
    record("ux-glossary", "current-tree", run(PY + [ROOT / "scripts/ux_glossary_check.py"]),
           run([EXE, "ux-glossary", "--root", ROOT]))
    import test_ux_glossary_check as h

    names = sorted(n for n in dir(h.GlossaryTests) if n.startswith("test_"))
    for name in names:
        t = h.GlossaryTests(name)
        t.setUp()

        def rc_both(t=t, name=name):
            old = run(PY + [ROOT / "scripts/ux_glossary_check.py", "--root", t.tmp])
            new = run([EXE, "ux-glossary", "--root", t.tmp])
            record("ux-glossary", name[5:], old, new)
            return old

        t.run_check = rc_both
        getattr(t, name)()
        t.tearDown()


# ---------- ux-trust ----------
def trust():
    record("ux-trust", "current-tree", run(PY + [ROOT / "scripts/ux_trust_check.py", "check"]),
           run([EXE, "ux-trust", "check", "--root", ROOT]))
    import test_ux_trust_check as h

    names = sorted(n for n in dir(h.TrustLanguageTests) if n.startswith("test_"))
    for name in names:
        t = h.TrustLanguageTests(name)
        t.setUp()

        def rc_both(t=t, name=name):
            old = run(PY + [ROOT / "scripts/ux_trust_check.py", "check", "--root", t.tmp])
            new = run([EXE, "ux-trust", "check", "--root", t.tmp])
            record("ux-trust", name[5:], old, new)
            return old

        t.run_check = rc_both
        getattr(t, name)()
        t.tearDown()
    # render byte parity: the same mutated catalogue rendered by both; then each checks its own render
    ux = "docs/lab/engineering/rounds/round3/ux"
    trees = []
    for tag in ("render_old", "render_new"):
        root = Path(mkdtemp(tag + "_"))
        shutil.copytree(ROOT / ux, root / ux)
        mp = root / ux / "messages.json"
        d = json.loads(mp.read_text(encoding="utf-8"))
        next(m for m in d["messages"] if m["id"] == "export-failed")["title"] = "Export did not finish"
        mp.write_text(json.dumps(d, indent=1, ensure_ascii=False), encoding="utf-8")
        trees.append(root)
    old = run(PY + [ROOT / "scripts/ux_trust_check.py", "render", "--root", trees[0]])
    new = run([EXE, "ux-trust", "render", "--root", trees[1]])
    a = (trees[0] / ux / "trust-language.md").read_bytes()
    b = (trees[1] / ux / "trust-language.md").read_bytes()
    record("ux-trust", "render_mutated_catalogue", old, new)
    RENDER["bytes_equal"] = a == b
    RENDER["sha256"] = hashlib.sha256(a).hexdigest()[:16], hashlib.sha256(b).hexdigest()[:16]
    record("ux-trust", "check_after_render", run(PY + [ROOT / "scripts/ux_trust_check.py", "check", "--root", trees[0]]),
           run([EXE, "ux-trust", "check", "--root", trees[1]]))


RENDER = {}


# ---------- task-analysis ----------
def task_analysis():
    record("task-analysis", "current-tree", run(PY + [ROOT / "scripts/task_analysis_check.py"]), run([EXE, "task-analysis", "--root", ROOT]))
    import test_task_analysis_check as h

    h.TaskAnalysisCheckTest.setUpClass()
    names = sorted(n for n in dir(h.TaskAnalysisCheckTest) if n.startswith("test_") and n != "test_committed_document_passes")
    for name in names:
        t = h.TaskAnalysisCheckTest(name)

        def run_doc(text, t=t, name=name):
            p = Path(t.tmp) / f"{name}.md"
            p.write_text(text, encoding="utf-8")
            old = run(PY + [ROOT / "scripts/task_analysis_check.py", "--doc", p])
            new = run([EXE, "task-analysis", "--root", ROOT, "--doc", p])
            record("task-analysis", name[5:], old, new)
            return subprocess.CompletedProcess([], old[0], old[1], "")

        t.run_doc = run_doc
        getattr(t, name)()


# ---------- keyboard-journey ----------
KJ_PLANTS = ["unmodified", "missing section", "marker", "catalogue gap", "bad journey ref", "result class", "pointer events",
             "register step", "register owner", "register status", "owner pending", "owner record missing", "owner class",
             "evidence label", "claim", "email", "profile path"]


def keyboard():
    record("keyboard-journey", "current-tree", run(PY + [ROOT / "scripts/keyboard_journey_check.py"]),
           run([EXE, "keyboard-journey", "--root", ROOT]))
    import keyboard_journey_check as kj

    original = kj.check
    idx = [0]

    def both(root):
        name = KJ_PLANTS[idx[0]].replace(" ", "_")
        idx[0] += 1
        old = run(PY + [ROOT / "scripts/keyboard_journey_check.py", "--root", root])
        new = run([EXE, "keyboard-journey", "--root", root])
        record("keyboard-journey", name, old, new)
        with contextlib.redirect_stdout(io.StringIO()):
            return original(Path(root))

    kj.check = both
    with contextlib.redirect_stdout(io.StringIO()):
        rc = kj.self_test()
    assert rc == 0 and idx[0] == len(KJ_PLANTS), (rc, idx[0])
    # The old self-test echoed every planted check's ERROR lines (compared case by case above); here only the exit code
    # and the final self-test line count.
    def last(r):
        lines = [l for l in r[1].splitlines() if l.strip()]
        return r[0], lines[-1] if lines else ""

    record("keyboard-journey", "self-test", last(run(PY + [ROOT / "scripts/keyboard_journey_check.py", "--self-test"])),
           last(run([EXE, "keyboard-journey", "--self-test", "--root", ROOT])))


# ---------- task-success ----------
RECORDS = [
    ("MG-552/task-success.json", ["--record", "--require", "first_song,edit,arrangement,compare,restore,resume"]),
    ("MG-553/new-user.json", ["--record", "--require", "new_user,new_user_workspace", "--require-acceptance",
                              "new_user:no_credentials=met;new_user:workspace_before_compose=met;new_user_workspace:no_credentials=met;new_user_workspace:workspace_before_compose=met"]),
    ("MG-554/professional.json", ["--record", "--require", "professional", "--require-acceptance",
                                  "professional:shared_revision=met;professional:no_inactive_track_change=met"]),
    ("MG-555/guided.json", ["--record", "--require", "guided", "--require-acceptance",
                            "guided:main_only_when_authorized=met;guided:decisions_saved=met"]),
    ("MG-556/collaborative.json", ["--record", "--require", "collaborative", "--require-acceptance",
                                   "collaborative:draft_persists=met;collaborative:main_protected=met"]),
    ("MG-557/autonomous.json", ["--record", "--require", "autonomous", "--require-acceptance",
                                "autonomous:no_main_overwrite=met;autonomous:no_unapproved_provider_calls=met"]),
    ("MG-606/round4-journeys.json", ["--record", "--require",
                                     "r4_start_offline,r4_claude_connect,r4_local_detect,r4_fallback,r4_ai_song,r4_tool_loop,r4_tabs,r4_review",
                                     "--require-acceptance",
                                     "r4_start_offline:nothing_contacted=met;r4_claude_connect:connected_with_consent=met;r4_local_detect:loopback_only=met;r4_fallback:fallback_announced_once=met;r4_ai_song:main_unchanged_until_approval=met;r4_tool_loop:tool_loop_offered=met"]),
]


def task_success():
    old_py = PY + [ROOT / "scripts/task_success_check.py"]
    for rel, args in RECORDS:
        p = ROOT / ".autonomy/evidence" / rel
        record("task-success", "current-tree" if rel.startswith("MG-552") else "record_" + rel.split("/")[0], run(old_py + [p] + args),
               run([EXE, "task-success", "--root", ROOT, p] + args))
    fx = ROOT / "tests/fixtures/usability"
    record("task-success", "selftest_dir", run(old_py + ["--selftest", fx]), run([EXE, "task-success", "--root", ROOT, "--selftest", fx]))
    valid = fx / "task_success_valid.json"
    record("task-success", "valid_require", run(old_py + [valid, "--require", "first_song,edit"]),
           run([EXE, "task-success", "--root", ROOT, valid, "--require", "first_song,edit"]))
    record("task-success", "valid_record", run(old_py + [valid, "--record"]), run([EXE, "task-success", "--root", ROOT, valid, "--record"]))
    for f in sorted(fx.glob("task_success_*.json")):
        if f.name == "task_success_valid.json":
            continue
        args = (["--require", "no_such_journey"] if "missing" in f.name else []) + (["--record"] if "record" in f.name else [])
        record("task-success", f.stem, run(old_py + [f] + args), run([EXE, "task-success", "--root", ROOT, f] + args))


glossary()
trust()
task_analysis()
keyboard()
task_success()

REPLACES = {
    "ux-glossary": (["ux.glossary", "ux.glossary_negative"], ["scripts/ux_glossary_check.py", "tests/scripts/test_ux_glossary_check.py"]),
    "ux-trust": (["ux.trust_language", "ux.trust_language_negative"], ["scripts/ux_trust_check.py", "tests/scripts/test_ux_trust_check.py"]),
    "task-analysis": (["ux.task_analysis", "ux.task_analysis_negative"], ["scripts/task_analysis_check.py", "tests/scripts/test_task_analysis_check.py"]),
    "keyboard-journey": (["governance.keyboard_journey", "governance.keyboard_journey_negative"], ["scripts/keyboard_journey_check.py"]),
    "task-success": (["usability.task_success_checker", "usability.task_success_record", "usability.new_user_record",
                      "usability.professional_record", "usability.guided_record", "usability.collaborative_record",
                      "usability.autonomous_record", "usability.round4_journeys_record"], ["scripts/task_success_check.py"]),
}

rev = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
md = ["# MG-846 (R6-270) parity record", "",
      f"Run on branch feat/mg-846-checks-ux-glossary at {rev} (before the switch commit), with `parity_run.py` beside this",
      "file. Old: the Python check (`python -I scripts/<file>`); new: `mg_repo_check <subcommand> --root DIR`. Planted trees",
      "were created under the slot's gitignored `out/mg846/parity/` by the old harnesses' own mutation code (no user profile",
      "folder). Defect lines (lines starting `ERROR`, `FAIL` or `task_success_check: FAIL`) are compared sorted;",
      "unreadable-input lines keep only their prefix up to the first `: ` (Python exception texts are not reproduced).", ""]
total = equal = 0
summary = {"batch": "R6-270", "mg": "MG-846",
           "note": "exit codes, defect counts and the first 16 hex digits of the sha256 of the sorted defect lines; full lines in .autonomy/evidence/MG-846/parity.md",
           "checks": []}
for check, rows in RESULTS.items():
    tests, replaces = REPLACES[check]
    md += [f"## {check} (replaces {', '.join(replaces)})", "", "| Case | Old exit | New exit | Old defects | New defects | Equal |", "|---|---|---|---|---|---|"]
    cases = []
    for case, ov, nv, od, nd, ol, nl in rows:
        same = ov == nv and od == nd
        total += 1
        equal += same
        md.append(f"| {case} | {ov['exit']} | {nv['exit']} | {ov['defects']} | {nv['defects']} | {'yes' if same else 'NO'} |")
        cases.append({"case": case, "old": ov, "new": nv})
    md.append("")
    for case, ov, nv, od, nd, ol, nl in rows:
        md += [f"### {check} / {case}", "", "Old defect lines:", "```text"] + [redact(x) for x in od] + ["```", "New defect lines:", "```text"] + \
              [redact(x) for x in nd] + ["```", f"Old last line: `{redact(ol)}`  ", f"New last line: `{redact(nl)}`", ""]
    summary["checks"].append({"check": check, "tests": tests, "replaces": replaces, "cases": cases})
md.insert(8, f"Result: {equal} of {total} cases with equal verdicts. Render byte parity on a mutated catalogue: "
             f"{'equal' if RENDER.get('bytes_equal') else 'DIFFERENT'} (sha256/16 {RENDER.get('sha256')}).")
md.insert(9, "")
(HERE / "parity.md").write_text("\n".join(md) + "\n", encoding="utf-8", newline="\n")
pj = ROOT / "tests/repo_check/parity/r6-270.json"
pj.write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8", newline="\n")
print(f"parity: {equal}/{total} equal; render bytes equal: {RENDER.get('bytes_equal')}")
sys.exit(0 if equal == total and RENDER.get("bytes_equal") else 1)
