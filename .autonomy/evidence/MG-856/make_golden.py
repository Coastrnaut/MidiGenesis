"""MG-856: golden outputs of the former Python release tools for CTest governance.r6_install_without_python.

Builds the synthetic package of tests/repo_check/r6-281 (every file of package-files.txt with the bytes
"synthetic <path>", as the CMake driver writes them) in a work folder under out/, then runs the former tools there
(cwd = the work folder, relative arguments, python -I):
  scripts/qt_attribution.py generate --qt-docs <fixture>/qt-docs/Qt-6.11.1 --package pkg
  scripts/check_package.py pkg --manifest manifest.json
  scripts/sbom.py --root <fixture>/repo --package pkg --created 2026-01-01T00:00:00Z --out package.spdx.json
and copies the three outputs to tests/repo_check/r6-281/golden/. Run once, before the Python files are deleted.

Usage: python -I .autonomy/evidence/MG-856/make_golden.py <repo root> <work dir under out/>
"""
import shutil
import subprocess
import sys
from pathlib import Path

ROOT, WORK = (Path(a).resolve() for a in sys.argv[1:3])
FIX = ROOT / "tests" / "repo_check" / "r6-281"
shutil.rmtree(WORK, ignore_errors=True)
for rel in (FIX / "package-files.txt").read_text(encoding="utf-8").split():
    p = WORK / "pkg" / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(("synthetic " + rel).encode("utf-8"))
py = [sys.executable, "-I"]
steps = [
    ["scripts/qt_attribution.py", "generate", "--qt-docs", str(FIX / "qt-docs" / "Qt-6.11.1"), "--package", "pkg"],
    ["scripts/check_package.py", "pkg", "--manifest", "manifest.json"],
    ["scripts/sbom.py", "--root", str(FIX / "repo"), "--package", "pkg", "--created", "2026-01-01T00:00:00Z", "--out",
     "package.spdx.json"],
]
for s in steps:
    r = subprocess.run(py + [str(ROOT / s[0])] + s[1:], cwd=WORK, capture_output=True, text=True)
    print(s[0], "exit", r.returncode, r.stdout.strip().splitlines()[-1] if r.stdout.strip() else r.stderr)
    if r.returncode != 0:
        sys.exit(1)
gold = FIX / "golden"
gold.mkdir(exist_ok=True)
shutil.copyfile(WORK / "pkg/share/midigenesis/licenses/Qt-third-party-attributions.html", gold / "Qt-third-party-attributions.html")
shutil.copyfile(WORK / "manifest.json", gold / "manifest.json")
shutil.copyfile(WORK / "package.spdx.json", gold / "package.spdx.json")
print("golden written")
