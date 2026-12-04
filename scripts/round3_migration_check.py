#!/usr/bin/env python3
"""MG-578 Round 3 migration audit. Standard library only; read-only.

Proves that the Round 3 activation (owner commit e637254 on baseline c8955b1) kept the cumulative plan and ledger
consistent:
  * ledger and concatenated plans (round-1, round-2 and round-3 archives; MG-582: the Round 3 plan is archived as
    docs/lab/engineering/rounds/archive/autocreator-round3.md and the active autocreator.md is the Round 4 plan, audited by
    round4_migration_check.py) hold exactly MG-001..MG-581, unique, contiguous, in order, each plan document holding
    its own range; ledger records after MG-581 are accepted only when the ledger declares `round4`;
  * MG-001..MG-301 equal the baseline records as canonical JSON, except MG-301 and records whose state changed with
    strictly extended evidence (reported as `allowed:`); identity fields never change; no status reset;
  * MG-302..MG-581 at activation equal the current append manifest (all pending, no evidence), apart from documented
    free-text wording edits (WORDING_EDITS, reported as `allowed:`), and the current ledger keeps
    their identity fields, which also match the active plan's dependency/slug/scope lines;
  * the round-1 digest check and the ledger validator pass.

Usage: python -I scripts/round3_migration_check.py check [--ledger P] [--manifest P] [--baseline-ledger P]
       [--activation-ledger P] [--baseline-rev REV] [--activation-rev REV] [--plans R1 R2 R3] [--migration-note P]
       [--no-validators]
Exit 0 OK, 1 problems found, 2 unreadable input or unavailable git revision.
"""
import argparse
import json
import re
import subprocess
import sys
import time
from collections import Counter
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BASELINE_REV = "c8955b1bd484df3ac33ce64a580a2ddfeb4e15bc"
ACTIVATION_REV = "e6372543a118af25b01db88145dc710e148ffac8"
MANIFEST_FORMAT = "midigenesis.round3.ledger_append_provenance"
HIST_COUNT, NEW_COUNT, TOTAL = 301, 280, 581
DOC_RANGES = {"round1": (1, 136), "round2": (137, 301), "round3": (302, 581)}
DEFAULT_PLANS = ("docs/lab/engineering/rounds/archive/autocreator-round1.md", "docs/lab/engineering/rounds/archive/autocreator-round2.md",
                 "docs/lab/engineering/rounds/archive/autocreator-round3.md")
IDENTITY = ("id", "name", "phase", "predecessors", "slug", "spec_path", "scope", "acceptance")
PLAN_FIELDS = ("name", "phase", "predecessors", "slug", "scope", "acceptance")
RESET_TARGETS = {"pass": {"pending", "in_progress", "blocked", "failed"},
                 "blocked": {"pending", "in_progress"}, "failed": {"pending", "in_progress"}}
# Documented post-activation edits to the append manifest (and matching ledger entry) that the activation snapshot
# comparison accepts and reports. Only free-text fields; never id, phase, predecessors, slug, spec_path or state.
# 23e49f4: owner-approved neutral legal-clearance wording, documented in docs/lab/engineering/rounds/round3/migration.md.
WORDING_EDITS = {"MG-316": {"fields": ("acceptance",), "commit": "23e49f4"}}
# Owner amendment 2026-12-01: curated per-role MCP tool use by in-app Claude/Qwen (autocreator.md section 6).
WORDING_EDITS.update({fid: {"fields": ("scope", "acceptance"), "commit": "owner tool-use amendment 2026-12-01"}
                      for fid in ("MG-361", "MG-362", "MG-373", "MG-374", "MG-375", "MG-494", "MG-496")})
WORDING_FIELDS = {"name", "scope", "acceptance"}
MIGRATION_NOTE = "docs/lab/engineering/rounds/round3/migration.md"
HEADING = re.compile(r"^#### (MG-\d{3}) — (.+)$")
PHASE = re.compile(r"^### Phase — (.+)$")
DEP = re.compile(r"^\*\*Dependency:\*\* ([^.]+)\. \*\*Spec slug:\*\* ([a-z0-9-]+)\. \*\*Scope:\*\* (.+?) "
                 r"\*\*Acceptance:\*\* (.+)$")


class InputError(Exception):
    pass


@dataclass
class Report:
    problems: list = field(default_factory=list)
    allowed: list = field(default_factory=list)
    info: list = field(default_factory=list)


def canon(obj) -> str:
    return json.dumps(obj, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def mg(n: int) -> str:
    return f"MG-{n:03d}"


def num(fid: str) -> int:
    try:
        return int(fid.split("-")[1])
    except (IndexError, ValueError, AttributeError):
        return -1


def check_ids(ids: list, first: int, last: int, label: str, r: Report) -> bool:
    expected = [mg(i) for i in range(first, last + 1)]
    if ids == expected:
        return True
    counts = Counter(ids)
    for fid in expected:
        if fid not in counts:
            r.problems.append(f"{fid} id: missing from {label}")
    for fid, n in sorted(counts.items()):
        if n > 1:
            r.problems.append(f"{fid} id: duplicate in {label} ({n} times)")
        if fid not in set(expected):
            r.problems.append(f"{fid} id: unexpected in {label} (expected {expected[0]}..{expected[-1]})")
    if len(ids) != len(expected):
        r.problems.append(f"{label} count: {len(ids)} records, expected {len(expected)}")
    elif set(ids) == set(expected):
        k = next(i for i, (a, b) in enumerate(zip(ids, expected)) if a != b)
        r.problems.append(f"{ids[k]} id: out of order in {label} at position {k + 1} (expected {expected[k]})")
    return False


def strip_period(s: str) -> str:
    s = s.strip()
    return s[:-1] if s.endswith(".") else s


def parse_plan(doc: str, text: str) -> list:
    """Independent of scripts/ledger.py parse_spec (research D2); attributes each entry to its document."""
    entries, phase = [], None
    for line in text.splitlines():
        m = PHASE.match(line)
        if m:
            phase = m.group(1).strip()
            continue
        m = HEADING.match(line)
        if m:
            entries.append({"id": m.group(1), "name": m.group(2).strip(), "phase": phase, "doc": doc, "dep": False})
            continue
        m = DEP.match(line)
        if m and entries and not entries[-1]["dep"]:
            dep = m.group(1).strip()
            entries[-1].update(dep=True, predecessors=[] if dep == "none" else [d.strip() for d in dep.split(",")],
                               slug=m.group(2), scope=strip_period(m.group(3)), acceptance=strip_period(m.group(4)))
    return entries


def audit_plans(plans: list, r: Report) -> dict:
    entries = []
    for doc, text in plans:
        entries.extend(parse_plan(doc, text))
    ok = check_ids([e["id"] for e in entries], 1, TOTAL, "plans", r)
    per_doc = Counter(e["doc"] for e in entries)
    for e in entries:
        lo, hi = DOC_RANGES.get(e["doc"], (0, -1))
        if not lo <= num(e["id"]) <= hi:
            r.problems.append(f"{e['id']} plan: declared in {e['doc']}, expected range {mg(lo)}..{mg(hi)}")
        if not e["dep"]:
            r.problems.append(f"{e['id']} plan: heading in {e['doc']} has no dependency/slug/scope line")
    if ok:
        r.info.append(f"plans {len(entries)} contiguous (" + ", ".join(f"{d} {per_doc[d]}" for d in DOC_RANGES) + ")")
    return {e["id"]: e for e in entries}


# Lead bookkeeping fields that never alter a verdict or its evidence (e.g. a recorded divergence note).
ANNOTATION_FIELDS = {"divergence", "next_action", "updated_utc"}
# Owner-authorized re-freezes of round-1 records whose original gate revision predates this repository's history
# (so regated() cannot prove descent). Each entry names the decision and the evidence; the record must still be a
# passing, re-recorded gate with every check exit 0 and its evidence files present (see docs/lab/engineering/rounds/round3/migration.md).
OWNER_REFREEZES = {"MG-104": {"decision": "owner 2026-12-01 \"Re-freeze and update\" (REAPER 7.86 import)",
                              "evidence": ".autonomy/evidence/MG-104/reaper-20261201T2020Z/README.md"}}


def refrozen(fid: str, c: dict) -> bool:
    """An owner-authorized re-freeze: the record was re-recorded from a gate (checks all exit 0, evidence present) and
    cites the named owner evidence in its real-validation sub-gate."""
    checks, ev = c.get("checks") or [], c.get("evidence") or []
    if not checks or not ev or any(x.get("exit_code") != 0 for x in checks):
        return False
    if any(not (ROOT / e).is_file() for e in ev):
        return False
    want = OWNER_REFREEZES[fid]["evidence"]
    rv = c.get("real_validation") or {}
    return (ROOT / want).is_file() and any(e.get("path") == want for e in rv.get("evidence", []))


def regated(b: dict, c: dict) -> bool:
    """A passing record re-recorded from a newer clean gate: the new source revision descends from the old one,
    every evidence manifest exists, and every recorded check exited 0 (ledger validate checks the rest)."""
    old, new = b.get("source_revision"), c.get("source_revision")
    checks, ev = c.get("checks") or [], c.get("evidence") or []
    if not old or not new or not checks or not ev or any(x.get("exit_code") != 0 for x in checks):
        return False
    if any(not (ROOT / e).is_file() for e in ev):
        return False
    try:
        p = subprocess.run(["git", "merge-base", "--is-ancestor", old, new], cwd=ROOT, capture_output=True)
    except OSError:
        return False
    return p.returncode == 0


def audit_historical(cur: dict, baseline: dict, r: Report, count: int = HIST_COUNT, rev: str = BASELINE_REV,
                     progress_id: str | None = None) -> None:
    """Compare the first `count` baseline records with the current ledger. `progress_id` names a record that may
    progress freely (identity still fixed): MG-301 for the Round 3 audit; MG-582 reuses this with count 581 and none."""
    progress_id = mg(HIST_COUNT) if progress_id is None and count == HIST_COUNT else progress_id
    allowed_before = len(r.allowed)
    base = baseline.get("features", [])[:count]
    if not check_ids([f.get("id") for f in base], 1, count, "baseline ledger", r):
        return
    unchanged = 0
    for b in base:
        fid = b["id"]
        c = cur.get(fid)
        if c is None:
            continue  # already reported as missing
        if canon(b) == canon(c):
            unchanged += 1
            continue
        bad = False
        for k in IDENTITY:
            if canon(b.get(k)) != canon(c.get(k)):
                r.problems.append(f"{fid} {k}: identity field changed since baseline {rev[:7]}")
                bad = True
        bs, cs = b.get("state"), c.get("state")
        if cs in RESET_TARGETS.get(bs, ()):
            r.problems.append(f"{fid} state: status reset {bs} -> {cs}")
            bad = True
        if bad:
            continue
        changed = sorted(k for k in set(b) | set(c) if canon(b.get(k)) != canon(c.get(k)))
        be, ce = b.get("evidence") or [], c.get("evidence") or []
        extended = len(ce) > len(be) and ce[:len(be)] == be
        if fid == progress_id:
            r.allowed.append(f"{fid} final reconciliation record may progress (changed: {', '.join(changed)})")
        elif bs != cs and extended:
            r.allowed.append(f"{fid} state {bs} -> {cs} backed by {len(ce) - len(be)} new evidence entries "
                             f"(changed: {', '.join(changed)})")
        elif bs != cs:
            r.problems.append(f"{fid} evidence: state {bs} -> {cs} without strictly extending baseline evidence")
        elif extended:
            r.allowed.append(f"{fid} re-gated in state {cs}: {len(ce) - len(be)} new evidence entries appended "
                             f"(changed: {', '.join(changed)})")
        elif set(changed) <= ANNOTATION_FIELDS:
            r.allowed.append(f"{fid} lead annotation only (changed: {', '.join(changed)})")
        elif bs == cs == "pass" and regated(b, c):
            r.allowed.append(f"{fid} re-gated pass: newer gate at {str(c.get('source_revision'))[:10]} descends from "
                             f"{str(b.get('source_revision'))[:10]}, all checks exit 0 (changed: {', '.join(changed)})")
        elif fid in OWNER_REFREEZES and bs == cs == "pass" and refrozen(fid, c):
            r.allowed.append(f"{fid} owner-authorized re-freeze: {OWNER_REFREEZES[fid]['decision']} "
                             f"(changed: {', '.join(changed)})")
        else:
            r.problems.append(f"{fid} {', '.join(changed)}: changed without a state change backed by new evidence "
                              f"(tampered)")
    n_allowed = len(r.allowed) - allowed_before
    r.info.append(f"historical: {count} records, {unchanged} unchanged, {n_allowed} allowed, "
                  f"{count - unchanged - n_allowed} not accepted")


def wording_edit_allowed(fid: str, diff: list, note: str, r: Report) -> bool:
    edit = WORDING_EDITS.get(fid)
    if not edit or not diff or not set(diff) <= set(edit["fields"]) or not set(diff) <= WORDING_FIELDS:
        return False
    if fid not in note or "wording edit" not in note.lower():
        r.problems.append(f"{fid} manifest: wording edit ({', '.join(diff)}) not documented in {MIGRATION_NOTE}")
        return True
    r.allowed.append(f"{fid} documented wording edit since activation in {', '.join(diff)} "
                     f"(commit {edit['commit']}, {MIGRATION_NOTE})")
    return True


def audit_manifest(manifest: dict, activation: dict, baseline: dict, r: Report, note: str = "") -> list:
    for k, v in (("format", MANIFEST_FORMAT), ("baseline_commit", BASELINE_REV), ("historical_count", HIST_COUNT),
                 ("new_count", NEW_COUNT), ("cumulative_count", TOTAL)):
        if manifest.get(k) != v:
            r.problems.append(f"manifest {k}: {manifest.get(k)!r}, expected {v!r}")
    mf = manifest.get("features", [])
    check_ids([f.get("id") for f in mf], HIST_COUNT + 1, TOTAL, "manifest", r)
    for f in mf:
        if f.get("state") != "pending" or f.get("evidence") or f.get("checks") or f.get("source_revision"):
            r.problems.append(f"{f.get('id')} manifest: state {f.get('state')!r} with evidence/checks, "
                              f"expected pending with none")
    act = activation.get("features", [])
    if check_ids([f.get("id") for f in act], 1, TOTAL, "activation ledger", r):
        for b, a in zip(baseline.get("features", []), act[:HIST_COUNT]):
            if canon(b) != canon(a):
                r.problems.append(f"{a['id']} activation: historical record changed by the activation commit")
        for m, a in zip(mf, act[HIST_COUNT:]):
            if canon(m) != canon(a):
                diff = sorted(k for k in set(m) | set(a) if canon(m.get(k)) != canon(a.get(k)))
                if m.get("id") == a.get("id") and wording_edit_allowed(a["id"], diff, note, r):
                    continue
                r.problems.append(f"{a['id']} manifest: activation record differs from manifest ({', '.join(diff)})")
    return mf


def audit_round3(cur: dict, mf: list, plan: dict, r: Report) -> None:
    bad_before = len(r.problems)
    for m in mf:
        fid = m.get("id")
        c = cur.get(fid)
        if c is None:
            continue
        for k in IDENTITY:
            if canon(m.get(k)) != canon(c.get(k)):
                r.problems.append(f"{fid} {k}: ledger value differs from manifest")
        p = plan.get(fid)
        if p is None or not p.get("dep"):
            continue
        for k in PLAN_FIELDS:
            if canon(sorted(p[k]) if k == "predecessors" else p[k]) != canon(
                    sorted(c.get(k) or []) if k == "predecessors" else c.get(k)):
                # free text is not echoed (keeps reworded phrases out of logs); short identifiers are
                shown = "" if k in WORDING_FIELDS or k == "phase" else f" ({c.get(k)!r} vs {p[k]!r})"
                r.problems.append(f"{fid} {k}: ledger value differs from plan{shown}")
        if c.get("spec_path") != f"specs/{num(fid):03d}-{c.get('slug')}":
            r.problems.append(f"{fid} spec_path: {c.get('spec_path')!r} does not match slug")
    if len(r.problems) == bad_before:
        r.info.append(f"round3: {len(mf)} records match the current manifest (activation snapshot plus documented edits); identity and plan fields match")


def audit(ledger: dict, manifest: dict, baseline: dict, activation: dict, plans: list, note: str = "") -> Report:
    """`manifest` is the current manifest; `note` is the text of docs/lab/engineering/rounds/round3/migration.md (documents wording edits)."""
    r = Report()
    feats = ledger.get("features", [])
    ids = [f.get("id") for f in feats]
    later = ids[TOTAL:]
    if later and isinstance(ledger.get("round4"), dict) and all(num(i) > TOTAL for i in later):
        ids = ids[:TOTAL]  # MG-582: Round 4 records follow; round4_migration_check.py audits them
        r.info.append(f"later rounds: {len(later)} records after MG-{TOTAL:03d} (ledger declares round4)")
    if check_ids(ids, 1, TOTAL, "ledger", r):
        r.info.append(f"ids: ledger {TOTAL} MG-001..MG-{TOTAL:03d} contiguous")
    cur = {}
    for f in feats:
        cur.setdefault(f.get("id"), f)
    plan = audit_plans(plans, r)
    if r.info and r.info[-1].startswith("plans "):
        r.info[-1] = r.info[-1].replace("plans ", "ids: plans ", 1)
    audit_historical(cur, baseline, r)
    hist_allowed = len(r.allowed)
    mf = audit_manifest(manifest, activation, baseline, r, note)
    if len(r.allowed) > hist_allowed:
        r.info.append(f"round3: {len(r.allowed) - hist_allowed} documented manifest wording edit(s) since activation")
    audit_round3(cur, mf, plan, r)
    return r


def read_json(path: Path) -> dict:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        raise InputError(f"input {path}: unreadable ({e.__class__.__name__}: {e})")


def git_ledger(rev: str) -> dict:
    try:
        p = subprocess.run(["git", "show", f"{rev}:.autonomy/ledger.json"], cwd=ROOT, capture_output=True)
    except OSError as e:
        raise InputError(f"git unavailable ({e}); cannot read ledger at {rev}")
    if p.returncode:
        raise InputError(f"revision {rev}: ledger not available ({p.stderr.decode(errors='replace').strip()}); "
                         f"a full-history clone is required")
    try:
        return json.loads(p.stdout.decode("utf-8"))
    except ValueError as e:
        raise InputError(f"revision {rev}: ledger unreadable ({e})")


def run_validators() -> list:
    out = []
    for name, cmd in (("baseline_check", ["scripts/baseline_check.py", "check"]),
                      ("ledger validate", ["scripts/ledger.py", "validate"])):
        p = subprocess.run([sys.executable, "-I", *cmd], cwd=ROOT, capture_output=True, text=True)
        out.append((name, p.returncode, (p.stdout + p.stderr).strip()))
    return out


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("check")
    c.add_argument("--ledger", default=str(ROOT / ".autonomy" / "ledger.json"))
    c.add_argument("--manifest", default=str(ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ledger-append.json"))
    c.add_argument("--baseline-ledger")
    c.add_argument("--activation-ledger")
    c.add_argument("--baseline-rev", default=BASELINE_REV)
    c.add_argument("--activation-rev", default=ACTIVATION_REV)
    c.add_argument("--plans", nargs=3, default=[str(ROOT / p) for p in DEFAULT_PLANS])
    c.add_argument("--migration-note", default=str(ROOT / MIGRATION_NOTE))
    c.add_argument("--no-validators", action="store_true")
    a = ap.parse_args(argv)
    t0 = time.monotonic()
    try:
        ledger = read_json(Path(a.ledger))
        manifest = read_json(Path(a.manifest))
        baseline = read_json(Path(a.baseline_ledger)) if a.baseline_ledger else git_ledger(a.baseline_rev)
        activation = read_json(Path(a.activation_ledger)) if a.activation_ledger else git_ledger(a.activation_rev)
        try:
            note = Path(a.migration_note).read_text(encoding="utf-8")
        except OSError as e:
            raise InputError(f"input {a.migration_note}: unreadable ({e})")
        plans = []
        for doc, p in zip(DOC_RANGES, a.plans):
            try:
                plans.append((doc, Path(p).read_text(encoding="utf-8")))
            except OSError as e:
                raise InputError(f"input {p}: unreadable ({e})")
    except InputError as e:
        print(f"FAIL: {e}")
        print("round3 migration: FAILED (1 problem)")
        return 2
    r = audit(ledger, manifest, baseline, activation, plans, note)
    if a.no_validators:
        r.info.append("validators: skipped")
    else:
        res = run_validators()
        for name, rc, text in res:
            if rc:
                r.problems.append(f"validator {name}: exit {rc}: {text.splitlines()[-1] if text else ''}")
        r.info.append("validators: " + "; ".join(f"{n} {'ok' if rc == 0 else 'FAILED'}" for n, rc, _ in res))
    for line in r.info:
        print(line)
    for line in r.allowed:
        print(f"allowed: {line}")
    for line in r.problems:
        print(f"FAIL: {line}")
    if r.problems:
        n = len(r.problems)
        print(f"round3 migration: FAILED ({n} problem{'s' if n != 1 else ''})")
        return 1
    print(f"round3 migration: OK ({time.monotonic() - t0:.1f}s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
