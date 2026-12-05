"""MG-855 (R6-279) parity run: each C++ check beside its Python original, on the current tree, on every planted fixture
(written by `mg_repo_check <subcommand> --plant DIR`), on the generator `--write` cases and on the self-tests. Run with
`python -I` while the Python files exist:
    python -I .autonomy/evidence/MG-855/parity_run.py <mg_repo_check.exe> <work dir under the slot>
Writes .autonomy/evidence/MG-855/parity.md and tests/repo_check/parity/r6-279.json. Evidence script only (not a product
check); the Python originals are deleted afterwards. Each planted case runs on its own copy per side. Scripts without a
`--root` option are run as a copy placed in `<root>/scripts/` (their ROOT is the folder above their own). Generated
documents are compared by sha256 after each run. Planted roots are scrubbed to <root>.
"""
import hashlib
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
EXE = Path(sys.argv[1]).resolve()
WORK = Path(sys.argv[2]).resolve()

SUMMARY = re.compile(r"^(panel reference: \d+ entries|prompt kit A/B MG-625: \d+ briefs|songwriter guide A/B MG-628: \d+ briefs|"
                     r"round4 scripted journeys: OK|round4 accessibility gate: OK)")

PANEL_DOC = "docs/lab/engineering/rounds/round4/panel-reference.md"
JOURNEYS_DOC = "docs/lab/engineering/rounds/round4/scripted-journeys.md"

# (subcommand, script, root mode, tests, replaces, generated document compared after each run)
CHECKS = [
    ("panel-reference", "scripts/panel_reference.py", "arg", ["docs.panel_reference", "docs.panel_reference_negative"],
     ["scripts/panel_reference.py", "tests/scripts/test_panel_reference.py"], PANEL_DOC),
    ("prompt-kit-ab", "scripts/prompt_kit_ab_check.py", "copy", ["docs.prompt_kit_ab_mg625", "docs.prompt_kit_ab_negative"],
     ["scripts/prompt_kit_ab_check.py"], None),
    ("songwriter-guide-ab", "scripts/songwriter_guide_ab_check.py", "copy",
     ["docs.songwriter_guide_ab_mg628", "docs.songwriter_guide_ab_negative"], ["scripts/songwriter_guide_ab_check.py"], None),
    ("round4-journeys", "scripts/round4_journeys_report.py", "copy",
     ["docs.round4_scripted_journeys", "docs.round4_scripted_journeys_negative"], ["scripts/round4_journeys_report.py"],
     JOURNEYS_DOC),
    ("round4-accessibility-gate", "scripts/round4_accessibility_gate_check.py", "arg",
     ["governance.round4_accessibility_gate", "governance.round4_accessibility_gate_negative"],
     ["scripts/round4_accessibility_gate_check.py"], None),
]
SELF_TESTS = {
    "panel-reference": ["tests/scripts/test_panel_reference.py"],
    "prompt-kit-ab": ["scripts/prompt_kit_ab_check.py", "--self-test"],
    "songwriter-guide-ab": ["scripts/songwriter_guide_ab_check.py", "--self-test"],
    "round4-journeys": ["scripts/round4_journeys_report.py", "--self-test"],
    "round4-accessibility-gate": ["scripts/round4_accessibility_gate_check.py", "--self-test"],
}


def run(cmd, cwd=None):
    r = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=900, cwd=cwd)
    return r.returncode, r.stdout + r.stderr


def scrub(out, root):
    for form in (str(root).replace("\\", "\\\\"), str(root), Path(root).as_posix()):
        out = out.replace(form, "<root>")
    return out


def defects(out):
    return sorted(l for l in out.splitlines() if l.strip() and not SUMMARY.match(l))


def sha(path):
    p = Path(path)
    return hashlib.sha256(p.read_bytes()).hexdigest() if p.is_file() else "absent"


def verdict(rc, out, doc_hash=None):
    d = defects(out)
    if doc_hash is not None:
        d = d + [f"[document sha256 {doc_hash}]"]
    return {"exit": rc, "defects": len(d), "defects_digest": hashlib.sha256("\n".join(d).encode("utf-8")).hexdigest()[:16]}, d


def old_cmd(script, mode, root, args):
    if mode == "arg":
        return [sys.executable, "-I", str(ROOT / script), "--root", str(root), *args], None
    dst = Path(root) / script
    dst.parent.mkdir(parents=True, exist_ok=True)
    if Path(root).resolve() != ROOT:
        shutil.copy(ROOT / script, dst)
    return [sys.executable, "-I", str(dst), *args], None


def main():
    shutil.rmtree(WORK, ignore_errors=True)
    WORK.mkdir(parents=True)
    md = ["# MG-855 (R6-279) parity record", "",
          "Old: the Python check (`python -I scripts/<file> [--root DIR] [args]`; scripts without `--root` run as a copy in"
          " `<root>/scripts/`). New: `mg_repo_check <subcommand> --root DIR [args]`."
          f" Executable: `{EXE.name}`. Defect lines (every output line except the summary and pass lines; usage and"
          " missing-input lines are compared too) are compared sorted, with planted roots scrubbed to `<root>`. For the two"
          " generators the sha256 of the generated document after the run is part of the compared lines. Planted fixtures:"
          " `mg_repo_check <subcommand> --plant DIR` (the cases of the former self-tests and of the panel reference harness);"
          " each planted case runs on its own copy per side. Extra cases: `--write` on a copy of the current inputs (the"
          " written bytes must equal the committed blob), and the self-test exit codes.", ""]
    record = {"batch": "R6-279", "mg": "MG-855",
              "note": "exit codes, defect counts and the first 16 hex digits of the sha256 of the sorted defect lines; full lines in .autonomy/evidence/MG-855/parity.md",
              "checks": []}
    all_equal = True
    total = 0
    for sub, script, mode, tests, replaces, doc in CHECKS:
        plants = WORK / sub / "plants"
        rc, out = run([str(EXE), sub, "--root", str(ROOT), "--plant", str(plants)])
        assert rc == 0, out
        cmd, _ = old_cmd(script, mode, ROOT, [])
        orc, oout = run(cmd)
        nrc, nout = run([str(EXE), sub, "--root", str(ROOT)])
        cases = [("current-tree", verdict(orc, oout), verdict(nrc, nout))]
        for d in sorted(p for p in plants.iterdir() if p.is_dir()):
            argf = plants / (d.name + ".args")
            args = [a for a in argf.read_text(encoding="utf-8").splitlines() if a] if argf.exists() else []
            o = WORK / sub / "old" / d.name
            n = WORK / sub / "new" / d.name
            shutil.copytree(d, o)
            shutil.copytree(d, n)
            cmd, _ = old_cmd(script, mode, o, args)
            orc, oout = run(cmd)
            nrc, nout = run([str(EXE), sub, "--root", str(n), *args])
            oh = sha(o / doc) if doc else None
            nh = sha(n / doc) if doc else None
            cases.append((d.name, verdict(orc, scrub(oout, o), oh), verdict(nrc, scrub(nout, n), nh)))
        if doc:
            # --write on a copy of the current inputs: both sides must write the committed bytes
            for side in ("old", "new"):
                w = WORK / sub / f"write-{side}"
                if sub == "panel-reference":
                    (w / "docs/lab/engineering/rounds/round4/ux").mkdir(parents=True)
                    shutil.copy(ROOT / "docs/lab/engineering/rounds/round4/ux/ia-catalogue.json",
                                w / "docs/lab/engineering/rounds/round4/ux/ia-catalogue.json")
                else:
                    (w / ".autonomy/evidence/MG-606").mkdir(parents=True)
                    shutil.copy(ROOT / ".autonomy/evidence/MG-606/round4-journeys.json",
                                w / ".autonomy/evidence/MG-606/round4-journeys.json")
                    (w / "docs/lab/engineering/rounds/round4").mkdir(parents=True)
            wo, wn = WORK / sub / "write-old", WORK / sub / "write-new"
            cmd, _ = old_cmd(script, mode, wo, ["--write"])
            orc, oout = run(cmd)
            nrc, nout = run([str(EXE), sub, "--root", str(wn), "--write"])
            oh, nh = sha(wo / doc), sha(wn / doc)
            # the committed blob (the working copy of the journeys page may carry CRLF from checkout; the check compares
            # universal-newline text, the panel reference is eol=lf)
            committed = hashlib.sha256(subprocess.run(["git", "-C", str(ROOT), "show", f"HEAD:{doc}"], capture_output=True).stdout).hexdigest()
            cases.append(("write-current-inputs", verdict(orc, scrub(oout, wo), oh), verdict(nrc, scrub(nout, wn), nh)))
            md_write = f"`--write` on a copy of the current inputs: old sha256 `{oh}`, new sha256 `{nh}`, committed `{committed}`" \
                       f" ({'identical' if oh == nh == committed else 'DIFFERENT'})."
            if not (oh == nh == committed):
                all_equal = False
        else:
            md_write = None
        st_old = run([sys.executable, "-I", str(ROOT / SELF_TESTS[sub][0]), *SELF_TESTS[sub][1:]])
        st_new = run([str(EXE), sub, "--root", str(ROOT), "--self-test"])
        md += [f"## {sub} (replaces {', '.join(replaces)})", "", "| Case | Old exit | New exit | Old defects | New defects | Equal |",
               "|---|---|---|---|---|---|"]
        rec_cases = []
        for name, (ov, od), (nv, nd) in cases:
            eq = ov == nv and od == nd
            all_equal &= eq
            total += 1
            md.append(f"| {name} | {ov['exit']} | {nv['exit']} | {ov['defects']} | {nv['defects']} | {'yes' if eq else 'NO'} |")
            rec_cases.append({"case": name, "old": ov, "new": nv})
        md.append("")
        if md_write:
            md += [md_write, ""]
        last_old = [l for l in st_old[1].splitlines() if l.strip()][-1:]
        last_new = [l for l in st_new[1].splitlines() if l.strip()][-2:]
        md += [f"Self-test: old exit {st_old[0]} (`{last_old[0] if last_old else ''}`), new exit {st_new[0]} "
               f"(`{' / '.join(last_new)}`).", ""]
        all_equal &= st_old[0] == 0 and st_new[0] == 0
        for name, (ov, od), (nv, nd) in cases:
            md += [f"### {sub} / {name}", "", "```text", *(od or ["(no defect lines)"]), "```", ""]
            if od != nd:
                md += ["New side:", "", "```text", *(nd or ["(no defect lines)"]), "```", ""]
        record["checks"].append({"check": sub, "tests": tests, "replaces": replaces, "cases": rec_cases})
    md.insert(2, f"Result: {total} cases, {'all equal' if all_equal else 'DIFFERENCES FOUND'}.")
    md.insert(3, "")
    (ROOT / ".autonomy/evidence/MG-855/parity.md").write_text("\n".join(md) + "\n", encoding="utf-8", newline="\n")
    (ROOT / "tests/repo_check/parity/r6-279.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8", newline="\n")
    print(f"parity: {total} cases, {'all equal' if all_equal else 'DIFFERENCES'}")
    return 0 if all_equal else 1


if __name__ == "__main__":
    sys.exit(main())
