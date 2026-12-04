#!/usr/bin/env python3
"""MG-315: negative self-test for scripts/evaluation_protocol_check.py.

Copies the committed protocol and research register into temporary roots, plants one defect per case and expects
the checker to exit 1 with the expected message. Also checks that the unmodified copy passes and that a correct
filled owner record passes. Prints 'evaluation protocol selftest: all N defects detected'. Offline.
"""
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
from source_register import load_register  # noqa: E402
LEGACY_REGISTER = json.dumps(load_register(ROOT / "docs/lab/engineering/research"), ensure_ascii=False, indent=2)
CHECKER = ROOT / "scripts" / "evaluation_protocol_check.py"
PROTO = Path("docs/lab/engineering/rounds/round3/evaluation/protocol.md")
REG = Path("docs/lab/engineering/research/sources.json")
REC_DIR = Path("docs/lab/engineering/rounds/round3/evaluation/records")

GOOD_RECORD = """# W1 owner walkthrough record

- Walkthrough: W1
- Status: performed
- Performer role: owner
- Date: 2026-12-01
- Source revision: a52d4c0
- Build: Release
- Evidence class: owner-walkthrough
- Consent record: n/a
- Observations: Took four primary actions; one label was unclear.
- Issues: none filed
- Owner decisions: none
"""


def run(root):
    r = subprocess.run([sys.executable, "-I", str(CHECKER), "--root", str(root)], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def make_root(tmp, name):
    root = Path(tmp) / name
    for rel in (PROTO, REG):
        (root / rel).parent.mkdir(parents=True, exist_ok=True)
        if rel == REG:
            (root / rel).write_text(LEGACY_REGISTER, encoding="utf-8")
        else:
            shutil.copyfile(ROOT / rel, root / rel)
    (root / REC_DIR).mkdir(parents=True, exist_ok=True)
    return root


def edit_proto(old, new, count=1):
    def f(root):
        p = root / PROTO
        t = p.read_text(encoding="utf-8")
        if old not in t:
            raise AssertionError(f"fixture text not found in protocol: {old!r}")
        p.write_text(t.replace(old, new, count), encoding="utf-8")
    return f


def add_record(text, name="W1-2026-12-01.md"):
    def f(root):
        (root / REC_DIR / name).write_text(text, encoding="utf-8")
    return f


def drop_section(heading):
    def f(root):
        p = root / PROTO
        lines = p.read_text(encoding="utf-8").splitlines(keepends=True)
        out, skip = [], False
        for ln in lines:
            if ln.strip() == heading:
                skip = True
                continue
            if skip and ln.startswith("## "):
                skip = False
            if not skip:
                out.append(ln)
        p.write_text("".join(out), encoding="utf-8")
    return f


def keep_walkthroughs(n):
    def f(root):
        p = root / PROTO
        lines = p.read_text(encoding="utf-8").splitlines(keepends=True)
        out, seen, skip = [], 0, False
        for ln in lines:
            if ln.startswith("### W"):
                seen += 1
                skip = seen > n
            elif ln.startswith("## ") or ln.startswith("### "):
                skip = False
            if not skip:
                out.append(ln)
        p.write_text("".join(out), encoding="utf-8")
    return f


SLASH = "\\"
CASES = [
    ("missing section", drop_section("## Forbidden wording"), "missing section"),
    ("missing marker", edit_proto("No participant study is required, and no human result in this protocol has been observed.", "All good."), "marker"),
    ("walkthrough missing field", edit_proto("**Preconditions:**", "**Setup:**"), "Preconditions"),
    ("too few walkthroughs", keep_walkthroughs(5), "walkthrough scripts"),
    ("filled status in protocol", edit_proto("**Status:** pending", "**Status:** performed"), "pending"),
    ("walkthrough evidence class", edit_proto("**Evidence class:** owner-walkthrough", "**Evidence class:** participant-session"), "evidence class"),
    ("accessibility result filled", edit_proto("| pending |", "| pass |"), "result"),
    ("accessibility evidence class", edit_proto("| S410 | automated |", "| S410 | guessed |"), "evidence class"),
    ("accessibility without source", edit_proto("| S410 |", "| none |"), "source"),
    ("forbidden claim", edit_proto("## Limitations\n", "## Limitations\n\nUsers preferred the new piano roll.\n"), "forbidden"),
    ("owner walkthrough as research", edit_proto("## Limitations\n", "## Limitations\n\nThe owner walkthrough is participant research for Round 3.\n"), "participant research"),
    ("automation as user study", edit_proto("## Limitations\n", "## Limitations\n\nThe scripted journeys form a user study of the studio.\n"), "participant research"),
    ("participant count in protocol", edit_proto("## Limitations\n", "## Limitations\n\nWe ran 5 participants through W1.\n"), "participant count"),
    ("unknown source", edit_proto("## Limitations\n", "## Limitations\n\nSee S419 for details.\n"), "S419"),
    ("record form field missing", edit_proto("- Consent record:", "- Consent:"), "Consent record"),
    ("owner decision table empty", edit_proto("| OD-E", "| XX-E", -1), "owner decision"),
    ("record performed without date", add_record(GOOD_RECORD.replace("- Date: 2026-12-01\n", "- Date: \n")), "Date"),
    ("record performed without revision", add_record(GOOD_RECORD.replace("a52d4c0", "latest")), "Source revision"),
    ("record performer missing", add_record(GOOD_RECORD.replace("- Performer role: owner", "- Performer role: ")), "Performer role"),
    ("participant without consent", add_record(GOOD_RECORD.replace("Performer role: owner", "Performer role: P1").replace(
        "Evidence class: owner-walkthrough", "Evidence class: participant-session")), "Consent record"),
    ("owner class with participant", add_record(GOOD_RECORD.replace("Performer role: owner", "Performer role: P2").replace(
        "Consent record: n/a", "Consent record: C2")), "owner-walkthrough"),
    ("record e-mail", add_record(GOOD_RECORD.replace("one label was unclear", "contact someone" + "@" + "example.org")), "e-mail"),
    ("record profile path", add_record(GOOD_RECORD.replace("one label was unclear", "log in C:" + SLASH + "Us" + "ers" + SLASH + "x")), "profile path"),
    ("record forbidden claim", add_record(GOOD_RECORD.replace("one label was unclear", "users preferred it")), "forbidden"),
    ("record not performed without reason", add_record(GOOD_RECORD.replace("Status: performed", "Status: not performed")), "reason"),
]


def main():
    failures, detected = [], 0
    with tempfile.TemporaryDirectory() as tmp:
        base = make_root(tmp, "clean")
        rc, out = run(base)
        if rc != 0:
            failures.append(f"clean copy should pass, got {rc}:\n{out}")
        good = make_root(tmp, "goodrecord")
        add_record(GOOD_RECORD)(good)
        rc, out = run(good)
        if rc != 0:
            failures.append(f"valid owner record should pass, got {rc}:\n{out}")
        for i, (name, mutate, expect) in enumerate(CASES):
            root = make_root(tmp, f"case{i}")
            try:
                mutate(root)
            except AssertionError as e:
                failures.append(f"{name}: {e}")
                continue
            rc, out = run(root)
            if rc == 1 and expect.lower() in out.lower():
                detected += 1
            else:
                failures.append(f"{name}: expected exit 1 mentioning '{expect}', got {rc}:\n{out}")
    if failures:
        print("\n".join(failures))
        print(f"evaluation protocol selftest: FAIL ({detected}/{len(CASES)} defects detected)")
        return 1
    print(f"evaluation protocol selftest: all {len(CASES)} defects detected")
    return 0


if __name__ == "__main__":
    sys.exit(main())
