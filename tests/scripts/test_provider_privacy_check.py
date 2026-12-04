#!/usr/bin/env python3
"""MG-495: negative self-test for scripts/provider_privacy_check.py.

Copies the committed notice, review and research register into temporary roots, plants one defect per case and
expects exit 1 with the expected message; the clean copy and correctly attributed provider quotations must pass.
Prints 'provider privacy selftest: all N defects detected'. Offline.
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
CHECKER = ROOT / "scripts" / "provider_privacy_check.py"
NOTICE = Path("docs/guides/provider-privacy-notice.md")
REVIEW = Path("docs/lab/engineering/rounds/round3/research/provider-privacy-review.md")
REG = Path("docs/lab/engineering/research/sources.json")


def run(root):
    r = subprocess.run([sys.executable, "-I", str(CHECKER), "--root", str(root)], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def make_root(tmp, name):
    root = Path(tmp) / name
    for rel in (NOTICE, REVIEW, REG):
        (root / rel).parent.mkdir(parents=True, exist_ok=True)
        if rel == REG:
            (root / rel).write_text(LEGACY_REGISTER, encoding="utf-8")
        else:
            shutil.copyfile(ROOT / rel, root / rel)
    return root


def edit(rel, old, new, count=1):
    def f(root):
        p = root / rel
        t = p.read_text(encoding="utf-8")
        if old not in t:
            raise AssertionError(f"fixture text not found in {rel}: {old!r}")
        p.write_text(t.replace(old, new, count), encoding="utf-8")
    return f


def append_to_section(rel, heading, line):
    return edit(rel, heading + "\n", heading + "\n\n" + line + "\n")


CLAUDE = "## Claude (Anthropic API)"
LOCAL = "## Local server on this computer (LM Studio and Qwen example)"
LIMITS = "## Limitations"
KEY = "sk-" + "ant-api03-" + "Ab1" * 10

CASES = [
    ("missing notice section", edit(NOTICE, "## Offline native algorithms", "## Offline mode"), "missing section"),
    ("missing labelled line", edit(NOTICE, "**What is never sent:**", "**Not sent:**"), "What is never sent"),
    ("no unknown in a section", edit(NOTICE, "**What MidiGenesis does not know:**", "**Notes:**"), "does not know"),
    ("claude section missing S415", edit(NOTICE, "S415", "S000", -1), "S415"),
    ("local section missing S419", edit(NOTICE, "S419", "S000", -1), "S419"),
    ("offline without no provider", edit(NOTICE, "no provider", "a provider", -1), "no provider"),
    ("missing check date", edit(NOTICE, "2026-11-30", "recently", -1), "check date"),
    ("unattributed zero retention", append_to_section(NOTICE, CLAUDE, "Claude offers zero retention for MidiGenesis users."), "blanket"),
    ("unattributed fully private", append_to_section(NOTICE, LOCAL, "The local server is fully private."), "blanket"),
    ("never stored without source", append_to_section(NOTICE, CLAUDE, 'Anthropic states "prompts are never stored".'), "blanket"),
    ("source id but no attribution", append_to_section(NOTICE, CLAUDE, "Prompts are never stored (S414)."), "blanket"),
    ("stays on this computer unattributed", append_to_section(NOTICE, LOCAL, "Your requests stay on this computer."), "blanket"),
    ("blanket in review body", append_to_section(REVIEW, LIMITS, "MidiGenesis is completely private."), "blanket"),
    ("follow-up without owner", edit(REVIEW, "| MG-487 |", "| later |"), "follow-up"),
    ("follow-up claims code change", edit(REVIEW, "not changed in MG-495", "fixed", 1), "follow-up"),
    ("unknown source", append_to_section(REVIEW, LIMITS, "See S000 for more."), "S000"),  # MG-583: S999 is now registered
    ("missing review marker", edit(REVIEW, "No statement in this review is observed provider behaviour", "Reviewed"), "marker"),
    ("too few recipient rows", edit(REVIEW, "| Offline native algorithms |", "Offline native algorithms:"), "recipient"),
    ("e-mail in notice", append_to_section(NOTICE, CLAUDE, "Write to someone" + "@" + "example.org."), "e-mail"),
    ("profile path in notice", append_to_section(NOTICE, CLAUDE, "Key file in C:" + "\\" + "Us" + "ers" + "\\" + "x"), "profile path"),
    ("key-shaped text", append_to_section(NOTICE, CLAUDE, "Example key " + KEY), "key"),
]

ALLOWED = [
    ("attributed provider quote", append_to_section(NOTICE, CLAUDE,
     'Anthropic states that under a Legacy "zero data retention" arrangement prompts are not stored after the response (S414).')),
]


def main():
    failures, detected = [], 0
    with tempfile.TemporaryDirectory() as tmp:
        rc, out = run(make_root(tmp, "clean"))
        if rc != 0:
            failures.append(f"clean copy should pass, got {rc}:\n{out}")
        for i, (name, mutate) in enumerate(ALLOWED):
            root = make_root(tmp, f"ok{i}")
            mutate(root)
            rc, out = run(root)
            if rc != 0:
                failures.append(f"{name}: should pass, got {rc}:\n{out}")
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
        print(f"provider privacy selftest: FAIL ({detected}/{len(CASES)} defects detected)")
        return 1
    print(f"provider privacy selftest: all {len(CASES)} defects detected")
    return 0


if __name__ == "__main__":
    sys.exit(main())
