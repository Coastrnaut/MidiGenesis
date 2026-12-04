#!/usr/bin/env python3
"""MG-495: offline checker for the provider privacy notice and review.

Usage: python -I scripts/provider_privacy_check.py [--root DIR]

Reads docs/guides/provider-privacy-notice.md, docs/lab/engineering/rounds/round3/research/provider-privacy-review.md and
docs/lab/engineering/research/register/. Rejects:
  * missing notice/review sections, provider sections lacking any labelled part, provider sections without an
    explicit "unknown", missing per-provider source IDs, an offline section that does not say "no provider", and
    a missing check date;
  * blanket privacy or retention claims ("zero retention", "never stored", "fully private", "stays on this
    computer", ...) unless the same line cites a register source informing MG-495 AND attributes the words to the
    provider ("states", "says", "calls", "according to" or a double-quoted quotation); the review's
    `## Forbidden claims` section is exempt;
  * cited source IDs missing from the register; fewer than 4 data-recipient rows; follow-ups without an owning
    MG feature or not marked "not changed in MG-495"; a missing review marker sentence;
  * e-mail addresses, user-profile paths and key-shaped text in either document.
Exit 0 OK, 1 defects (one 'ERROR <file>: ...' line each), 2 unreadable input. No network, no subprocess, no writes.
"""
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from source_register import load_register  # noqa: E402

FEATURE = "MG-495"
NOTICE = Path("docs/guides/provider-privacy-notice.md")
REVIEW = Path("docs/lab/engineering/rounds/round3/research/provider-privacy-review.md")
REG = Path("docs/lab/engineering/research/register")
CHECK_DATE = "2026-11-30"
NOTICE_SECTIONS = ("## Before you enable a provider", "## Claude (Anthropic API)",
                   "## Local server on this computer (LM Studio and Qwen example)",
                   "## Approved server on another computer", "## Offline native algorithms",
                   "## Sources and check date")
PROVIDER_SECTIONS = {
    "## Claude (Anthropic API)": ("S414", "S415", "S416"),
    "## Local server on this computer (LM Studio and Qwen example)": ("S417", "S418", "S419"),
    "## Approved server on another computer": ("S418",),
}
LABELS = ("**Recipient:**", "**What is sent:**", "**What is never sent:**", "**What the provider says:**",
          "**What MidiGenesis does not know:**", "**What you can do:**")
REVIEW_SECTIONS = ("## Scope and non-goals", "## Divergence", "## Sources", "## Method", "## Data recipients",
                   "## Findings", "## Follow-ups", "## Forbidden claims", "## Limitations", "## Evidence status")
EXEMPT = "## Forbidden claims"
MARKER = ("No statement in this review is observed provider behaviour; all provider facts are the providers' own "
          "statements.")
BLANKET = ("zero retention", "zero data retention", "zero-retention", "zero-data-retention", "never stored",
           "never retained", "never logged", "never kept", "never saved", "fully private", "completely private",
           "100% private", "totally private", "entirely private", "private by design", "guaranteed privacy",
           "privacy guaranteed", "guaranteed private", "no data leaves", "no data ever leaves", "nothing leaves",
           "never leaves", "nothing is stored", "nothing is retained", "nothing is kept", "stays on this computer",
           "stay on this computer", "stays on your computer", "stay on your computer", "stays local", "stay local",
           "stays on the device", "stay on the device", "not used for training")
ATTRIB_RE = re.compile(r"\b(states?|stated|says|said|calls|according to|describes|documents)\b|\"", re.I)
SRC_RE = re.compile(r"\bS(\d{3})\b")
MG_RE = re.compile(r"\bMG-\d{3}\b")
EMAIL_RE = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}")
PROFILE_RE = re.compile(r"[A-Za-z]:[\\/]" + "[Uu]" + r"sers[\\/]|/" + "ho" + r"me/[a-z]|/" + "Us" + r"ers/[A-Za-z]")
KEY_RE = re.compile("sk" + r"-ant-[A-Za-z0-9]{3,}-[A-Za-z0-9_-]{20,}")


def sections(text):
    out, cur = {}, None
    for ln in text.splitlines():
        if ln.startswith("## "):
            cur = ln.strip()
            out[cur] = []
            continue
        if cur is not None:
            out[cur].append(ln)
    return {k: "\n".join(v) for k, v in out.items()}


def informs(register, sid):
    s = register.get(sid)
    return bool(s) and FEATURE in (s.get("informs") or [])


def blanket_errors(text, where, register, exempt=None):
    errs, skip = [], False
    for ln in text.splitlines():
        if ln.startswith("## "):
            skip = exempt is not None and ln.strip() == exempt
        if skip:
            continue
        low = ln.lower()
        hits = [p for p in BLANKET if p in low]
        if not hits:
            continue
        cited = [f"S{x}" for x in SRC_RE.findall(ln)]
        if any(informs(register, s) for s in cited) and ATTRIB_RE.search(ln):
            continue
        errs.append(f"ERROR {where}: blanket claim '{hits[0]}' without an attributed provider statement and "
                    f"source ID: {ln.strip()[:140]}")
    return errs


def common_errors(text, where, register):
    errs = []
    for sid in sorted({f"S{x}" for x in SRC_RE.findall(text)}):
        if sid not in register:
            errs.append(f"ERROR {where}: cited source {sid} missing from {REG.as_posix()}")
    if EMAIL_RE.search(text):
        errs.append(f"ERROR {where}: e-mail address in the document")
    if PROFILE_RE.search(text):
        errs.append(f"ERROR {where}: user profile path in the document")
    if KEY_RE.search(text):
        errs.append(f"ERROR {where}: API key-shaped text in the document")
    return errs


def check_notice(text, register):
    where, errs = NOTICE.as_posix(), []
    secs = sections(text)
    for h in NOTICE_SECTIONS:
        if h not in secs:
            errs.append(f"ERROR {where}: missing section '{h}'")
    for h, srcs in PROVIDER_SECTIONS.items():
        body = secs.get(h)
        if body is None:
            continue
        for lab in LABELS:
            if lab not in body:
                errs.append(f"ERROR {where}: section '{h}' lacks '{lab.strip('*:')}'")
        m = re.search(r"\*\*What MidiGenesis does not know:\*\*(.*?)(?=\n\*\*|\Z)", body, flags=re.S)
        if m and "unknown" not in m.group(1).lower():
            errs.append(f"ERROR {where}: section '{h}' does not state what is unknown ('What MidiGenesis does not "
                        f"know' must contain 'unknown')")
        for sid in srcs:
            if not re.search(rf"\b{sid}\b", body):
                errs.append(f"ERROR {where}: section '{h}' does not cite {sid}")
            elif not informs(register, sid):
                errs.append(f"ERROR {where}: {sid} does not list {FEATURE} in informs")
    off = secs.get("## Offline native algorithms")
    if off is not None and "no provider" not in off.lower():
        errs.append(f"ERROR {where}: offline section must say that no provider receives data ('no provider')")
    if CHECK_DATE not in text:
        errs.append(f"ERROR {where}: check date {CHECK_DATE} missing")
    errs += blanket_errors(text, where, register)
    errs += common_errors(text, where, register)
    return errs, sum(1 for h in PROVIDER_SECTIONS if h in secs)


def check_review(text, register):
    where, errs = REVIEW.as_posix(), []
    secs = sections(text)
    for h in REVIEW_SECTIONS:
        if h not in secs:
            errs.append(f"ERROR {where}: missing section '{h}'")
    if MARKER not in secs.get("## Evidence status", ""):
        errs.append(f"ERROR {where}: Evidence status lacks the marker sentence '{MARKER}'")
    rows = [ln for ln in secs.get("## Data recipients", "").splitlines()
            if ln.startswith("|") and not re.match(r"^\|\s*(-+|Provider)", ln)]
    if len(rows) < 4:
        errs.append(f"ERROR {where}: data recipients table needs 4 provider rows (has {len(rows)})")
    fups = [ln for ln in secs.get("## Follow-ups", "").splitlines() if re.match(r"^\|\s*F\d+\s*\|", ln)]
    if not fups:
        errs.append(f"ERROR {where}: no follow-up rows (F<n>)")
    for ln in fups:
        fid = ln.split("|")[1].strip()
        if not [m for m in MG_RE.findall(ln) if m != FEATURE]:
            errs.append(f"ERROR {where}: follow-up {fid} names no owning MG feature")
        if "not changed in MG-495" not in ln:
            errs.append(f"ERROR {where}: follow-up {fid} must be marked 'not changed in MG-495' (no code change)")
    for sid in ("S414", "S415", "S416", "S417", "S418", "S419"):
        if sid not in text:
            errs.append(f"ERROR {where}: source {sid} not cited")
    errs += blanket_errors(text, where, register, exempt=EXEMPT)
    errs += common_errors(text, where, register)
    return errs


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--root", type=Path, default=Path(__file__).resolve().parent.parent)
    a = ap.parse_args(argv)
    try:
        notice = (a.root / NOTICE).read_text(encoding="utf-8")
        review = (a.root / REVIEW).read_text(encoding="utf-8")
        reg = load_register(a.root / REG.parent)
    except (OSError, ValueError) as e:
        print(f"ERROR cannot read inputs: {e}")
        return 2
    register = {s.get("id"): s for s in reg.get("sources", []) if isinstance(s, dict)}
    errs, nsec = check_notice(notice, register)
    errs += check_review(review, register)
    if errs:
        print("\n".join(errs))
        print(f"FAIL: {len(errs)} defect(s)")
        return 1
    nsrc = len({f"S{x}" for x in SRC_RE.findall(notice + review)})
    print(f"provider privacy: OK ({nsec} provider sections, {nsrc} sources, 0 blanket claims)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
