#!/usr/bin/env python3
"""MG-581 handoff checker. Standard library only, offline, read-only.

Usage: python -I scripts/handoff_check.py [--root DIR] [--self-test]

Checks docs/round3/handoff.md and the newest checkpoint against the live ledger:
  H1 "## Status" names the research preview, the release HOLD and a source revision (hex, 8+ characters)
  H2 "## Resume" has a fenced block with every resume command
  H3 "## One-shot prompt for the next session" has a fenced block naming CLAUDE.md, the ledger and the checkpoint,
     with no co-author or AI attribution text
  H4 "## Open work" names every ledger feature that is not pass; owner holds (MG-010, MG-135) are marked "hold"
  H5 "## Owner actions" names every pending or blocked real-validation sub-gate
  H6 "## Known limitations" table: every row cites an existing evidence path in backticks; required topics present
  H7 "## Future backlog" has at least 5 numbered items, each naming an MG ID or a repository path
  H8 the newest .autonomy/checkpoints/*.md has a "Next action" line, and a checkpoint links the handoff with the first
     resume command (later lead checkpoints in the usual format stay valid)
  H9 no user-profile path and no e-mail address in the handoff or the checkpoint
IDs listed as open that have passed since are reported as 'info' lines, never as errors (the lead keeps recording).
Exit 0 OK, 1 violations ('ERROR H<n> ...' lines), 2 missing input. Never touches the network; never edits the ledger.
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
sys.path.insert(0, str(ROOT / "scripts"))
from ledger import REAL_GATES  # noqa: E402
from quality_gate import ATTRIBUTION  # noqa: E402

HANDOFF = "docs/round3/handoff.md"
CHECKPOINTS = ".autonomy/checkpoints"
LEDGER = ".autonomy/ledger.json"
HOLDS = ("MG-010", "MG-135")
RESUME_COMMANDS = ("git pull --ff-only origin main", "python scripts/ledger.py validate",
                   "python -I scripts/final_reconcile.py verify", "python -I scripts/release_readiness.py verify",
                   "python -I scripts/handoff_check.py")
PROMPT_NAMES = ("CLAUDE.md", ".autonomy/ledger.json", ".autonomy/checkpoints/")
TOPICS = {"ci": r"\bCI\b", "performance": r"performance", "accessibility": r"accessib", "undocked": r"undocked",
          "package": r"package", "owner validation": r"owner-only|owner validation",
          "real-provider runs": r"real[- ]provider|MG-375"}
SECTIONS = ("## Status", "## Resume", "## One-shot prompt for the next session", "## Open work", "## Owner actions",
            "## Known limitations", "## Future backlog")
ID_RE = re.compile(r"\bMG-\d{3}\b")
EMAIL = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,}")
PROFILE = re.compile(r"[A-Za-z]:\\Users\\", re.I)
FENCE = re.compile(r"^```[^\n]*\n(.*?)^```", re.M | re.S)
CHECKPOINT_RE = re.compile(r"^\d{4}-\d{2}-\d{2}-\d{2}\.md$")


class Missing(Exception):
    pass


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


def table_rows(body: str) -> list[list[str]]:
    rows = [ln for ln in body.splitlines() if ln.startswith("|") and not re.match(r"^\|\s*:?-", ln)]
    return [[c.strip() for c in r.strip().strip("|").split("|")] for r in rows[1:]]


def check(root: Path, ledger: Path | None = None) -> tuple[list[str], list[str]]:
    errs, info = [], []
    hp = root / HANDOFF
    if not hp.is_file():
        raise Missing(HANDOFF)
    lp = Path(ledger) if ledger else root / LEDGER
    if not lp.is_file():
        raise Missing(LEDGER)
    try:
        data = json.loads(lp.read_text(encoding="utf-8"))
        feats = data["features"]
    except (ValueError, KeyError) as e:
        raise Missing(f"{LEDGER} unreadable: {e}")
    # MG-582: this handoff covers Round 3 (cumulative MG-001..MG-<round3 total>); later rounds' records are planned
    # work of their own plan, reported as information, never as lost Round 3 tasks
    r3 = data.get("round3") if isinstance(data.get("round3"), dict) else {}
    scope = (r3.get("baseline_count") or 0) + (r3.get("new_count") or 0)
    if scope:
        later = [f for f in feats if re.fullmatch(r"MG-\d{3,}", str(f.get("id"))) and int(str(f["id"])[3:]) > scope]
        feats = [f for f in feats if not any(f is x for x in later)]
        if later:
            info.append(f"info: later-round records {later[0]['id']}..{later[-1]['id']} ({len(later)}) are outside this "
                        f"Round 3 handoff (MG-001..MG-{scope:03d}); their plan is autocreator.md")
    text = hp.read_text(encoding="utf-8")
    secs = {h: section(text, h) for h in SECTIONS}
    for h, body in secs.items():
        if body is None:
            errs.append(f"ERROR H0 {HANDOFF}: missing section '{h}'")
    st = secs["## Status"] or ""
    if not re.search(r"research preview", st, re.I):
        errs.append("ERROR H1 status does not state the research preview")
    if "HOLD" not in st:
        errs.append("ERROR H1 status does not state the release HOLD")
    if not re.search(r"\b[0-9a-f]{8,40}\b", st):
        errs.append("ERROR H1 status names no source revision")
    blocks = FENCE.findall(secs["## Resume"] or "")
    resume = "\n".join(blocks)
    for c in RESUME_COMMANDS:
        if c not in resume:
            errs.append(f"ERROR H2 resume block lacks '{c}'")
    pblocks = FENCE.findall(secs["## One-shot prompt for the next session"] or "")
    prompt = "\n".join(pblocks)
    if not prompt.strip():
        errs.append("ERROR H3 no fenced one-shot prompt")
    for n in PROMPT_NAMES:
        if prompt.strip() and n not in prompt:
            errs.append(f"ERROR H3 one-shot prompt does not name {n}")
    if any(rx.search(prompt) for rx in ATTRIBUTION):
        errs.append("ERROR H3 one-shot prompt carries attribution text")
    open_body = secs["## Open work"] or ""
    open_ids = set(ID_RE.findall(open_body))
    by_id = {str(f.get("id")): f for f in feats}
    for f in feats:
        fid = str(f.get("id"))
        if f.get("state") != "pass" and fid not in open_ids:
            errs.append(f"ERROR H4 {fid} ({f.get('state')}) is not listed under '## Open work' (active task lost)")
    for fid in HOLDS:
        if by_id.get(fid, {}).get("state") == "blocked":
            row = next((ln for ln in open_body.splitlines() if fid in ln), "")
            if "hold" not in row.lower():
                errs.append(f"ERROR H4 {fid} is an owner hold but its open-work row does not say 'hold'")
    for fid in sorted(open_ids):
        if by_id.get(fid, {}).get("state") == "pass":
            info.append(f"info: {fid} is listed as open work but has passed since the handoff was written")
    own_ids = set(ID_RE.findall(secs["## Owner actions"] or ""))
    for f in feats:
        fid, rv = str(f.get("id")), f.get("real_validation") or {}
        if fid in REAL_GATES and rv.get("state") in ("pending", "blocked") and fid not in own_ids:
            errs.append(f"ERROR H5 {fid} real-validation sub-gate ({rv.get('state')}) is not listed under '## Owner actions'")
    lim = secs["## Known limitations"] or ""
    rows = table_rows(lim)
    if not rows:
        errs.append("ERROR H6 known limitations table is empty")
    for r in rows:
        paths = re.findall(r"`([^`]+)`", r[-1] if r else "")
        if not paths:
            errs.append(f"ERROR H6 limitation '{r[0] if r else ''}' cites no evidence path")
        for p in paths:
            if not (root / p).exists():
                errs.append(f"ERROR H6 limitation '{r[0]}' cites a missing path {p}")
    for topic, rx in TOPICS.items():
        if not any(re.search(rx, " ".join(r[:2]), re.I) for r in rows):
            errs.append(f"ERROR H6 required limitation topic '{topic}' missing")
    items = re.findall(r"^\d+\.\s+(.+)$", secs["## Future backlog"] or "", re.M)
    if len(items) < 5:
        errs.append(f"ERROR H7 future backlog has {len(items)} numbered items (at least 5)")
    for it in items:
        if not ID_RE.search(it) and not re.search(r"`[\w./-]+`", it):
            errs.append(f"ERROR H7 backlog item without an MG ID or path: {it[:80]}")
    cdir = root / CHECKPOINTS
    cps = sorted(p.name for p in cdir.iterdir() if CHECKPOINT_RE.match(p.name)) if cdir.is_dir() else []
    if not cps:
        errs.append("ERROR H8 no checkpoint")
        ctext = ""
    else:
        ctext = (cdir / cps[-1]).read_text(encoding="utf-8")
        if not re.search(r"^\**Next action", ctext, re.M):
            errs.append(f"ERROR H8 newest checkpoint {cps[-1]} has no 'Next action' line")
        # the handoff checkpoint (this one or an earlier one) links the handoff and carries the resume command, so
        # later lead checkpoints in the usual format stay valid
        linked = [n for n in cps if HANDOFF in (t := (cdir / n).read_text(encoding="utf-8")) and RESUME_COMMANDS[0] in t]
        if not linked:
            errs.append(f"ERROR H8 no checkpoint links {HANDOFF} with the resume command")
    for name, t in ((HANDOFF, text), ("checkpoint", ctext)):
        for i, ln in enumerate(t.splitlines(), 1):
            if EMAIL.search(ln):
                errs.append(f"ERROR H9 {name}:{i} e-mail address")
            if PROFILE.search(ln):
                errs.append(f"ERROR H9 {name}:{i} user-profile path")
    return errs, info


# --------------------------------------------------------------------------------------------------------------------
def self_test() -> int:
    def fixture(tmp: Path) -> Path:
        root = tmp / "repo"
        (root / "docs" / "round3").mkdir(parents=True)
        shutil.copyfile(ROOT / HANDOFF, root / HANDOFF)
        (root / ".autonomy").mkdir()
        shutil.copyfile(ROOT / LEDGER, root / LEDGER)
        shutil.copytree(ROOT / CHECKPOINTS, root / CHECKPOINTS)
        for p in re.findall(r"`([^`]+)`", section((ROOT / HANDOFF).read_text(encoding="utf-8"),
                                                  "## Known limitations") or ""):
            src, dst = ROOT / p, root / p
            if src.is_file():
                dst.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(src, dst)
            elif src.is_dir():
                dst.mkdir(parents=True, exist_ok=True)
        return root

    def edit(root, rel, old, new, regex=False):
        p = root / rel
        s = p.read_text(encoding="utf-8")
        s2 = re.sub(old, new, s, count=1, flags=re.M) if regex else s.replace(old, new, 1)
        if s2 == s:
            raise AssertionError(f"self-test mutation did not apply: {old!r}")
        p.write_text(s2, encoding="utf-8")

    def ledger(root, fn):
        p = root / LEDGER
        d = json.loads(p.read_text(encoding="utf-8"))
        fn(d["features"])
        p.write_text(json.dumps(d), encoding="utf-8")

    def first_open(root):
        d = json.loads((root / LEDGER).read_text(encoding="utf-8"))
        # any feature that is not pass (pending first; once everything else passes, the owner holds remain)
        # only IDs the handoff covers (MG-001..MG-581); Round 4 records are outside its scope
        scoped = [f for f in d["features"] if int(f["id"].split("-")[1]) <= 581]
        open_ids = [f["id"] for f in scoped if f["state"] == "pending"]
        open_ids += [f["id"] for f in scoped if f["state"] not in ("pass", "pending")]
        return open_ids[0]

    def drop_open_row(root):
        fid = first_open(root)
        p = root / HANDOFF
        s = p.read_text(encoding="utf-8")
        body = section(s, "## Open work")
        new_body = "\n".join(ln for ln in body.splitlines() if fid not in ln)
        p.write_text(s.replace(body, new_body, 1), encoding="utf-8")

    def drop_owner_row(root):
        p = root / HANDOFF
        s = p.read_text(encoding="utf-8")
        body = section(s, "## Owner actions")
        new_body = "\n".join(ln for ln in body.splitlines() if "MG-351" not in ln)
        p.write_text(s.replace(body, new_body, 1), encoding="utf-8")

    def newer_checkpoint(root):
        (root / CHECKPOINTS / "2099-01-01-01.md").write_text("# Checkpoint\n\nNothing.\n", encoding="utf-8")

    def new_pending(root):
        def f(feats):
            p = next(x for x in feats if x["state"] == "pass" and x["id"] not in REAL_GATES and x["id"] not in
                     section((root / HANDOFF).read_text(encoding="utf-8"), "## Open work"))
            p["state"] = "pending"
        ledger(root, f)

    cases = [
        ("open item dropped", "H4", drop_open_row),
        ("ledger gains a pending feature", "H4", new_pending),
        ("hold not marked", "H4", lambda r: edit(r, HANDOFF, r"(\| MG-135 \|[^\n]*?)\bhold\b", r"\1open", True)),
        ("owner action dropped", "H5", drop_owner_row),
        ("status without preview", "H1", lambda r: edit(r, HANDOFF, "research preview", "preview")),
        ("status without HOLD", "H1", lambda r: edit(r, HANDOFF, "HOLD", "open")),
        ("resume command missing", "H2", lambda r: edit(r, HANDOFF, "python scripts/ledger.py validate", "python scripts/ledger.py summary")),
        ("prompt with attribution", "H3", lambda r: edit(r, HANDOFF, "Read CLAUDE.md", "Co-" + "Authored-" + "By: x\nRead CLAUDE.md")),
        ("prompt without ledger", "H3", lambda r: edit(r, HANDOFF, ".autonomy/ledger.json (current", "the ledger (current")),
        ("limitation path missing", "H6", lambda r: edit(r, HANDOFF, "`docs/round3/performance/gate.md`", "`docs/round3/performance/none.md`")),
        ("limitation topic missing", "H6", lambda r: edit(r, HANDOFF, r"^\| Undocked[^\n]*\n", "", True)),
        ("backlog too short", "H7", lambda r: edit(r, HANDOFF, r"^## Future backlog\n", "## Future backlog\n\n## Removed\n", True)),
        ("stale checkpoint", "H8", newer_checkpoint),
        ("checkpoint does not link the handoff", "H8",
         lambda r: [p.write_text(p.read_text(encoding="utf-8").replace(HANDOFF, "docs/round3/other.md"), encoding="utf-8")
                    for p in sorted((r / CHECKPOINTS).glob("*.md"))]),
        ("e-mail", "H9", lambda r: edit(r, HANDOFF, "## Status", "## Status\n\nContact someone@example.org.")),
        ("profile path", "H9", lambda r: edit(r, HANDOFF, "## Status", "## Status\n\nSee C:\\Users\\someone\\notes.")),
        ("section missing", "H0", lambda r: edit(r, HANDOFF, "## Owner actions", "## Owner things")),
    ]
    missed, ran = [], 0
    with tempfile.TemporaryDirectory(prefix="mg_handoff_") as t:
        errs, _ = check(fixture(Path(t)))
        if errs:
            print("handoff selftest: baseline (live documents) not clean:")
            for e in errs:
                print("  " + e)
            return 1
    for name, rule, mutate in cases:
        with tempfile.TemporaryDirectory(prefix="mg_handoff_case_") as t:
            root = fixture(Path(t))
            mutate(root)
            ran += 1
            found, _ = check(root)
            if not any(e.startswith(f"ERROR {rule} ") for e in found):
                missed.append(f"{name} (expected {rule}; got {found[:2]})")
    # a feature recorded as pass after the handoff: info only, no error
    with tempfile.TemporaryDirectory(prefix="mg_handoff_info_") as t:
        root = fixture(Path(t))
        fid = first_open(root)
        ledger(root, lambda feats: next(x for x in feats if x["id"] == fid).update(state="pass"))
        ran += 1
        found, info = check(root)
        if found or not any(fid in i for i in info):
            missed.append(f"passed-since item should be info only (errors {found[:2]}, info {info[:1]})")
    with tempfile.TemporaryDirectory(prefix="mg_handoff_miss_") as t:
        root = fixture(Path(t))
        (root / HANDOFF).unlink()
        ran += 1
        try:
            check(root)
            missed.append("missing handoff not reported as missing input")
        except Missing:
            pass
    if missed:
        print(f"handoff selftest: {len(missed)} of {ran} defects missed:")
        for m in missed:
            print("  " + m)
        return 1
    print(f"handoff selftest: all {ran} defects detected")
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
        errs, info = check(Path(a.root).resolve())
    except Missing as e:
        print(f"handoff: missing input {e}")
        return 2
    for i in info:
        print(i)
    for e in errs:
        print(e)
    if errs:
        print(f"handoff: {len(errs)} violation(s)")
        return 1
    print(f"handoff: OK (open work and owner actions complete against the ledger, limitations cite evidence, "
          f"checkpoint current; {len(info)} item(s) passed since)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
