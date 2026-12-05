"""MG-856 parity run (evidence script, python -I, run while the Python release tools still exist).

Plants every case of the four new subcommands with `mg_repo_check <sub> --plant`, runs the former Python tool and the
new subcommand on separate copies of each case (cwd = the copy, relative arguments), and compares exit code, defect
lines (FAIL/UNRESOLVED/ERROR/error lines and indented item lines, after the documented hint normalisation), the whole
normalised output and every file the run writes (byte for byte; text files after the same normalisation). Then the
same on the current tree: the repository documents and the install tree of the slot's Release build (old install
rule). Writes parity.md beside this script and tests/repo_check/parity/r6-281.json.

Usage: python -I .autonomy/evidence/MG-856/parity_run.py <repo root> <mg_repo_check.exe> <work dir under out/>
                                                           <install prefix> <Qt docs dir>
"""
import hashlib
import json
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT, EXE, WORK, INSTALL, QTDOCS = (Path(a).resolve() for a in sys.argv[1:6])
TOOLS = [
    ("qt-attribution", "scripts/qt_attribution.py", "governance.qt_attribution"),
    ("check-package", "scripts/check_package.py", "governance.qt_attribution (check-package cases); gate package-check/zip-check"),
    ("sbom", "scripts/sbom.py", "governance.sbom"),
    ("distribution", "scripts/distribution_check.py", "governance.distribution"),
]
# Documented wording deviations (parity.md): hints that named the deleted script name the new tool.
NORMALISE = [
    ("run scripts/qt_attribution.py generate", "run mg_repo_check qt-attribution generate"),
    ("(review and extend scripts/qt_attribution.py)", "(review and extend the mapping in tools/repo_check/checks/qt_attribution.cpp)"),
]
DEFECT = re.compile(r"^(FAIL|UNRESOLVED|ERROR|error|  \S)")


def norm(text):
    text = text.replace("\r\n", "\n").replace("\r", "\n")
    for a, b in NORMALISE:
        text = text.replace(a, b)
    return text


def norm_bytes(b):
    """Written files: byte identity, except the documented hint wording inside a written report."""
    s = b
    for a, c in NORMALISE:
        s = s.replace(a.encode(), c.encode())
    return s


def defects(text):
    return [ln for ln in norm(text).splitlines() if DEFECT.match(ln)]


def digest(lines):
    return hashlib.sha256("\n".join(sorted(lines)).encode("utf-8")).hexdigest()[:16]


def snapshot(d):
    return {p.relative_to(d).as_posix(): p.read_bytes() for p in d.rglob("*") if p.is_file()}


def run(cmd, cwd):
    t = time.perf_counter()
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=600)
    return r.returncode, r.stdout + r.stderr, time.perf_counter() - t


def compare(sub, script, args, prepare, where):
    """Run old and new on fresh copies made by prepare(dir); returns (row values, json case verdicts, ok)."""
    res = {}
    for side in ("old", "new"):
        cp = where / side
        shutil.rmtree(cp, ignore_errors=True)
        prepare(cp)
        before = snapshot(cp)
        cmd = ([sys.executable, "-I", str(ROOT / script)] if side == "old" else [str(EXE), sub]) + args
        code, out, secs = run(cmd, cp)
        after = snapshot(cp)
        res[side] = (code, out, secs, {k: v for k, v in after.items() if before.get(k) != v})
    (oc, oo, os_, ow), (nc, no, ns, nw) = res["old"], res["new"]
    od, nd = defects(oo), defects(no)
    raw_same = ow == nw
    files_same = ow.keys() == nw.keys() and all(norm_bytes(ow[k]) == norm_bytes(nw[k]) for k in ow)
    out_same = norm(oo) == norm(no)
    ok = oc == nc and od == nd and files_same
    files_cell = ("same" if raw_same else "same after hint wording" if files_same else "DIFF") if ow or nw else "-"
    row = (f"{oc} / {nc} | {len(od)} / {len(nd)} | {'same' if od == nd else 'DIFF'} | {'same' if out_same else 'DIFF'} | "
           f"{', '.join(sorted(ow)) or '-'} | {files_cell} | {os_:.2f} / {ns:.2f}")
    if not ok or not out_same:
        print(f"--- {sub} {where.name}: exit {oc}/{nc}\nOLD:\n{norm(oo)}\nNEW:\n{norm(no)}")
        for k in sorted(set(ow) | set(nw)):
            if norm_bytes(ow.get(k, b"")) != norm_bytes(nw.get(k, b"")):
                print(f"  file differs: {k}")
    verdict = {"old": {"exit": oc, "defects": len(od), "defects_digest": digest(od)},
               "new": {"exit": nc, "defects": len(nd), "defects_digest": digest(nd)}}
    return row, verdict, ok


by_check = {sub: [] for sub, _, _ in TOOLS}
rows, summary = [], []
for sub, script, test in TOOLS:
    plant = WORK / "plant" / sub
    shutil.rmtree(plant, ignore_errors=True)
    subprocess.run([str(EXE), sub, "--plant", str(plant)], check=True, capture_output=True)
    same = total = 0
    for case in sorted(p for p in plant.iterdir() if p.is_dir()):
        args = [a.replace("{dir}/", "").replace("{dir}", ".")
                for a in (case / "cmd.txt").read_text(encoding="utf-8").splitlines()]
        row, verdict, ok = compare(sub, script, args, lambda cp, case=case: shutil.copytree(case, cp),
                                   WORK / "run" / sub / case.name)
        rows.append(f"| {sub} | {case.name} | {row} |")
        by_check[sub].append(dict(case=case.name, **verdict))
        total += 1
        same += ok
    summary.append([sub, script, test, same, total])

# Current tree: the repository documents and the install tree (old install rule, Python present).
inst, docs = str(INSTALL), str(QTDOCS)


def empty(cp):
    cp.mkdir(parents=True)


def install_copy(cp):
    cp.mkdir(parents=True)
    shutil.copytree(INSTALL, cp / "pkg")
    (cp / "pkg/share/midigenesis/licenses/Qt-third-party-attributions.html").unlink()


live_runs = [
    ("qt-attribution", "scripts/qt_attribution.py", ["check", "--package", inst, "--qt-docs", docs], empty, "current-tree"),
    ("qt-attribution", "scripts/qt_attribution.py", ["generate", "--qt-docs", docs, "--package", "pkg"], install_copy,
     "current-tree-generate"),
    ("check-package", "scripts/check_package.py", [inst, "--manifest", "manifest.json"], empty, "current-tree"),
    ("sbom", "scripts/sbom.py", ["--created", "2026-01-01T00:00:00Z", "--out", "source.spdx.json"], empty, "current-tree"),
    ("sbom", "scripts/sbom.py", ["--created", "2026-01-01T00:00:00Z", "--package", inst, "--out", "package.spdx.json"], empty,
     "current-tree-package"),
    ("distribution", "scripts/distribution_check.py", ["--report", "report.json"], empty, "current-tree"),
    ("distribution", "scripts/distribution_check.py", ["--package", inst, "--report", "report.json"], empty, "current-tree-package"),
]
live = []
for i, (sub, script, args, prepare, name) in enumerate(live_runs):
    row, verdict, ok = compare(sub, script, args, prepare, WORK / "run" / "live" / f"{i}-{sub}")
    shown = " ".join("<install>" if a == inst else "<qt-docs>" if a == docs else a for a in args)
    live.append(f"| {sub} | {name}: `{shown}` | {row} |")
    pos = sum(1 for c in by_check[sub] if c["case"].startswith("current-tree"))
    by_check[sub].insert(pos, dict(case=name, **verdict))
    for s in summary:
        if s[0] == sub:
            s[3] += ok
            s[4] += 1

head = ["| Tool | Case | Exit old / new | Defect lines old / new | Defect lines | Whole output | Files written | Files | Seconds old / new |",
        "|---|---|---|---|---|---|---|---|---|"]
md = ["# MG-856 parity: Python release tools versus mg_repo_check subcommands", "",
      "Generated by `.autonomy/evidence/MG-856/parity_run.py` (python -I) on the slot tree before the Python files were",
      "deleted. Each planted case (exported with `mg_repo_check <sub> --plant`) runs in two copies, cwd = the copy, with",
      "relative arguments: the former tool (`python -I scripts/<tool>.py`) and the new subcommand. Compared: exit code,",
      "defect lines (FAIL/UNRESOLVED/ERROR/error lines and indented item lines), the whole output and every written file",
      "byte for byte. The current tree is the repository documents plus `<install>`, the install tree of the slot's",
      "Release build made with the former install rule (`cmake --install` into out/, Python present), and `<qt-docs>`,",
      "the Qt 6.11.1 documentation installed with Qt. Wording normalised before comparison (documented deviations):", ""]
md += [f"- `{a}` -> `{b}`" for a, b in NORMALISE]
md += ["", "## Summary", "", "| Subcommand | Former file | CTest name | Cases equal / total |", "|---|---|---|---|"]
md += [f"| {s} | {sc} | {t} | {a} / {b} |" for s, sc, t, a, b in summary]
md += ["", "## Current tree", ""] + head + live + ["", "## Planted cases", ""] + head + rows + [""]
(Path(__file__).resolve().parent / "parity.md").write_text("\n".join(md), encoding="utf-8", newline="\n")

qt_cases = by_check["qt-attribution"] + [dict(c, case="check-package/" + c["case"]) for c in by_check["check-package"]]
checks = [
    {"check": "qt-attribution", "tests": ["governance.qt_attribution"],
     "replaces": ["scripts/qt_attribution.py", "tests/scripts/test_qt_attribution.py", "scripts/check_package.py"],
     "cases": qt_cases},
    {"check": "sbom", "tests": ["governance.sbom"], "replaces": ["scripts/sbom.py", "tests/scripts/test_sbom.py"],
     "cases": by_check["sbom"]},
    {"check": "distribution", "tests": ["governance.distribution"],
     "replaces": ["scripts/distribution_check.py", "tests/scripts/test_distribution_check.py"], "cases": by_check["distribution"]},
]
doc = {"batch": "R6-281", "mg": "MG-856",
       "note": "exit codes, defect counts and the first 16 hex digits of the sha256 of the sorted defect lines; full table in "
               ".autonomy/evidence/MG-856/parity.md. check-package/* cases run inside governance.qt_attribution (the "
               "qt-attribution self-test calls them); governance.r6_install_without_python is a cmake -P driver.",
       "checks": checks}
(ROOT / "tests" / "repo_check" / "parity" / "r6-281.json").write_text(json.dumps(doc, indent=2) + "\n", encoding="utf-8", newline="\n")
print("\n".join(f"{s}: {a}/{b}" for s, _, _, a, b in summary))
