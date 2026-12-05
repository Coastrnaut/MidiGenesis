#!/usr/bin/env python3
"""MG-579 release and packaging documentation checker. Standard library only, offline, read-only.

Usage: python -I scripts/release_docs_check.py [--root DIR] [--self-test]

Checks docs/lab/engineering/release/packaging.md and README.md against the build files, the ledger and the owner scripts:
  QT   the Qt module table (`| Qt6::<Module> | shipped/optional/test-only | ...`) equals the modules the build requests:
       cmake/MidiGenesisQt.cmake MG_QT_COMPONENTS (Test is test-only, the rest shipped), QUIET find_package components
       under src/ (optional) and under tests/ (test-only)
  OD   owner decisions OD-1..OD-5 each stated with their recorded words (OD-1 written offer through an issue in the
       GitHub repository, OD-2 verify then ship, OD-3 open, OD-4 hold, OD-5 tested example)
  OWN  a separate "## Owner-only checks" section; every owner script it names exists; the clean-VM row names
       scripts/owner/hyperv-clean-vm.ps1; a row's state is owner-pending unless its ledger sub-gate records a pass
  CLM  no publication claim at all (release hold OD-4); no clean-VM/clean-machine or MIDI device success claim unless
       the matching ledger real-validation sub-gate is pass; negated or pending sentences are not claims
  RDM  README: research preview, release hold, links to the packaging document, the release readiness report and the
       Round 3 guides; none of the stale statements (Studio 2.0 planned / not implemented, DAW never observed while
       the REAPER sub-gate is pass, an unconditional CI sentence)
  PRV  no e-mail address and no user-profile path in either document
Exit 0 OK, 1 violations (one 'ERROR <rule> ...' line each), 2 missing input. Never touches the network.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PACKAGING = "docs/lab/engineering/release/packaging.md"
README = "README.md"
LEDGER = ".autonomy/ledger.json"
QT_CMAKE = "cmake/MidiGenesisQt.cmake"
HYPERV = "scripts/owner/hyperv-clean-vm.ps1"
REPO_URL = "github.com/Coastrnaut/MidiGenesis"

OD_WORDS = {"OD-1": ("written offer", "issue", REPO_URL), "OD-2": ("verify, then ship",), "OD-3": ("open",),
            "OD-4": ("hold",), "OD-5": ("tested example",)}
CLEAN_GATES = ("MG-123", "MG-135", "MG-299", "MG-579")
DEVICE_GATES = ("MG-521", "MG-523")
# (rule id, pattern, sub-gates that allow it; empty = never allowed)
CLAIMS = [
    ("publication", re.compile(r"\b(release (is|was|has been) (published|available)|download the (release|binary)|"
                               r"published (a |the )?release|v0\.1\.0 (is|was|has been) released)\b", re.I), ()),
    ("clean-vm", re.compile(r"\bclean (windows )?(vm|machine|virtual machine)\b[^.\n|]{0,60}\b(passed|verified|"
                            r"succeeded|confirmed|works)\b|\b(verified|tested|confirmed|passed) on a clean "
                            r"(windows )?(vm|machine)\b", re.I), CLEAN_GATES),
    ("midi-device", re.compile(r"\bmidi (input|output) (device|port)s?\b[^.\n|]{0,40}\b(verified|passed|confirmed)\b",
                               re.I), DEVICE_GATES),
]
NEGATION = re.compile(r"\b(not|never|no|pending|until|unless|without|owner-pending|has not|have not|nothing)\b", re.I)
README_REQUIRED = [("research preview", re.compile(r"research preview", re.I)),
                   ("release hold", re.compile(r"\bon hold\b|\bHOLD\b"))]
README_LINKS = ["docs/lab/engineering/release/packaging.md", "docs/lab/engineering/release/release-readiness.md", "docs/guides/quickstart.md",
                "docs/guides/professional.md", "docs/guides/ai-composer.md", "docs/guides/privacy-security.md",
                "docs/guides/workspace-format.md", "docs/guides/developer-architecture.md"]
README_STALE = [re.compile(r"Studio 2\.0 is planned", re.I), re.compile(r"pending, not implemented", re.I),
                re.compile(r"builds and tests every push to main\.", re.I)]
EMAIL = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,}")
PROFILE = re.compile(r"[A-Za-z]:\\Users\\", re.I)
QT_ROW = re.compile(r"^\|\s*`?Qt6::(\w+)`?\s*\|\s*(shipped|optional|test-only)\s*\|", re.M)
FIND_QT = re.compile(r"find_package\(\s*Qt6\b([^)]*)\)", re.S)
SCRIPT_REF = re.compile(r"scripts/owner/[\w.-]+\.ps1|cmake/owner/[\w.-]+\.cmake")  # MG-865: CMake owner scripts
GATE_REF = re.compile(r"\bMG-\d{3}\b")


class Missing(Exception):
    pass


def read(root: Path, rel: str) -> str:
    p = root / rel
    if not p.is_file():
        raise Missing(rel)
    return p.read_text(encoding="utf-8")


def build_modules(root: Path) -> dict[str, str]:
    """Qt modules the build requests -> group (shipped, optional, test-only)."""
    text = read(root, QT_CMAKE)
    m = re.search(r"set\(MG_QT_COMPONENTS([^)]*)\)", text)
    if not m:
        raise Missing(f"{QT_CMAKE} (MG_QT_COMPONENTS)")
    mods = {name: ("test-only" if name == "Test" else "shipped") for name in m.group(1).split()}
    for base, group in (("src", "optional"), ("tests", "test-only")):
        for cm in sorted((root / base).rglob("CMakeLists.txt")) if (root / base).is_dir() else []:
            for fm in FIND_QT.finditer(cm.read_text(encoding="utf-8", errors="replace")):
                words = fm.group(1).split()
                if "COMPONENTS" not in words:
                    continue
                comps = [w for w in words[words.index("COMPONENTS") + 1:] if re.fullmatch(r"[A-Z]\w+", w)]
                for c in comps:
                    mods.setdefault(c, group)
    return mods


def sub_gate_pass(ledger: dict, ids) -> bool:
    for f in ledger.get("features", []):
        if f.get("id") in ids and (f.get("real_validation") or {}).get("state") == "pass":
            return True
    return False


def section(text: str, heading: str) -> str | None:
    out, inside = [], False
    for ln in text.splitlines():
        if ln.strip() == heading:
            inside = True
            continue
        if inside and ln.startswith("## "):
            break
        if inside:
            out.append(ln)
    return "\n".join(out) if inside else None


def od_text(text: str, od: str) -> str | None:
    lines = text.splitlines()
    for i, ln in enumerate(lines):
        if re.match(rf"^\s*[-*|]\s*\*\*{od}\*\*", ln):
            buf = [ln]
            for nxt in lines[i + 1:]:
                if nxt.startswith("  ") and nxt.strip() and not re.match(r"^\s*[-*]\s", nxt):
                    buf.append(nxt.strip())
                else:
                    break
            return " ".join(buf)
    return None


def sentences(text: str):
    for ln_no, ln in enumerate(text.splitlines(), 1):
        for s in re.split(r"(?<=[.;])\s+|\s\|\s", ln):
            yield ln_no, s


def check(root: Path) -> list[str]:
    errs: list[str] = []
    pkg, rdm = read(root, PACKAGING), read(root, README)
    try:
        ledger = json.loads(read(root, LEDGER))
    except ValueError as e:
        raise Missing(f"{LEDGER} unreadable: {e}")

    # QT
    want = build_modules(root)
    have: dict[str, str] = {}
    for m in QT_ROW.finditer(pkg):
        if m.group(1) in have:
            errs.append(f"ERROR QT {PACKAGING}: Qt6::{m.group(1)} listed twice")
        have[m.group(1)] = m.group(2)
    for mod, grp in sorted(want.items()):
        if mod not in have:
            errs.append(f"ERROR QT {PACKAGING}: Qt6::{mod} ({grp}) requested by the build but not documented")
        elif have[mod] != grp:
            errs.append(f"ERROR QT {PACKAGING}: Qt6::{mod} documented as {have[mod]}, build says {grp}")
    for mod in sorted(set(have) - set(want)):
        errs.append(f"ERROR QT {PACKAGING}: Qt6::{mod} documented but not requested by the build")

    # OD
    for od, words in OD_WORDS.items():
        t = od_text(pkg, od)
        if t is None:
            errs.append(f"ERROR OD {PACKAGING}: owner decision {od} not stated")
            continue
        for w in words:
            if w.lower() not in t.lower():
                errs.append(f"ERROR OD {PACKAGING}: {od} lacks '{w}'")

    # OWN
    own = section(pkg, "## Owner-only checks")
    if own is None:
        errs.append(f"ERROR OWN {PACKAGING}: no separate '## Owner-only checks' section")
    else:
        rows = [ln for ln in own.splitlines() if ln.startswith("|") and not re.match(r"^\|\s*-", ln)][1:]
        clean_rows = [r for r in rows if re.search(r"clean windows vm", r.strip().strip("|").split("|")[0], re.I)]
        if not clean_rows or not all(HYPERV in r for r in clean_rows):
            errs.append(f"ERROR OWN {PACKAGING}: the clean Windows VM row must name {HYPERV}")
        for r in rows:
            for ref in SCRIPT_REF.findall(r):
                if not (root / ref).is_file():
                    errs.append(f"ERROR OWN {PACKAGING}: owner script {ref} does not exist")
            cells = [c.strip() for c in r.strip().strip("|").split("|")]
            state = cells[-1].lower() if cells else ""
            gates = GATE_REF.findall(r)
            if "owner-pending" not in state and not (gates and sub_gate_pass(ledger, gates)):
                errs.append(f"ERROR OWN {PACKAGING}: row '{cells[0] if cells else r}' state '{cells[-1] if cells else ''}' "
                            "is not owner-pending and no ledger sub-gate records a pass")

    # CLM, PRV
    for rel, text in ((PACKAGING, pkg), (README, rdm)):
        for ln_no, s in sentences(text):
            for rule, rx, gates in CLAIMS:
                if rx.search(s) and not NEGATION.search(s) and not (gates and sub_gate_pass(ledger, gates)):
                    errs.append(f"ERROR CLM {rel}:{ln_no}: unsupported {rule} claim: {s.strip()[:120]}")
        for ln_no, ln in enumerate(text.splitlines(), 1):
            if EMAIL.search(ln):
                errs.append(f"ERROR PRV {rel}:{ln_no}: e-mail address")
            if PROFILE.search(ln):
                errs.append(f"ERROR PRV {rel}:{ln_no}: user-profile path")

    # RDM
    for name, rx in README_REQUIRED:
        if not rx.search(rdm):
            errs.append(f"ERROR RDM {README}: missing {name} statement")
    for link in README_LINKS:
        if f"({link}" not in rdm:
            errs.append(f"ERROR RDM {README}: missing link to {link}")
    for rx in README_STALE:
        if rx.search(rdm):
            errs.append(f"ERROR RDM {README}: stale statement '{rx.pattern}'")
    if sub_gate_pass(ledger, ("MG-104", "MG-295")) and re.search(r"never observed", rdm, re.I):
        errs.append(f"ERROR RDM {README}: says the DAW import was never observed, but the ledger records a real DAW import")
    return errs


# --------------------------------------------------------------------------------------------------------------------
def self_test() -> int:
    files = [PACKAGING, README, LEDGER, QT_CMAKE, HYPERV, "cmake/owner/midi_device_check.cmake",
             "cmake/owner/gpu_console_check.cmake", "src/gui/CMakeLists.txt", "tests/CMakeLists.txt"]
    # MG-652: test registrations (and their find_package(Qt6 ...) calls) live in per-area lists tests/<area>/CMakeLists.txt
    files += sorted(p.relative_to(ROOT).as_posix() for p in (ROOT / "tests").glob("*/CMakeLists.txt"))

    def fixture(tmp: Path) -> Path:
        root = tmp / "repo"
        for rel in files:
            (root / rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(ROOT / rel, root / rel)
        return root

    def edit(root, rel, old, new, regex=False):
        p = root / rel
        s = p.read_text(encoding="utf-8")
        s2 = re.sub(old, new, s, count=1, flags=re.M) if regex else s.replace(old, new, 1)
        if s2 == s:
            raise AssertionError(f"self-test mutation did not apply in {rel}: {old!r}")
        p.write_text(s2, encoding="utf-8")

    def replace_all(root, rel, pattern, repl):
        p = root / rel
        s = p.read_text(encoding="utf-8")
        s2 = re.sub(pattern, repl, s)
        if s2 == s:
            raise AssertionError(f"self-test mutation did not apply in {rel}: {pattern!r}")
        p.write_text(s2, encoding="utf-8")

    def ledger_pass(root, fid):
        p = root / LEDGER
        d = json.loads(p.read_text(encoding="utf-8"))
        for f in d["features"]:
            if f["id"] == fid:
                f["real_validation"] = {"state": "pass", "scope": "fixture", "note": "fixture",
                                        "evidence": [{"kind": "clean-vm", "path": "x"}]}
        p.write_text(json.dumps(d), encoding="utf-8")

    cases = [
        ("module missing", "QT", lambda r: edit(r, PACKAGING, r"^\|\s*`?Qt6::Sql`?\s*\|.*\n", "", True)),
        ("extra module", "QT", lambda r: edit(r, PACKAGING, "| `Qt6::Core` |", "| `Qt6::Quick` | shipped | fixture |\n| `Qt6::Core` |")),
        ("wrong group", "QT", lambda r: edit(r, PACKAGING, r"(`Qt6::OpenGL`\s*\|\s*)optional", r"\1shipped", True)),
        ("build gains module", "QT", lambda r: edit(r, QT_CMAKE, "set(MG_QT_COMPONENTS Core", "set(MG_QT_COMPONENTS Core Svg")),
        ("OD-1 without issue", "OD", lambda r: edit(r, PACKAGING, "through an issue in the GitHub", "through a letter in the GitHub")),
        ("OD-4 not hold", "OD", lambda r: edit(r, PACKAGING, r"(\*\*OD-4\*\*[^\n]*?)\bhold\b", r"\1go", True)),
        ("OD-5 missing", "OD", lambda r: edit(r, PACKAGING, "**OD-5**", "**OD-9**")),
        ("e-mail", "PRV", lambda r: edit(r, PACKAGING, "## Owner-only checks", "Contact: someone@example.org\n\n## Owner-only checks")),
        ("profile path", "PRV", lambda r: edit(r, README, "## License", "See C:\\Users\\someone\\x.\n\n## License")),
        ("owner section removed", "OWN", lambda r: edit(r, PACKAGING, "## Owner-only checks", "## Owner checks")),
        ("owner script missing", "OWN", lambda r: edit(r, PACKAGING, "cmake/owner/midi_device_check.cmake", "cmake/owner/none.cmake")),
        ("hyperv row gone", "OWN", lambda r: edit(r, PACKAGING, HYPERV, "cmake/owner/gpu_console_check.cmake")),
        ("owner row passed", "OWN", lambda r: edit(r, PACKAGING, r"(\|[^\n]*hyperv-clean-vm\.ps1[^\n]*\|\s*)owner-pending", r"\1passed", True)),
        ("clean VM claim", "CLM", lambda r: edit(r, PACKAGING, "## Owner-only checks", "The ZIP was verified on a clean Windows VM.\n\n## Owner-only checks")),
        ("publication claim", "CLM", lambda r: edit(r, README, "## License", "Download the release from GitHub.\n\n## License")),
        ("README research preview", "RDM", lambda r: replace_all(r, README, r"(?i)research preview", "preview build")),
        ("README stale planned", "RDM", lambda r: edit(r, README, "## Quick start", "Studio 2.0 is planned.\n\n## Quick start")),
        ("README never observed", "RDM", lambda r: edit(r, README, "## Quick start", "DAW import: never observed.\n\n## Quick start")),
        ("README link missing", "RDM", lambda r: replace_all(r, README, r"\(docs/lab/engineering/release/packaging\.md", "(docs/lab/engineering/release/other.md")),
    ]
    missed, ran = [], 0
    with tempfile.TemporaryDirectory(prefix="mg_release_docs_") as t:
        base = fixture(Path(t))
        errs = check(base)
        if errs:
            print("release docs selftest: baseline (live documents) not clean:")
            for e in errs:
                print("  " + e)
            return 1
        for name, rule, mutate in cases:
            with tempfile.TemporaryDirectory(prefix="mg_release_docs_case_") as tc:
                root = fixture(Path(tc))
                mutate(root)
                ran += 1
                found = check(root)
                if not any(e.startswith(f"ERROR {rule} ") for e in found):
                    missed.append(f"{name} (expected {rule}; got {found[:2]})")
        # positive: a clean VM claim is allowed once the sub-gate records a real pass
        with tempfile.TemporaryDirectory(prefix="mg_release_docs_pos_") as tc:
            root = fixture(Path(tc))
            edit(root, PACKAGING, "## Owner-only checks", "The ZIP was verified on a clean Windows VM.\n\n## Owner-only checks")
            ledger_pass(root, "MG-123")
            ran += 1
            if any(e.startswith("ERROR CLM ") for e in check(root)):
                missed.append("allowed clean VM claim with a real MG-123 pass was refused")
        # missing input
        with tempfile.TemporaryDirectory(prefix="mg_release_docs_miss_") as tc:
            root = fixture(Path(tc))
            (root / PACKAGING).unlink()
            ran += 1
            try:
                check(root)
                missed.append("missing packaging document not reported as missing input")
            except Missing:
                pass
    if missed:
        print(f"release docs selftest: {len(missed)} of {ran} defects missed:")
        for m in missed:
            print("  " + m)
        return 1
    print(f"release docs selftest: all {ran} defects detected")
    return 0


def main(argv=None) -> int:
    try:
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    except (AttributeError, ValueError):
        pass
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--root", default=str(ROOT))
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args(argv)
    try:
        if a.self_test:
            return self_test()
        errs = check(Path(a.root).resolve())
    except Missing as e:
        print(f"release docs: missing input {e}")
        return 2
    for e in errs:
        print(e)
    if errs:
        print(f"release docs: {len(errs)} violation(s)")
        return 1
    mods = build_modules(Path(a.root).resolve())
    print(f"release docs: OK ({len(mods)} Qt modules match the build, 5 owner decisions, owner-only checks separated, "
          "README accurate, no publication claim)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
