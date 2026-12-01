#!/usr/bin/env python3
"""Negative self-test of scripts/round3_guides_check.py (MG-572..MG-574).

For every Round 3 guide that exists, copies the guide and the checker's inputs into a temporary root, confirms the clean
copy passes, then injects one defect at a time and requires the checker to report it with the expected class.
Standard library only, no network. Prints `round3 guides selftest: all N defects detected` on success.
"""
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
CHECKER = REPO / "scripts" / "round3_guides_check.py"
sys.path.insert(0, str(REPO / "scripts"))
import round3_guides_check as rgc  # noqa: E402

INPUTS = ["src/workspace/schema", "docs/round3/ux/keyboard.md", "docs/round3/ux/inventory.json"]


def append(text):
    return lambda s: s + "\n" + text + "\n"


def replace(old, new):
    def f(s):
        if old not in s:
            raise AssertionError(f"mutation anchor not found: {old!r}")
        return s.replace(old, new, 1)
    return f


COMMON = [
    ("MENU", "unknown menu path", append("Use **File > Save everything** now.")),
    ("MENU", "menu path not in bold", append("Use File > Save now.")),
    ("SHORTCUT", "wrong key after a command", append("Undo with **Edit > Undo** (<kbd>Ctrl+U</kbd>).")),
    ("SHORTCUT", "undocumented key", append("Press <kbd>Ctrl+Alt+Shift+F12</kbd>.")),
    ("TEST", "unregistered test", append("Covered by `test_does_not_exist_mg572`.")),
    ("LINK", "missing link target", append("See [nothing](does-not-exist.md).")),
    ("LINK", "missing anchor", append("See [nowhere](#no-such-heading-here).")),
]
MUTATIONS = {
    "MG-572": COMMON + [
        ("SCHEMA", "migration row removed", lambda s: re.sub(r"^\| 0008 \|.*\n", "", s, flags=re.M)),
        ("SCHEMA", "wrong table name", replace("`provider_budgets`, `provider_attempts`", "`provider_budget`, `provider_attempts`")),
        ("SCHEMA", "wrong file name", replace("`0003_provider_audit.sql`", "`0003_audit.sql`")),
        ("SCHEMA", "wrong current version", replace("current schema version is **8**", "current schema version is **7**")),
        ("SCHEMA", "new migration not documented", "NEW_MIGRATION"),
    ],
    "MG-573": [("OBSOLETE", "unknown menu path", COMMON[0][2])] + COMMON[1:] + [
        ("OBSOLETE", "obsolete menu name", append("Press **Transport > Play** to listen.")),
        ("SHOT", "missing screenshot", append("![Gone](../../.autonomy/evidence/MG-302/native-missing.png)")),
        ("SHOT", "drawn (non-native) image", "DRAWN_IMAGE"),
    ],
    "MG-574": COMMON + [
        ("TRACE", "workflow without a test", append("### Untested workflow\n\nDo something without a citation.")),
    ],
}


def tests_list(text):
    names = set()
    for span in rgc.CODESPAN_RE.findall(text):
        s = span.strip()
        if rgc.TEST_RE.match(s) and not s.endswith(rgc.FILE_SUFFIXES):
            names.add(s)
    return names


def run(root, feature, tests_file):
    r = subprocess.run([sys.executable, "-I", str(CHECKER), "--feature", feature, "--root", str(root),
                        "--tests-file", str(tests_file)], capture_output=True, text=True, timeout=120)
    return r.returncode, r.stdout + r.stderr


def build_root(tmp: Path, guide_rel: str):
    for rel in INPUTS:
        src = REPO / rel
        dst = tmp / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        if src.is_dir():
            shutil.copytree(src, dst)
        else:
            shutil.copy2(src, dst)
    # Copy the guide and every relative link/image target it names (so the clean copy resolves).
    guide = REPO / guide_rel
    (tmp / guide_rel).parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(guide, tmp / guide_rel)
    for target in rgc.LINK_RE.findall(guide.read_text(encoding="utf-8")):
        if re.match(r"^[a-z][a-z0-9+.-]*:", target):
            continue
        part = target.split("#", 1)[0]
        if not part:
            continue
        src = (guide.parent / part).resolve()
        try:
            rel = src.relative_to(REPO)
        except ValueError:
            continue
        dst = tmp / rel
        if src.is_file() and not dst.exists():
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, dst)
        elif src.is_dir() and not dst.exists():
            dst.mkdir(parents=True, exist_ok=True)


def main() -> int:
    total, failures = 0, []
    for feature, (guide_rel, _) in rgc.GUIDES.items():
        if not (REPO / guide_rel).is_file():
            continue
        clean = (REPO / guide_rel).read_text(encoding="utf-8").replace("\r\n", "\n")
        with tempfile.TemporaryDirectory(prefix="mg-r3guides-") as t:
            tmp = Path(t)
            build_root(tmp, guide_rel)
            tests_file = tmp / "tests.txt"
            tests_file.write_text("\n".join(sorted(tests_list(clean))), encoding="utf-8")
            code, out = run(tmp, feature, tests_file)
            if code != 0:
                failures.append(f"{feature}: clean copy does not pass:\n{out}")
                continue
            for cls, label, mutate in MUTATIONS[feature]:
                total += 1
                guide_path = tmp / guide_rel
                extra = None
                text = clean
                if mutate == "NEW_MIGRATION":
                    extra = tmp / "src/workspace/schema/0099_future.sql"
                    extra.write_text("PRAGMA user_version = 99;\nCREATE TABLE future_table (x INTEGER) STRICT;\n",
                                     encoding="utf-8")
                elif mutate == "DRAWN_IMAGE":
                    extra = tmp / "docs/guides/drawn.png"
                    extra.write_bytes(b"\x89PNG\r\n\x1a\n" + b"\0" * 16)
                    text = clean + "\n![Drawn](drawn.png)\n"
                else:
                    text = mutate(clean)
                guide_path.write_text(text, encoding="utf-8")
                code, out = run(tmp, feature, tests_file)
                guide_path.write_text(clean, encoding="utf-8")
                if extra is not None:
                    extra.unlink()
                if code != 1 or not any(line.startswith(cls + " ") for line in out.splitlines()):
                    failures.append(f"{feature}: {label}: expected a {cls} defect, got exit {code}:\n{out}")
                else:
                    print(f"detected {feature} {cls}: {label}")
    for f in failures:
        print("FAIL " + f)
    if failures or total == 0:
        print(f"round3 guides selftest: {len(failures)} of {total} defects missed")
        return 1
    print(f"round3 guides selftest: all {total} defects detected")
    return 0


if __name__ == "__main__":
    sys.exit(main())
