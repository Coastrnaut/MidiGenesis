#!/usr/bin/env python3
"""MG-582 Round 4 migration audit. Standard library only; read-only.

Proves that the Round 4 activation kept the cumulative plan and ledger consistent, before and after the lead's
`python scripts/ledger.py extend --round 4`:
  * docs/lab/engineering/rounds/archive/autocreator-round3.md is byte-identical to autocreator.md at the Round 3 plan revision 04ae2f5c (git
    stores both with LF; a Windows checkout with CRLF compares equal after newline normalization);
  * the four plan documents (round 1, 2, 3 archives and the active autocreator.md) define MG-001..MG-610 once each,
    each in its own range, each with a dependency line; the active plan's feature index has one row per Round 4 ID;
  * every Round 4 entry (heading, dependency line, prompt block, post-gate line, phase) equals the owner's plan
    docs/lab/engineering/rounds/round4/round4-plan.md after normalizing the heading separator ("-" to the cumulative em dash);
  * the provenance manifest docs/lab/engineering/rounds/round4/ledger-append.json has counts 581/29/610 and 29 pending records equal to the
    plan's identity fields;
  * owner amendments (AMENDMENTS: MG-611, owner chat 2026-12-02) are appended after the original 29 entries in both
    plans and as pending ledger records after MG-610; the manifest, the round4 block and the original entries never
    change for them;
  * the ledger is either pre-extend (exactly MG-001..MG-581, no `round4` block) or extended (`round4` block valid,
    MG-001..MG-610, the 581 prior records unchanged against the ledger at round4.baseline_revision whose digest they
    reproduce, with the Round 3 audit's allowance rules for later legitimate progress, and Round 4 identity fields
    equal to the manifest and the plan);
  * the ledger validator and the Round 3 migration audit pass (unless --no-validators).
MG-612 (Round 5 activation): the Round 4 plan moved byte-identical to docs/lab/engineering/rounds/archive/autocreator-round4.md and the active
autocreator.md is the Round 5 plan (audited by round5_migration_check.py). The fourth plan document read here is that
archive when it exists (else autocreator.md, for older checkouts); ledger records after MG-611 are set aside when the
ledger declares `round5`, and are unexpected otherwise. The ledger's `round4` block keeps `plan: autocreator.md`, a
historical fact.

Usage: python -I scripts/round4_migration_check.py check [--ledger P] [--manifest P] [--plans R1 R2 R3 R4]
       [--round4-plan P] [--round3-source P | --round3-source-rev REV] [--baseline-ledger P] [--no-validators]
Exit 0 OK, 1 problems found, 2 unreadable input or unavailable git revision.
"""
import argparse
import hashlib
import json
import re
import subprocess
import sys
import time
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import round3_migration_check as rmc  # noqa: E402  (independent of ledger.py; shares the Round 3 allowance rules)

ROUND3_SOURCE_REV = "04ae2f5c70f6558185d76107b3bf067eefb6828f"
ARCHIVE = "docs/lab/engineering/rounds/archive/autocreator-round3.md"
OWNER_PLAN = "docs/lab/engineering/rounds/round4/round4-plan.md"
MANIFEST = "docs/lab/engineering/rounds/round4/ledger-append.json"
MANIFEST_FORMAT = "midigenesis.round4.ledger_append_provenance"
HIST, NEW, FIRST = 581, 29, 582
MANIFEST_LAST = 610  # the original 29 entries (docs/lab/engineering/rounds/round4/ledger-append.json); never changes
# Owner amendments after the original Round 4 plan: ID -> date of the owner's chat request. Each is appended once to both
# plan documents (after MG-610) and as one pending ledger record (`ledger.py amend-round4`); never part of the manifest.
AMENDMENTS = {"MG-611": "2026-12-02"}
TOTAL = MANIFEST_LAST + len(AMENDMENTS)
ROUND4_ARCHIVE = "docs/lab/engineering/rounds/archive/autocreator-round4.md"  # MG-612: the Round 4 plan, archived at the Round 5 activation
DEFAULT_PLANS = (("round1", "docs/lab/engineering/rounds/archive/autocreator-round1.md"), ("round2", "docs/lab/engineering/rounds/archive/autocreator-round2.md"),
                 ("round3", ARCHIVE),
                 ("round4", ROUND4_ARCHIVE if (ROOT / ROUND4_ARCHIVE).is_file() else "docs/lab/engineering/autocreator.md"))
DOC_RANGES = {"round1": (1, 136), "round2": (137, 301), "round3": (302, 581), "round4": (582, TOTAL)}
BLOCK = {"baseline_count": HIST, "new_count": NEW, "plan": "autocreator.md", "historical_plan": ARCHIVE,
         "append_manifest": MANIFEST}
ROW = re.compile(r"^\| (MG-\d{3}) \| (.+?) \| (\w+) \|\s*$", re.M)
OWNER_HEADING = re.compile(r"^#### (MG-\d{3}) - ", re.M)
OWNER_PHASE = re.compile(r"^### Phase - ", re.M)

Report, InputError, canon, mg, num = rmc.Report, rmc.InputError, rmc.canon, rmc.mg, rmc.num


def norm_newlines(b: bytes) -> bytes:
    return b.replace(b"\r\n", b"\n")


def normalize_owner(text: str) -> str:
    text = text.replace("\r\n", "\n")
    text = OWNER_PHASE.sub("### Phase — ", text)
    return OWNER_HEADING.sub(lambda m: f"#### {m.group(1)} — ", text)


def entry_blocks(text: str) -> dict:
    """ID -> entry text from its heading up to the next heading line (####, ### or ##), trailing blanks removed."""
    out, cur, buf = {}, None, []
    for line in text.replace("\r\n", "\n").split("\n") + ["## end"]:
        if line.startswith(("#### ", "### ", "## ")):
            if cur:
                out.setdefault(cur, "\n".join(buf).rstrip())
            m = rmc.HEADING.match(line)
            cur, buf = (m.group(1), [line]) if m else (None, [])
            continue
        if cur:
            buf.append(line)
    return out


def audit_archive(archive: bytes, source: bytes, r: Report) -> None:
    if norm_newlines(archive) == norm_newlines(source):
        r.info.append(f"archive: byte-identical to autocreator.md at {ROUND3_SOURCE_REV[:7]} ({len(norm_newlines(source))} "
                      f"committed bytes)")
    else:
        r.problems.append(f"archive {ARCHIVE} differs from autocreator.md at {ROUND3_SOURCE_REV[:7]} "
                          f"(must be byte-identical)")


def audit_plans(plans: list, owner_text: str, r: Report) -> dict:
    entries = []
    for doc, text in plans:
        entries.extend(rmc.parse_plan(doc, text))
    ok = rmc.check_ids([e["id"] for e in entries], 1, TOTAL, "plans", r)
    per_doc = Counter(e["doc"] for e in entries)
    for e in entries:
        lo, hi = DOC_RANGES.get(e["doc"], (0, -1))
        if not lo <= num(e["id"]) <= hi:
            r.problems.append(f"{e['id']} plan: declared in {e['doc']}, expected range {mg(lo)}..{mg(hi)}")
        if not e["dep"]:
            r.problems.append(f"{e['id']} plan: heading in {e['doc']} has no dependency/slug/scope line")
    if ok:
        r.info.append(f"ids: plans {len(entries)} contiguous (" + ", ".join(f"{d} {per_doc[d]}" for d in DOC_RANGES) + ")")
    active = dict(plans).get("round4", "")
    r4 = [e for e in entries if e["doc"] == "round4"]
    rows = Counter(m.group(1) for m in ROW.finditer(active))
    names = {m.group(1): m.group(2) for m in ROW.finditer(active)}
    for e in r4:
        if rows[e["id"]] != 1:
            r.problems.append(f"{e['id']} index: {rows[e['id']]} row(s) in the Round 4 plan's feature index (expected 1)")
        elif names[e["id"]] != e["name"]:
            r.problems.append(f"{e['id']} index: row name differs from the entry heading")
    owner_norm = normalize_owner(owner_text)
    own, act = entry_blocks(owner_norm), entry_blocks(active)
    own_entries = {e["id"]: e for e in rmc.parse_plan("owner", owner_norm)}
    for fid, block in own.items():
        if fid not in act:
            continue  # reported by the ID check
        if act[fid] != block:
            r.problems.append(f"{fid} plan: Round 4 plan entry differs from the owner plan {OWNER_PLAN}")
        a = next((e for e in r4 if e["id"] == fid), None)
        if a and a.get("phase") != own_entries.get(fid, {}).get("phase"):
            r.problems.append(f"{fid} plan: phase differs from the owner plan")
    for fid in sorted(set(act) - set(own)):
        if FIRST <= num(fid) <= TOTAL:
            r.problems.append(f"{fid} plan: not in the owner plan {OWNER_PLAN}")
    if len(own) != NEW + len(AMENDMENTS):
        r.problems.append(f"owner plan: {len(own)} entries, expected {NEW + len(AMENDMENTS)} ({NEW} original + "
                          f"{len(AMENDMENTS)} owner amendment(s))")
    return {e["id"]: e for e in entries}


def plan_identity(p: dict) -> dict:
    return {"name": p["name"], "phase": p["phase"], "predecessors": p.get("predecessors"), "slug": p.get("slug"),
            "scope": p.get("scope"), "acceptance": p.get("acceptance"),
            "spec_path": f"specs/{num(p['id']):03d}-{p.get('slug')}"}


def audit_round4_records(records: list, plan: dict, label: str, r: Report, ref: dict | None = None) -> None:
    for f in records:
        fid = f.get("id")
        if ref is not None:
            m = ref.get(fid)
            for k in rmc.IDENTITY:
                if m is not None and canon(m.get(k)) != canon(f.get(k)):
                    r.problems.append(f"{fid} {k}: ledger value differs from manifest")
        p = plan.get(fid)
        if p is None or not p.get("dep"):
            continue
        for k, v in plan_identity(p).items():
            cur = f.get(k)
            if k == "predecessors":
                v, cur = sorted(v or []), sorted(cur or [])
            if canon(v) != canon(cur):
                r.problems.append(f"{fid} {k}: {label} value differs from plan")


def audit_manifest(manifest: dict, plan: dict, r: Report) -> list:
    for k, v in (("format", MANIFEST_FORMAT), ("historical_count", HIST), ("new_count", NEW), ("cumulative_count", MANIFEST_LAST)):
        if manifest.get(k) != v:
            r.problems.append(f"manifest {k}: {manifest.get(k)!r}, expected {v!r}")
    mf = manifest.get("features", [])
    rmc.check_ids([f.get("id") for f in mf], FIRST, MANIFEST_LAST, "manifest", r)
    for f in mf:
        if f.get("state") != "pending" or f.get("evidence") or f.get("checks") or f.get("source_revision"):
            r.problems.append(f"{f.get('id')} manifest: state {f.get('state')!r} with evidence/checks, expected pending "
                              f"with none")
    audit_round4_records(mf, plan, "manifest", r)
    return mf


def audit_ledger(ledger: dict, mf: list, plan: dict, baseline: dict | None, r: Report) -> str:
    feats = ledger.get("features", [])
    ids = [f.get("id") for f in feats]
    later = ids[TOTAL:]
    if (later and isinstance(ledger.get("round5"), dict) and ids[:TOTAL] == [mg(n) for n in range(1, TOTAL + 1)]
            and all(isinstance(i, str) and re.fullmatch(r"MG-\d{3,}", i) and num(i) > TOTAL for i in later)):
        feats, ids = feats[:TOTAL], ids[:TOTAL]  # MG-612: Round 5 records follow; round5_migration_check.py audits them
        r.info.append(f"later rounds: {len(later)} records after MG-{TOTAL:03d} (ledger declares round5)")
    block = ledger.get("round4")
    if block is None:
        if rmc.check_ids(ids, 1, HIST, "ledger (pre-extend)", r):
            r.info.append(f"state: pre-extend ({HIST} records MG-001..MG-{HIST:03d}; MG-{FIRST}..MG-{TOTAL} planned, "
                          f"appended by the lead with `python scripts/ledger.py extend --round 4`)")
        return "pre-extend"
    if not isinstance(block, dict):
        r.problems.append("round4: block is not an object")
        return "extended"
    for k, v in BLOCK.items():
        if block.get(k) != v:
            r.problems.append(f"round4 {k}: {block.get(k)!r}, expected {v!r}")
    rev = str(block.get("baseline_revision") or "")
    if not re.fullmatch(r"[0-9a-f]{40}", rev):
        r.problems.append(f"round4 baseline_revision: {rev!r} is not a full commit id")
    # Owner amendments are appended one by one after MG-610 (`ledger.py amend-round4`); the ones not appended yet are
    # planned, like the Round 4 entries before the extend.
    present = set(ids)
    amended = 0
    for a in AMENDMENTS:
        if a not in present:
            break
        amended += 1
    last = MANIFEST_LAST + amended
    if rmc.check_ids(ids, 1, last, "ledger (round4 declared)", r):
        pending = list(AMENDMENTS)[amended:]
        r.info.append(f"state: extended ({last} records MG-001..MG-{last:03d}"
                      + (f"; owner amendment(s) {', '.join(pending)} planned, appended by the lead with "
                         f"`python scripts/ledger.py amend-round4`" if pending else "") + ")")
    cur = {}
    for f in feats:
        cur.setdefault(f.get("id"), f)
    if baseline is None:
        r.problems.append("round4 baseline: the ledger at round4.baseline_revision is unavailable; prior records "
                          "cannot be compared")
    else:
        prior = baseline.get("features", [])[:HIST]
        digest = hashlib.sha256(canon(prior).encode("utf-8")).hexdigest()
        if digest != block.get("baseline_records_sha256"):
            r.problems.append(f"round4 baseline_records_sha256: does not match the first {HIST} records of the baseline "
                              f"ledger at {rev[:10]}")
        rmc.audit_historical(cur, baseline, r, count=HIST, rev=rev or "unknown", progress_id=None)
    before = len(r.problems)
    audit_round4_records([cur[i] for i in (mg(n) for n in range(FIRST, TOTAL + 1)) if i in cur], plan, "ledger", r,
                         ref={f.get("id"): f for f in mf})
    if len(r.problems) == before:
        r.info.append(f"round4: {NEW} records match the manifest and the plan, {len(AMENDMENTS)} owner amendment(s) "
                      f"match the plan (identity fields; progress allowed)")
    return "extended"


def audit(ledger: dict, manifest: dict, plans: list, owner_text: str, archive: bytes, source: bytes,
          baseline: dict | None = None) -> Report:
    r = Report()
    audit_archive(archive, source, r)
    plan = audit_plans(plans, owner_text, r)
    mf = audit_manifest(manifest, plan, r)
    r.state = audit_ledger(ledger, mf, plan, baseline, r)
    return r


def git_bytes(rev: str, path: str) -> bytes:
    try:
        p = subprocess.run(["git", "show", f"{rev}:{path}"], cwd=ROOT, capture_output=True)
    except OSError as e:
        raise InputError(f"git unavailable ({e}); cannot read {path} at {rev}")
    if p.returncode:
        raise InputError(f"revision {rev}: {path} not available ({p.stderr.decode(errors='replace').strip()}); "
                         f"a full-history clone is required")
    return p.stdout


def read_bytes(path: Path) -> bytes:
    try:
        return path.read_bytes()
    except OSError as e:
        raise InputError(f"input {path}: unreadable ({e})")


def run_validators() -> list:
    out = []
    for name, cmd in (("ledger validate", ["scripts/ledger.py", "validate"]),
                      ("round3 migration", ["scripts/round3_migration_check.py", "check", "--no-validators"])):
        p = subprocess.run([sys.executable, "-I", *cmd], cwd=ROOT, capture_output=True, text=True)
        out.append((name, p.returncode, (p.stdout + p.stderr).strip()))
    return out


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("check")
    c.add_argument("--ledger", default=str(ROOT / ".autonomy" / "ledger.json"))
    c.add_argument("--manifest", default=str(ROOT / MANIFEST))
    c.add_argument("--plans", nargs=4, default=[str(ROOT / p) for _, p in DEFAULT_PLANS],
                   metavar=("R1", "R2", "R3", "R4"))
    c.add_argument("--round4-plan", default=str(ROOT / OWNER_PLAN))
    c.add_argument("--round3-source", default=None, help="file holding the Round 3 plan (default: git blob)")
    c.add_argument("--round3-source-rev", default=ROUND3_SOURCE_REV)
    c.add_argument("--baseline-ledger", default=None)
    c.add_argument("--no-validators", action="store_true")
    a = ap.parse_args(argv)
    t0 = time.monotonic()
    try:
        ledger = rmc.read_json(Path(a.ledger))
        manifest = rmc.read_json(Path(a.manifest))
        plans = [(doc, read_bytes(Path(p)).decode("utf-8")) for (doc, _), p in zip(DEFAULT_PLANS, a.plans)]
        owner = read_bytes(Path(a.round4_plan)).decode("utf-8")
        archive = read_bytes(Path(a.plans[2]))
        source = read_bytes(Path(a.round3_source)) if a.round3_source else git_bytes(a.round3_source_rev, "autocreator.md")
        baseline = None
        if isinstance(ledger.get("round4"), dict):
            if a.baseline_ledger:
                baseline = rmc.read_json(Path(a.baseline_ledger))
            else:
                rev = str(ledger["round4"].get("baseline_revision") or "")
                baseline = json.loads(git_bytes(rev, ".autonomy/ledger.json").decode("utf-8"))
    except (InputError, UnicodeDecodeError, ValueError) as e:
        print(f"FAIL: {e}")
        print("round4 migration: FAILED (1 problem)")
        return 2
    r = audit(ledger, manifest, plans, owner, archive, source, baseline)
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
        print(f"round4 migration: FAILED ({n} problem{'s' if n != 1 else ''})")
        return 1
    print(f"round4 migration: OK ({r.state}) ({time.monotonic() - t0:.1f}s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
