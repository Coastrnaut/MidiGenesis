"""MG-848 (R6-272) parity run: each C++ check beside its Python original, on the current tree and on every planted
fixture (written by `mg_repo_check <subcommand> --plant DIR`). Run with `python -I` while the Python files exist:
    python -I .autonomy/evidence/MG-848/parity_run.py <mg_repo_check.exe> <work dir under the slot>
Writes .autonomy/evidence/MG-848/parity.md and tests/repo_check/parity/r6-272.json. Evidence script only (not a
product check); the Python originals are deleted afterwards. Each planted case runs on its own copy per side, so a
check that writes (threat-model --write) cannot influence the other side. Planted roots are scrubbed to <root>.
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

# Summary lines (not defects): pass lines, counts and coverage notes of each check.
SUMMARY = re.compile(r"^(qt_free_core_check: |qt_forward_decl_check: OK|workspace_access_check: OK|accessibility claims: OK|"
                     r"provider privacy: OK|FAIL: \d+ defect|architecture clean|\d+ architecture problem|threat model clean|"
                     r"\d+ threat-model problem)")

CHECKS = [
    ("architecture", "arch_check.py", ["governance.architecture", "governance.architecture_negative"],
     ["scripts/arch_check.py", "tests/scripts/test_arch_check.py"]),
    ("qt-free-core", "qt_free_core_check.py", ["governance.qt_free_core", "governance.qt_free_core_selftest"],
     ["scripts/qt_free_core_check.py"]),
    ("qt-forward-decl", "qt_forward_decl_check.py", ["governance.qt_forward_decl", "governance.qt_forward_decl_negative"],
     ["scripts/qt_forward_decl_check.py"]),
    ("workspace-access", "workspace_access_check.py",
     ["governance.workspace_access", "governance.workspace_access_negative", "governance.workspace_access_negative_sql"],
     ["scripts/workspace_access_check.py"]),
    ("accessibility-claims", "accessibility_claims_check.py",
     ["governance.accessibility_claims", "governance.accessibility_claims_negative"], ["scripts/accessibility_claims_check.py"]),
    ("provider-privacy", "provider_privacy_check.py", ["governance.provider_privacy", "governance.provider_privacy_negative"],
     ["scripts/provider_privacy_check.py", "tests/scripts/test_provider_privacy_check.py"]),
    ("threat-model", "threat_check.py", ["governance.threat_model", "governance.threat_model_negative"],
     ["scripts/threat_check.py", "tests/scripts/test_threat_check.py"]),
]
SELF_TESTS = [("qt-free-core", "qt_free_core_check.py"), ("qt-forward-decl", "qt_forward_decl_check.py"),
              ("accessibility-claims", "accessibility_claims_check.py")]


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=900)
    return r.returncode, r.stdout + r.stderr


def scrub(out, root):
    for form in (str(root).replace("\\", "\\\\"), str(root), Path(root).as_posix()):
        out = out.replace(form, "<root>")
    return out


def defects(out):
    return sorted(l for l in out.splitlines() if l.strip() and not SUMMARY.match(l))


def verdict(rc, out):
    d = defects(out)
    return {"exit": rc, "defects": len(d), "defects_digest": hashlib.sha256("\n".join(d).encode("utf-8")).hexdigest()[:16]}, d


def main():
    shutil.rmtree(WORK, ignore_errors=True)
    WORK.mkdir(parents=True)
    md = ["# MG-848 (R6-272) parity record", "",
          "Old: the Python check (`python -I scripts/<file> --root DIR [args]`). New: `mg_repo_check <subcommand> --root DIR"
          f" [args]`. Executable: `{EXE.name}`. Defect lines (every output line except the pass/summary lines) are compared"
          " sorted, with planted roots scrubbed to `<root>`. Planted fixtures: `mg_repo_check <subcommand> --plant DIR`"
          " (the cases of the former Python harnesses and self-tests); each planted case runs on its own copy per side.", ""]
    record = {"batch": "R6-272", "mg": "MG-848",
              "note": "exit codes, defect counts and the first 16 hex digits of the sha256 of the sorted defect lines; full lines in .autonomy/evidence/MG-848/parity.md",
              "checks": []}
    all_equal = True
    for sub, script, tests, replaces in CHECKS:
        plants = WORK / sub / "plants"
        rc, out = run([str(EXE), sub, "--root", str(ROOT), "--plant", str(plants)])
        assert rc == 0, out
        cases = [("current-tree", run([sys.executable, "-I", str(ROOT / "scripts" / script)]),
                  run([str(EXE), sub, "--root", str(ROOT)]))]
        for d in sorted(p for p in plants.iterdir() if p.is_dir()):
            argf = plants / (d.name + ".args")
            args = [a for a in argf.read_text(encoding="utf-8").splitlines() if a] if argf.exists() else []
            o = WORK / sub / "old" / d.name
            n = WORK / sub / "new" / d.name
            shutil.copytree(d, o)
            shutil.copytree(d, n)
            orc, oout = run([sys.executable, "-I", str(ROOT / "scripts" / script), "--root", str(o), *args])
            nrc, nout = run([str(EXE), sub, "--root", str(n), *args])
            cases.append((d.name, (orc, scrub(oout, o)), (nrc, scrub(nout, n))))
        entry = {"check": sub, "tests": tests, "replaces": replaces, "cases": []}
        md.extend([f"## {sub} (replaces {', '.join(replaces)})", "",
                   "| Case | Old exit | New exit | Old defects | New defects | Equal |", "|---|---|---|---|---|---|"])
        detail = []
        for name, (orc, oout), (nrc, nout) in cases:
            ov, od = verdict(orc, oout)
            nv, nd = verdict(nrc, nout)
            eq = ov == nv
            all_equal = all_equal and eq
            entry["cases"].append({"case": name, "old": ov, "new": nv})
            md.append(f"| {name} | {orc} | {nrc} | {len(od)} | {len(nd)} | {'yes' if eq else 'NO'} |")
            if od or nd or not eq:
                detail += [f"### {sub} / {name}", "", "```text", *(od or ["(no defect lines)"]), "```", ""]
                if not eq:
                    detail += ["New:", "", "```text", *(nd or ["(no defect lines)"]), "```", ""]
        md.append("")
        md.extend(detail)
        record["checks"].append(entry)
    md.extend(["## Built-in self-tests", "", "| Check | Old `--self-test` exit | New `--self-test` exit | Equal |", "|---|---|---|---|"])
    for sub, script in SELF_TESTS:
        orc, _ = run([sys.executable, "-I", str(ROOT / "scripts" / script), "--self-test"])
        nrc, _ = run([str(EXE), sub, "--root", str(ROOT), "--self-test"])
        all_equal = all_equal and orc == nrc
        md.append(f"| {sub} | {orc} | {nrc} | {'yes' if orc == nrc else 'NO'} |")
    md.extend(["", f"Overall: {'every case agrees' if all_equal else 'DIFFERENCES FOUND'}."])
    (ROOT / ".autonomy/evidence/MG-848/parity.md").write_text("\n".join(md) + "\n", encoding="utf-8", newline="\n")
    (ROOT / "tests/repo_check/parity/r6-272.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8", newline="\n")
    shutil.rmtree(WORK, ignore_errors=True)
    print("parity:", "OK" if all_equal else "DIFFERENCES")
    return 0 if all_equal else 1


if __name__ == "__main__":
    sys.exit(main())
