"""MG-583: negative self-test of scripts/round4_research_check.py (every mutation must be rejected).

Copies the committed note and register into a temporary root, applies one mutation at a time and expects exit 1 with
the named rule. Prints 'round4 research negative: <k>/<n> mutations rejected, <f> failures'.
"""
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
from source_register import load_register  # noqa: E402
LEGACY_REGISTER = json.dumps(load_register(ROOT / "docs/lab/engineering/research"), ensure_ascii=False, indent=2)
TOOL = ROOT / "scripts" / "round4_research_check.py"
NOTE_REL = Path("docs") / "lab" / "engineering" / "rounds" / "round4" / "research" / "onboarding-and-ia.md"
REG_REL = Path("docs") / "lab" / "engineering" / "research" / "sources.json"


def sub_row(text, did, col, value):
    """Replace column `col` (0-based) of decision row `did`."""
    out = []
    for ln in text.split("\n"):
        if ln.startswith(f"| {did} |"):
            c = [x.strip() for x in ln.strip().strip("|").split("|")]
            c[col] = value
            ln = "| " + " | ".join(c) + " |"
        out.append(ln)
    return "\n".join(out)


def drop_section(text, heading):
    return re.sub(rf"\n## {re.escape(heading)}\n.*?(?=\n## )", "\n", text, count=1, flags=re.S)


def reg_edit(fn):
    def apply(reg):
        fn(reg)
        return reg
    return apply


def src(reg, sid):
    return next(s for s in reg["sources"] if s["id"] == sid)


NOTE_MUTATIONS = [
    ("drop topic section", "structure", lambda t: drop_section(t, "T4 Command palette")),
    ("drop limits heading", "structure", lambda t: t.replace("## Limits", "## Limitations")),
    ("unregistered source", "source", lambda t: sub_row(t, "R4-D01", 1, "S1003, S9999")),
    ("row without source", "decision", lambda t: sub_row(t, "R4-D01", 1, "none")),
    ("empty verification", "decision", lambda t: sub_row(t, "R4-D02", 3, "")),
    ("unknown verification kind", "decision", lambda t: sub_row(t, "R4-D02", 3, "vibes: looks fine to us")),
    ("owner outside Round 4", "decision", lambda t: sub_row(t, "R4-D03", 4, "MG-401")),
    ("no owner", "decision", lambda t: sub_row(t, "R4-D03", 4, "lead")),
    ("bad decision id", "decision", lambda t: t.replace("| R4-D05 |", "| D-05 |", 1)),
    ("duplicate decision id", "decision", lambda t: t.replace("| R4-D06 |", "| R4-D05 |", 1)),
    ("unknown topic", "decision", lambda t: sub_row(t, "R4-D14", 5, "T9")),
    ("bad owner-decision column", "decision", lambda t: sub_row(t, "R4-D14", 6, "maybe")),
    ("uncovered topic", "topic", lambda t: sub_row(sub_row(t, "R4-D20", 5, "T5"), "R4-D21", 5, "T1")),
    ("uncovered owner decision", "owner-decision",
     lambda t: sub_row(sub_row(sub_row(t, "R4-D09", 6, "-"), "R4-D10", 6, "-"), "R4-D09", 6, "-")),
    ("too few limits", "limits", lambda t: re.sub(r"(## Limits\n\n)(.*)\Z", r"\1- Only one limit.\n", t, flags=re.S)),
    ("missing no-user-research statement", "fabrication",
     lambda t: t.replace("No user research was done for this note", "Some research was done for this note")),
    ("fabricated participants", "fabrication", lambda t: t.replace("## Limits\n", "## Limits\n\n- Our participants preferred the Panels tab.\n", 1)),
    ("user-profile path", "hygiene", lambda t: t.replace("## Limits\n", "## Limits\n\nSee C:\\Users\\someone\\notes.\n", 1)),
    ("key-shaped string", "hygiene", lambda t: t.replace("## Limits\n", "## Limits\n\nsk-ant-api03-abcdefghijklmnop\n", 1)),
    ("new source not cited", "range", lambda t: sub_row(t, "R4-D15", 1, "S998, S725")),
]

REG_MUTATIONS = [
    ("new source lacks feature in informs", "range", reg_edit(lambda r: src(r, "S994")["informs"].remove("MG-583"))),
    ("new source lacks owner in informs", "range", reg_edit(lambda r: src(r, "S994")["informs"].remove("MG-589"))),
    ("cited source removed from register", "source",
     reg_edit(lambda r: r["sources"].remove(src(r, "S1004")))),
]


def run(root):
    return subprocess.run([sys.executable, "-I", str(TOOL), "--feature", "MG-583", "--root", str(root)],
                          capture_output=True, text=True, timeout=60)


def main():
    note = (ROOT / NOTE_REL).read_text(encoding="utf-8")
    reg = LEGACY_REGISTER
    tmp = Path(tempfile.mkdtemp(prefix="mg583_"))
    failures, total = [], 0
    try:
        (tmp / NOTE_REL).parent.mkdir(parents=True)
        (tmp / REG_REL).parent.mkdir(parents=True)

        def setup(n, r):
            (tmp / NOTE_REL).write_text(n, encoding="utf-8")
            (tmp / REG_REL).write_text(r, encoding="utf-8")

        setup(note, reg)
        base = run(tmp)
        if base.returncode != 0:
            failures.append(f"unmodified copy fails: {base.stdout}")
        for name, rule, fn in NOTE_MUTATIONS:
            total += 1
            mutated = fn(note)
            if mutated == note:
                failures.append(f"{name}: mutation did not change the note")
                continue
            setup(mutated, reg)
            r = run(tmp)
            if r.returncode != 1 or f"ERROR {rule}:" not in r.stdout:
                failures.append(f"{name}: expected ERROR {rule}, got exit {r.returncode}: {r.stdout.strip()}")
        for name, rule, fn in REG_MUTATIONS:
            total += 1
            setup(note, json.dumps(fn(json.loads(reg)), indent=2))
            r = run(tmp)
            if r.returncode != 1 or f"ERROR {rule}:" not in r.stdout:
                failures.append(f"{name}: expected ERROR {rule}, got exit {r.returncode}: {r.stdout.strip()}")
        total += 1
        (tmp / NOTE_REL).unlink()
        r = run(tmp)
        if r.returncode != 2:
            failures.append(f"missing note: expected exit 2, got {r.returncode}")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    for f in failures:
        print("FAIL", f)
    print(f"round4 research negative: {total - len([f for f in failures if not f.startswith('unmodified')])}/{total} "
          f"mutations rejected, {len(failures)} failures")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
