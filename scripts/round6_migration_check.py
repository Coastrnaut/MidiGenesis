#!/usr/bin/env python3
"""MG-644 Round 6 migration audit. Standard library only; read-only; offline.

Proves that the Round 6 activation kept the cumulative plan and ledger consistent, before and after the lead's
`python scripts/ledger.py extend --round 6`:
  * docs/lab/engineering/rounds/archive/autocreator-round5.md is byte-identical to autocreator.md at the Round 5 plan
    revision c74d5ff2 (git stores both with LF; a Windows checkout with CRLF compares equal after newline normalization);
  * the six plan documents (round 1..5 archives and the active docs/lab/engineering/autocreator.md) define MG-001 to the
    last amendment id (the extend's MG-644..MG-827 plus the Round 6 amendments the id map's `amendments` header lists, in
    order: rp178 MG-828..MG-835, then cpptools from MG-836, ...) once each, each in its own range, each
    with a dependency line; the active plan's feature index has one row per Round 6 ID whose name equals the heading;
  * every Round 6 entry of the active plan equals its entry in docs/lab/engineering/rounds/round6/round6-plan.md, and
    that file's entries equal a fresh render of the research proposal docs/lab/round6/ledger-proposal.json through the
    frozen id map plus the amendment pairs (scripts/round6_bootstrap.py prepare_amended: MG-644..MG-827 never
    renumbered; proposal predecessors of a frozen entry that name a later amended id are deferred, not applied);
  * the id map docs/lab/engineering/rounds/round6/id-map.json maps every proposal R6 id to exactly one MG id in
    MG-644 to the last amendment id and back; its frozen part equals the R6 id notes of the extend manifest, its amended part equals
    round6_bootstrap.AMENDMENTS and the proposal, and it records the sha256 of docs/lab/round6/experiments-r6.md (LF
    text) as the preregistration freeze reference;
  * the append manifest docs/lab/engineering/rounds/round6/ledger-append.json has counts 643/184/827 and 184 pending
    records whose identity fields equal the plan and whose notes equal the id map (R6 id and proposal-only keys); the
    amendment manifest ledger-amend-<name>.json of each applied amendment has counts base/new/cumulative (rp178:
    827/8/835) and pending records (notes: id map plus the amendment note);
  * the ledger is pre-extend (exactly MG-001..MG-643, `round5` declared, no `round6`), extended (`round6` block valid,
    MG-001..MG-827, the 643 prior records unchanged against the ledger at round6.baseline_revision whose digest they
    reproduce, with the earlier audits' allowance rules for later legitimate progress, and Round 6 identity fields and
    notes equal to the manifest) or amended (as extended, plus the records of the first N amendments of the id map,
    each equal to its amendment manifest, and one `round6_amendments` entry per amendment in order, appended by
    `ledger.py amend-round6`; later amendments of the id map are planned);
  * Round 6 path rules over the active plan, docs/lab/engineering/rounds/round6/ and the research plan, prompts and
    preregistration in docs/lab/round6/: no retired `docs/round6/` path (text that names the retired path as the rule,
    "retired docs/round6/", is allowed), every path ending in `autocreator.md` is `docs/lab/engineering/autocreator.md`,
    and no engineering output (results/, evidence-build.json, id-map.json, claim-table-rules.md, evidence-release/,
    ledger-append.json, final-reconciliation.md) under docs/lab/round6/;
  * the ledger validator and the Round 5 migration audit pass (unless --no-validators).

Usage: python -I scripts/round6_migration_check.py check [--ledger P] [--manifest P] [--amend-manifest P] [--id-map P] [--proposal P]
       [--experiments P] [--plans R1 R2 R3 R4 R5 ACTIVE] [--round6-plan P] [--round5-source P | --round5-source-rev REV]
       [--baseline-ledger P] [--no-validators]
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
import round3_migration_check as rmc  # noqa: E402  (independent of ledger.py; shares the allowance rules)
import round4_migration_check as r4m  # noqa: E402  (entry blocks, plan identity, git and file readers)
import round6_bootstrap as boot  # noqa: E402  (proposal mapping and plan-section rendering)

ROUND5_SOURCE_REV = "c74d5ff2c7f9b44a746c947f4c60d25822e3b42e"  # MG-612: the Round 5 plan (blob b052a384)
ARCHIVE = "docs/lab/engineering/rounds/archive/autocreator-round5.md"
ACTIVE = "docs/lab/engineering/autocreator.md"
ROUND6_DIR = "docs/lab/engineering/rounds/round6"
ROUND6_PLAN = f"{ROUND6_DIR}/round6-plan.md"
MANIFEST = f"{ROUND6_DIR}/ledger-append.json"
ID_MAP = f"{ROUND6_DIR}/id-map.json"
RESEARCH_DIR = "docs/lab/round6"
PROPOSAL = f"{RESEARCH_DIR}/ledger-proposal.json"
EXPERIMENTS = f"{RESEARCH_DIR}/experiments-r6.md"
OWNER_PLAN = f"{RESEARCH_DIR}/round6-plan.md"
RESEARCH_TEXTS = (OWNER_PLAN, f"{RESEARCH_DIR}/prompts.md", EXPERIMENTS)
MANIFEST_FORMAT = "midigenesis.round6.ledger_append_provenance"
AMEND_MANIFEST = f"{ROUND6_DIR}/ledger-amend-rp178.json"
AMEND_FORMAT = "midigenesis.round6.ledger_amendment_provenance"
HIST, NEW, FIRST = 643, 184, 644
TOTAL = HIST + NEW  # 827: the extend (frozen)
# The Round 6 amendments (rp178 MG-828..MG-835, cpptools, ...) and every count that includes them derive from the
# id map's `amendments` header and the proposal (scope()); AMEND_MANIFEST names the first one's manifest.
DEFAULT_PLANS = (("round1", "docs/lab/engineering/rounds/archive/autocreator-round1.md"),
                 ("round2", "docs/lab/engineering/rounds/archive/autocreator-round2.md"),
                 ("round3", "docs/lab/engineering/rounds/archive/autocreator-round3.md"),
                 ("round4", "docs/lab/engineering/rounds/archive/autocreator-round4.md"),
                 ("round5", ARCHIVE), ("active", ACTIVE))
DOC_RANGES = {"round1": (1, 136), "round2": (137, 301), "round3": (302, 581), "round4": (582, 611),
              "round5": (612, 643), "active": (FIRST, TOTAL)}  # active: plus the amendments (scope())
BLOCK = {"baseline_count": HIST, "new_count": NEW, "plan": ACTIVE, "historical_plan": ARCHIVE,
         "append_manifest": MANIFEST, "owner_plan": OWNER_PLAN}
ROW = re.compile(r"^\| (MG-\d{3}) \| (.+?) \| (\w+) \|\s*$", re.M)
ENGINEERING_OUTPUTS = ("results/", "evidence-build.json", "id-map.json", "claim-table-rules.md", "evidence-release/",
                       "ledger-append.json", "final-reconciliation.md")
RETIRED = re.compile(r"(?<!lab/)docs/round6/")
PLAN_REF = re.compile(r"[\w./-]*autocreator\.md")
MISPLACED = re.compile(r"docs/lab/round6/(" + "|".join(re.escape(x) for x in ENGINEERING_OUTPUTS) + ")")

Report, InputError, canon, mg, num = rmc.Report, rmc.InputError, rmc.canon, rmc.mg, rmc.num
norm_newlines, read_bytes, git_bytes = r4m.norm_newlines, r4m.read_bytes, r4m.git_bytes
entry_blocks = r4m.entry_blocks


def text_sha256(data: bytes) -> str:
    return hashlib.sha256(data.replace(b"\r\n", b"\n")).hexdigest()


def audit_archive(archive: bytes, source: bytes, r: Report) -> None:
    if norm_newlines(archive) == norm_newlines(source):
        r.info.append(f"archive: byte-identical to autocreator.md at {ROUND5_SOURCE_REV[:7]} "
                      f"({len(norm_newlines(source))} committed bytes)")
    else:
        r.problems.append(f"archive {ARCHIVE} differs from autocreator.md at {ROUND5_SOURCE_REV[:7]} "
                          f"(must be byte-identical)")


def section_body(text: str) -> str:
    """The entries of a plan-section file: from the first phase heading on, LF, trailing blank lines removed."""
    t = text.replace("\r\n", "\n")
    i = t.find("### Phase — ")
    return t[i:].rstrip("\n") if i >= 0 else ""


def scope(id_map: dict | None, proposal: dict) -> dict:
    """The Round 6 amendments applied to the plan and the id map (its `amendments` header, a prefix of
    round6_bootstrap.AMENDMENTS), resolved against the proposal, and the counts derived from them."""
    applied, errs = boot.applied_amendments(id_map or {})
    resolved, rerrs = boot.resolve_amendments(proposal, applied)
    ams, base = [], TOTAL
    for a in resolved:
        ids = [m for _r6, m in a["map"]]
        ams.append({"name": a["name"], "date": a.get("date"), "provenance": a.get("provenance"), "ids": ids,
                    "pairs": a["map"], "base_count": base, "manifest": f"{ROUND6_DIR}/ledger-amend-{a['name']}.json",
                    "note": f"R6 amendment {a['name']}: {a.get('provenance')}"})
        base += len(ids)
    amended = [i for a in ams for i in a["ids"]]
    return {"applied": applied, "resolved": resolved, "amendments": ams, "amended": amended,
            "new_all": NEW + len(amended), "total_all": TOTAL + len(amended), "errors": errs + rerrs,
            "doc_ranges": {**DOC_RANGES, "active": (FIRST, TOTAL + len(amended))}}


def span(ids: list) -> str:
    return f"{ids[0]}..{ids[-1]}" if ids else "none"


def audit_plans(plans: list, round6_plan: str, proposal: dict, r: Report, id_map: dict | None = None,
                S: dict | None = None) -> dict:
    S = S or scope(id_map, proposal)
    total_all, new_all = S["total_all"], S["new_all"]
    entries = []
    for doc, text in plans:
        entries.extend(rmc.parse_plan(doc, text))
    ok = rmc.check_ids([e["id"] for e in entries], 1, total_all, "plans", r)
    per_doc = Counter(e["doc"] for e in entries)
    for e in entries:
        lo, hi = S["doc_ranges"].get(e["doc"], (0, -1))
        if not lo <= num(e["id"]) <= hi:
            r.problems.append(f"{e['id']} plan: declared in {e['doc']}, expected range {mg(lo)}..{mg(hi)}")
        if not e["dep"]:
            r.problems.append(f"{e['id']} plan: heading in {e['doc']} has no dependency/slug/scope line")
    if ok:
        r.info.append(f"ids: plans {len(entries)} contiguous (" + ", ".join(f"{d} {per_doc[d]}" for d in DOC_RANGES) + ")")
    active = dict(plans).get("active", "")
    r6 = [e for e in entries if e["doc"] == "active"]
    rows = Counter(m.group(1) for m in ROW.finditer(active))
    names = {m.group(1): m.group(2) for m in ROW.finditer(active)}
    for e in r6:
        if rows[e["id"]] != 1:
            r.problems.append(f"{e['id']} index: {rows[e['id']]} row(s) in the active plan's feature index (expected 1)")
        elif names[e["id"]] != e["name"]:
            r.problems.append(f"{e['id']} index: row name differs from the entry heading")
    own, act = entry_blocks(round6_plan), entry_blocks(active)
    own_entries = {e["id"]: e for e in rmc.parse_plan("round6-plan", round6_plan.replace("\r\n", "\n"))}
    for fid, block in own.items():
        if fid not in act:
            continue  # reported by the ID check
        if act[fid] != block:
            r.problems.append(f"{fid} plan: active entry differs from {ROUND6_PLAN}")
        a = next((e for e in r6 if e["id"] == fid), None)
        if a and a.get("phase") != own_entries.get(fid, {}).get("phase"):
            r.problems.append(f"{fid} plan: phase differs from {ROUND6_PLAN}")
    for fid in sorted(set(act) - set(own)):
        if FIRST <= num(fid) <= total_all:
            r.problems.append(f"{fid} plan: not in {ROUND6_PLAN}")
    if len(own) != new_all:
        r.problems.append(f"{ROUND6_PLAN}: {len(own)} entries, expected {new_all}")
    _mapping, es, deferred, errs = boot.prepare_amended(proposal, id_map or {}, S["applied"])
    errs = S["errors"] + errs
    if errs:
        r.problems.extend(f"proposal: {e}" for e in errs[:20])
    elif section_body(boot.render_section(es, boot.amendment_intros(S["resolved"], proposal))) != \
            section_body(round6_plan):
        r.problems.append(f"{ROUND6_PLAN} differs from a fresh render of {PROPOSAL} (frozen id map plus the "
                          "amendment pairs); the frozen entries are never regenerated, amended entries come from "
                          "`python -I scripts/round6_bootstrap.py amend-apply`")
    else:
        r.info.append(f"plan section: {len(es)} entries equal a fresh render of the proposal (frozen id map, "
                      f"{len(S['amended'])} amended)")
    if deferred and not errs:
        held = sorted({d.split(" (")[1].split(")")[0] for d in deferred})
        r.info.append(f"deferred: {len(deferred)} proposal predecessor(s) of existing entries ({', '.join(held)}) "
                      "name later amended ids; existing predecessors kept")
    return {e["id"]: e for e in entries}


def audit_id_map(id_map: dict, proposal: dict, experiments: bytes, r: Report, manifest: dict | None = None,
                 S: dict | None = None) -> dict:
    """Returns MG id -> expected notes."""
    S = S or scope(id_map, proposal)
    total_all = S["total_all"]
    feats = [f for f in id_map.get("features") or [] if isinstance(f, dict)]
    r6s, mgs = Counter(f.get("r6") for f in feats), Counter(f.get("mg") for f in feats)
    before = len(r.problems)
    for k, v in (("format", "midigenesis.round6.id_map"), ("first", mg(FIRST)), ("count", S["new_all"]),
                 ("frozen_count", NEW)):
        if id_map.get(k) != v:
            r.problems.append(f"id map {k}: {id_map.get(k)!r}, expected {v!r}")
    r.problems.extend(f"id map: {e}" for e in S["errors"])
    for i, n in sorted(r6s.items(), key=lambda kv: str(kv[0])):
        if n > 1:
            r.problems.append(f"id map: R6 id {i} appears {n} times")
    for i, n in sorted(mgs.items(), key=lambda kv: str(kv[0])):
        if n > 1:
            r.problems.append(f"id map: MG id {i} appears {n} times")
        if not (isinstance(i, str) and re.fullmatch(r"MG-\d{3}", i) and FIRST <= num(i) <= total_all):
            r.problems.append(f"id map: MG id {i!r} outside {mg(FIRST)}..{mg(total_all)}")
    got = {f.get("r6"): f.get("mg") for f in feats}
    pids = {f.get("id") for f in proposal.get("features") or []}
    for r6 in sorted(pids - set(r6s), key=str):
        r.problems.append(f"id map: proposal R6 id {r6} missing")
    for r6 in sorted(set(r6s) - pids, key=str):
        r.problems.append(f"id map: R6 id {r6} not in the proposal")
    # frozen part: equal to the R6 id notes of the extend manifest (MG-644..MG-827 never renumbered)
    if manifest is not None:
        frozen = {}
        for f in manifest.get("features") or []:
            n = next((x for x in f.get("notes") or [] if str(x).startswith("R6 id: ")), None)
            if n:
                frozen[str(n)[7:]] = f.get("id")
        diff = sorted(k for k in frozen if got.get(k) != frozen[k])
        if diff:
            r.problems.append(f"id map: {len(diff)} R6 id(s) map differently from the frozen extend mapping (R6 id "
                              f"notes of {MANIFEST}), first {diff[0]}: {got.get(diff[0])} vs {frozen[diff[0]]}")
    # amended part: equal to round6_bootstrap.AMENDMENTS resolved against the proposal, entries rendered from it
    pairs = [p for a in S["amendments"] for p in a["pairs"]]
    for r6, m in pairs:
        if got.get(r6) != m:
            r.problems.append(f"id map: amended {r6} maps to {got.get(r6)}, expected {m} (round6_bootstrap.AMENDMENTS)")
    if len(r.problems) == before:
        amended_r6 = {r6 for r6, _m in pairs}
        want = boot.amended_id_map({**id_map, "features": [e for e in feats if e.get("r6") not in amended_r6]},
                                   proposal, S["applied"])
        wf = {e["r6"]: e for e in want["features"]}
        for r6, _m in pairs:
            e = next((x for x in feats if x.get("r6") == r6), None)
            # batch is research scheduling order, regenerated with every proposal; identity is the rest (lead 2026-12-04)
            unbatched = lambda x: {k: v for k, v in (x or {}).items() if k != "batch"}
            if e is not None and canon(unbatched(e)) != canon(unbatched(wf.get(r6))):
                r.problems.append(f"id map: amended entry {r6} differs from the proposal (name or proposal-only keys)")
        if canon(id_map.get("amendments")) != canon(want["amendments"]):
            r.problems.append("id map: `amendments` header differs from round6_bootstrap.AMENDMENTS")
    sha = text_sha256(experiments)
    if id_map.get("experiments_r6_sha256") != sha:
        r.problems.append(f"id map experiments_r6_sha256 {id_map.get('experiments_r6_sha256')!r} is not the sha256 of "
                          f"{EXPERIMENTS} ({sha}); the preregistration freeze reference does not match")
    if len(r.problems) == before:
        r.info.append(f"id map: {len(r6s)} R6 ids <-> {len(mgs)} MG ids ({NEW} frozen, {len(S['amended'])} amended), "
                      f"equal to the extend manifest and the amendment pairs; freeze reference sha256 {sha[:12]}")
    sys.path.insert(0, str(ROOT / "scripts"))
    import ledger  # noqa: E402  (note format only)
    return {f["mg"]: ledger.proposal_notes(f) for f in feats if isinstance(f.get("mg"), str) and f.get("r6")}


def audit_round6_records(records: list, plan: dict, notes: dict, label: str, r: Report, ref: dict | None = None) -> None:
    for f in records:
        fid = f.get("id")
        if ref is not None:
            m = ref.get(fid)
            for k in rmc.IDENTITY + ("notes",):
                if m is not None and canon(m.get(k)) != canon(f.get(k)):
                    r.problems.append(f"{fid} {k}: ledger value differs from manifest")
        elif canon(f.get("notes")) != canon(notes.get(fid)):
            r.problems.append(f"{fid} notes: {label} notes differ from the id map")
        p = plan.get(fid)
        if p is None or not p.get("dep"):
            continue
        for k, v in r4m.plan_identity(p).items():
            cur = f.get(k)
            if k == "predecessors":
                v, cur = sorted(v or []), sorted(cur or [])
            if canon(v) != canon(cur):
                r.problems.append(f"{fid} {k}: {label} value differs from plan")


def audit_manifest(manifest: dict, plan: dict, notes: dict, r: Report) -> list:
    for k, v in (("format", MANIFEST_FORMAT), ("historical_count", HIST), ("new_count", NEW),
                 ("cumulative_count", TOTAL)):
        if manifest.get(k) != v:
            r.problems.append(f"manifest {k}: {manifest.get(k)!r}, expected {v!r}")
    mf = manifest.get("features", [])
    rmc.check_ids([f.get("id") for f in mf], FIRST, TOTAL, "manifest", r)
    for f in mf:
        if f.get("state") != "pending" or f.get("evidence") or f.get("checks") or f.get("source_revision"):
            r.problems.append(f"{f.get('id')} manifest: state {f.get('state')!r} with evidence/checks, expected pending "
                              f"with none")
    audit_round6_records(mf, plan, notes, "manifest", r)
    return mf


def amend_notes(notes: dict, a: dict) -> dict:
    return {fid: list(notes.get(fid) or []) + [a["note"]] for fid in a["ids"]}


def audit_amend_manifest(manifest: dict, plan: dict, notes: dict, r: Report, a: dict) -> list:
    """One amendment manifest ledger-amend-<name>.json against the plan and the id map."""
    label = "amendment manifest" if a["base_count"] == TOTAL else f"amendment manifest {a['name']}"
    for k, v in (("format", AMEND_FORMAT), ("amendment", a["name"]), ("base_count", a["base_count"]),
                 ("new_count", len(a["ids"])), ("cumulative_count", a["base_count"] + len(a["ids"]))):
        if manifest.get(k) != v:
            r.problems.append(f"{label} {k}: {manifest.get(k)!r}, expected {v!r}")
    mf = manifest.get("features", [])
    if a["ids"]:
        rmc.check_ids([f.get("id") for f in mf], num(a["ids"][0]), num(a["ids"][-1]), label, r)
    for f in mf:
        if f.get("state") != "pending" or f.get("evidence") or f.get("checks") or f.get("source_revision"):
            r.problems.append(f"{f.get('id')} {label}: state {f.get('state')!r} with evidence/checks, "
                              "expected pending with none")
    audit_round6_records(mf, plan, amend_notes(notes, a), label, r)
    return mf


def audit_ledger(ledger: dict, mf: list, plan: dict, notes: dict, baseline: dict | None, r: Report,
                 amf: dict | None = None, S: dict | None = None) -> str:
    """`amf`: amendment name -> its manifest records."""
    S = S or scope(None, {})
    ams = S["amendments"]
    feats = ledger.get("features", [])
    ids = [f.get("id") for f in feats]
    block = ledger.get("round6")
    if not isinstance(ledger.get("round5"), dict):
        r.problems.append("round5: not declared; the Round 6 baseline is the Round 5 ledger (MG-001..MG-643)")
    if block is None:
        if rmc.check_ids(ids, 1, HIST, "ledger (pre-extend)", r):
            r.info.append(f"state: pre-extend ({HIST} records MG-001..MG-{HIST:03d}; MG-{FIRST}..MG-{TOTAL} planned, "
                          f"appended by the lead with `python scripts/ledger.py extend --round 6`, then "
                          f"{span(S['amended'])} with `amend-round6`)")
        return "pre-extend"
    if not isinstance(block, dict):
        r.problems.append("round6: block is not an object")
        return "extended"
    for k, v in BLOCK.items():
        if block.get(k) != v:
            r.problems.append(f"round6 {k}: {block.get(k)!r}, expected {v!r}")
    rev = str(block.get("baseline_revision") or "")
    if not re.fullmatch(r"[0-9a-f]{40}", rev):
        r.problems.append(f"round6 baseline_revision: {rev!r} is not a full commit id")
    amends = ledger.get("round6_amendments")
    present = [i for i in S["amended"] if i in ids]
    state = "amended" if (amends is not None or present) else "extended"
    done = []  # amendments appended to the ledger, in order
    if state == "amended":
        entries = amends if isinstance(amends, list) else []
        if not isinstance(amends, list) or not entries:
            r.problems.append(f"round6_amendments: {span(present)} present but no amendment is recorded "
                              f"(`ledger.py amend-round6`), got {str(amends)[:200]}")
        names = [x.get("name") if isinstance(x, dict) else None for x in entries]
        if names != [a["name"] for a in ams[:len(names)]]:
            r.problems.append(f"round6_amendments: expected the amendments {[a['name'] for a in ams]} in order "
                              f"(`ledger.py amend-round6`), got {str(amends)[:200]}")
        else:
            done = ams[:len(names)]
            for x, a in zip(entries, done):
                want = {"ids": span(a["ids"]), "count": len(a["ids"]), "base_count": a["base_count"],
                        "manifest": a["manifest"], "plan": ACTIVE, "id_map": ID_MAP}
                for k, v in want.items():
                    if x.get(k) != v:
                        r.problems.append(f"round6_amendments {a['name']} {k}: {x.get(k)!r}, expected {v!r}")
        last = TOTAL + sum(len(a["ids"]) for a in done)
        if rmc.check_ids(ids, 1, last, "ledger (round6 amended)", r):
            planned = [i for a in ams[len(done):] for i in a["ids"]]
            r.info.append(f"state: amended ({last} records MG-001..MG-{last:03d}; "
                          + ", ".join(f"amendment {a['name']} {span(a['ids'])}" for a in done) + ")"
                          + (f"; {span(planned)} planned, appended by the lead with `python scripts/ledger.py "
                             "amend-round6`" if planned else ""))
    elif rmc.check_ids(ids, 1, TOTAL, "ledger (round6 declared)", r):
        r.info.append(f"state: extended ({TOTAL} records MG-001..MG-{TOTAL:03d}; {span(S['amended'])} planned, "
                      "appended by the lead with `python scripts/ledger.py amend-round6`)")
    cur = {}
    for f in feats:
        cur.setdefault(f.get("id"), f)
    if baseline is None:
        r.problems.append("round6 baseline: the ledger at round6.baseline_revision is unavailable; prior records "
                          "cannot be compared")
    else:
        prior = baseline.get("features", [])[:HIST]
        digest = hashlib.sha256(canon(prior).encode("utf-8")).hexdigest()
        if digest != block.get("baseline_records_sha256"):
            r.problems.append(f"round6 baseline_records_sha256: does not match the first {HIST} records of the baseline "
                              f"ledger at {rev[:10]}")
        rmc.audit_historical(cur, baseline, r, count=HIST, rev=rev or "unknown", progress_id=None)
    before = len(r.problems)
    audit_round6_records([cur[i] for i in (mg(n) for n in range(FIRST, TOTAL + 1)) if i in cur], plan, notes,
                         "ledger", r, ref={f.get("id"): f for f in mf})
    for a in done:
        audit_round6_records([cur[i] for i in a["ids"] if i in cur], plan, amend_notes(notes, a), "ledger", r,
                             ref={f.get("id"): f for f in (amf or {}).get(a["name"]) or []})
    if len(r.problems) == before:
        n = NEW + sum(len(a["ids"]) for a in done)
        r.info.append(f"round6: {n} records match the manifest"
                      f"{'s' if state == 'amended' else ''} and the plan (identity fields and notes; progress "
                      "allowed)")
    return state


def path_texts(root: Path) -> dict:
    """The texts the path rules read (relative path -> text) and the files present under docs/lab/round6/ and the
    Round 6 engineering folder."""
    names = [ACTIVE] + sorted(p.relative_to(root).as_posix() for p in (root / ROUND6_DIR).rglob("*") if p.is_file())
    names += [n for n in RESEARCH_TEXTS if (root / n).is_file()]
    texts = {n: (root / n).read_text(encoding="utf-8", errors="replace") for n in names}
    files = {p.relative_to(root).as_posix() for d in (ROUND6_DIR, RESEARCH_DIR) if (root / d).is_dir()
             for p in (root / d).rglob("*") if p.is_file()}
    return {"texts": texts, "files": files}


def audit_paths(paths: dict, r: Report, S: dict | None = None) -> None:
    S = S or scope(None, {})
    before, refs = len(r.problems), 0
    for name, text in sorted(paths["texts"].items()):
        for m in RETIRED.finditer(text):
            if text[max(0, m.start() - 8):m.start()] != "retired ":
                line = text.count("\n", 0, m.start()) + 1
                r.problems.append(f"path: {name}:{line} names the retired path docs/round6/")
        for m in PLAN_REF.finditer(text):
            refs += 1
            if m.group(0) != ACTIVE:
                line = text.count("\n", 0, m.start()) + 1
                r.problems.append(f"path: {name}:{line} names the active plan as {m.group(0)!r}, expected {ACTIVE}")
        for m in MISPLACED.finditer(text):
            line = text.count("\n", 0, m.start()) + 1
            r.problems.append(f"path: {name}:{line} places an engineering output under research: {m.group(0)}")
    for out in ENGINEERING_OUTPUTS:
        hit = sorted(f for f in paths["files"] if f.startswith(f"{RESEARCH_DIR}/{out}"))
        if hit:
            r.problems.append(f"path: engineering output {hit[0]} is under {RESEARCH_DIR}/")
    for need in [ID_MAP, MANIFEST] + [a["manifest"] for a in S["amendments"]]:
        if need not in paths["files"]:
            r.problems.append(f"path: {need} missing")
    if len(r.problems) == before:
        r.info.append(f"paths: {len(paths['texts'])} texts, {refs} active-plan references, no retired path, "
                      f"engineering outputs under {ROUND6_DIR}/")


def amend_manifest_map(amend_manifest, S: dict) -> dict:
    """Amendment name -> manifest from a name -> manifest dict, one manifest (keyed by its `amendment`, else the first
    applied amendment), or a list in amendment order."""
    if amend_manifest is None:
        return {}
    if isinstance(amend_manifest, list):
        return {a["name"]: m for a, m in zip(S["amendments"], amend_manifest)}
    if "features" in amend_manifest or "format" in amend_manifest:
        name = amend_manifest.get("amendment") or (S["amendments"][0]["name"] if S["amendments"] else None)
        return {name: amend_manifest}
    return dict(amend_manifest)


def audit(ledger: dict, manifest: dict, id_map: dict, proposal: dict, experiments: bytes, plans: list,
          round6_plan: str, archive: bytes, source: bytes, baseline: dict | None = None,
          paths: dict | None = None, amend_manifest=None) -> Report:
    """`amend_manifest`: the amendment manifests (one dict, a name -> manifest dict, or a list in amendment order)."""
    r = Report()
    S = scope(id_map, proposal)
    audit_archive(archive, source, r)
    plan = audit_plans(plans, round6_plan, proposal, r, id_map, S)
    notes = audit_id_map(id_map, proposal, experiments, r, manifest, S)
    mf = audit_manifest(manifest, plan, notes, r)
    given = amend_manifest_map(amend_manifest, S)
    amf = {}
    for a in S["amendments"]:
        if given.get(a["name"]) is None:
            r.problems.append(f"amendment manifest {a['manifest']} not given")
        else:
            amf[a["name"]] = audit_amend_manifest(given[a["name"]], plan, notes, r, a)
    r.state = audit_ledger(ledger, mf, plan, notes, baseline, r, amf, S)
    if paths is not None:
        audit_paths(paths, r, S)
    return r


def run_validators() -> list:
    out = []
    for name, cmd in (("ledger validate", ["scripts/ledger.py", "validate"]),
                      ("round5 migration", ["scripts/round5_migration_check.py", "check", "--no-validators"])):
        p = subprocess.run([sys.executable, "-I", *cmd], cwd=ROOT, capture_output=True, text=True)
        out.append((name, p.returncode, (p.stdout + p.stderr).strip()))
    return out


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("check")
    c.add_argument("--ledger", default=str(ROOT / ".autonomy" / "ledger.json"))
    c.add_argument("--manifest", default=str(ROOT / MANIFEST))
    c.add_argument("--amend-manifest", action="append", default=None,
                   help="amendment manifest, once per applied amendment in order (default: ledger-amend-<name>.json)")
    c.add_argument("--id-map", default=str(ROOT / ID_MAP))
    c.add_argument("--proposal", default=str(ROOT / PROPOSAL))
    c.add_argument("--experiments", default=str(ROOT / EXPERIMENTS))
    c.add_argument("--plans", nargs=6, default=[str(ROOT / p) for _, p in DEFAULT_PLANS],
                   metavar=("R1", "R2", "R3", "R4", "R5", "ACTIVE"))
    c.add_argument("--round6-plan", default=str(ROOT / ROUND6_PLAN))
    c.add_argument("--round5-source", default=None, help="file holding the Round 5 plan (default: git blob)")
    c.add_argument("--round5-source-rev", default=ROUND5_SOURCE_REV)
    c.add_argument("--baseline-ledger", default=None)
    c.add_argument("--no-validators", action="store_true")
    a = ap.parse_args(argv)
    t0 = time.monotonic()
    try:
        ledger = rmc.read_json(Path(a.ledger))
        manifest = rmc.read_json(Path(a.manifest))
        id_map = rmc.read_json(Path(a.id_map))
        proposal = rmc.read_json(Path(a.proposal))
        names = [x["name"] for x in scope(id_map, proposal)["amendments"]]
        mpaths = a.amend_manifest or [str(ROOT / ROUND6_DIR / f"ledger-amend-{n}.json") for n in names]
        amend_manifest = [rmc.read_json(Path(m)) for m in mpaths]
        experiments = read_bytes(Path(a.experiments))
        plans = [(doc, read_bytes(Path(p)).decode("utf-8")) for (doc, _), p in zip(DEFAULT_PLANS, a.plans)]
        round6_plan = read_bytes(Path(a.round6_plan)).decode("utf-8")
        archive = read_bytes(Path(a.plans[4]))
        source = read_bytes(Path(a.round5_source)) if a.round5_source else git_bytes(a.round5_source_rev,
                                                                                      "autocreator.md")
        baseline = None
        if isinstance(ledger.get("round6"), dict):
            if a.baseline_ledger:
                baseline = rmc.read_json(Path(a.baseline_ledger))
            else:
                rev = str(ledger["round6"].get("baseline_revision") or "")
                baseline = json.loads(git_bytes(rev, ".autonomy/ledger.json").decode("utf-8"))
        paths = path_texts(ROOT)
    except (InputError, UnicodeDecodeError, ValueError, OSError) as e:
        print(f"FAIL: {e}")
        print("round6 migration: FAILED (1 problem)")
        return 2
    r = audit(ledger, manifest, id_map, proposal, experiments, plans, round6_plan, archive, source, baseline, paths,
              amend_manifest)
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
        print(f"round6 migration: FAILED ({n} problem{'s' if n != 1 else ''})")
        return 1
    print(f"round6 migration: OK ({r.state}) ({time.monotonic() - t0:.1f}s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
