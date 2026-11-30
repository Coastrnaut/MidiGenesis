#!/usr/bin/env python3
"""MidiGenesis execution ledger tool (MG-006). Standard library only.

Commands:
  init                      build ledger from archived rounds 1 and 2 and active autocreator.md (all features pending; never overwrite)
  validate                  enforce ledger invariants; exit 1 on any violation
  record ID MANIFEST [--tests REGEX]   attach a gate-run manifest as checks/evidence for a feature
  set ID STATE [--blocker TEXT] [--next TEXT] [--divergence TEXT]
  current ID                set the active feature
  real ID STATE [--note TEXT]          set optional external real-validation sub-gate state
  summary                   print state counts

Invariants checked by `validate`:
  * exactly the ordered IDs from the archived and active AutoCreator plans, no duplicates, valid states
  * predecessor rule: a feature may be `pass` only if its predecessor is `pass`, unless an explicit
    `divergence` note records why it is independent of a blocked/failed predecessor
  * fake-pass rule: `pass` requires >=1 check, every check exit_code == 0, every log present with
    matching SHA-256, and at least one check of kind native-windows (mock-only cannot pass)
  * stale-source rule: a passing feature's source_revision must exist and be an ancestor of HEAD
  * real-validation sub-gates may be pending/blocked/pass; pass needs evidence of a non-mock kind
  * `blocked`/`failed` require a blocker text
  * MG-146 (all features): predecessors are known, earlier and equal to the plan; a blocked real-validation
    sub-gate names the owner action
  * MG-146 (round-2 passes, MG-137+): every check is a step of a recorded, existing manifest with the same run id,
    command, exit code, log and hash; the manifest's source_revision equals the feature's and its tree was clean;
    spec.md/plan.md unchanged after the gated revision (stale evidence); spec/plan/tasks/requirements checklist
    present, no unchecked task or checklist item, no open [NEEDS CLARIFICATION] marker
  owner-review [--write|--check]   MG-146 report of blocked features, owner sub-gates and autonomous decisions
"""
from __future__ import annotations

import argparse
import datetime as dt
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
import os
LEDGER = Path(os.environ.get("MG_LEDGER_PATH", ROOT / ".autonomy" / "ledger.json"))
SPEC = ROOT / "autocreator.md"
LEGACY_SPEC = ROOT / "docs" / "archive" / "autocreator-round1.md"
ROUND2_SPEC = ROOT / "docs" / "archive" / "autocreator-round2.md"
STATES = {"pending", "in_progress", "pass", "blocked", "failed"}
REAL_STATES = {"not_applicable", "pending", "blocked", "pass"}
NON_MOCK_KINDS = {"native-windows", "real-model", "real-audio-device", "daw", "human-listening", "clean-vm", "real-integration", "real-desktop", "real-performance", "real-recovery", "real-midi-device"}
# Features whose scope includes optional external real validation tracked separately (AutoCreator §5).
REAL_GATES = {
    "MG-063": "real local Qwen run", "MG-070": "real Text2midi inference", "MG-071": "real MIDI-LLM inference",
    "MG-072": "real MIDI-GPT inference", "MG-073": "real anticipatory model inference",
    "MG-074": "real Magenta audio preview", "MG-075": "installed native backend benchmark",
    "MG-092": "real rendered audio comparison", "MG-093": "human blind listening",
    "MG-098": "approved SoundFont + FluidSynth", "MG-099": "real audio device smoke",
    "MG-104": "observed DAW imports", "MG-119": "manual accessibility review",
    "MG-123": "clean Windows VM launch", "MG-127": "human listening review",
    "MG-128": "real model hybrid run", "MG-129": "real overnight campaign",
    "MG-130": "real VisualCore/projectM integration", "MG-135": "clean machine install",
    "MG-142": "real CI and MusicXML validation",
    "MG-181": "real Claude and local Qwen run",
    "MG-201": "real Claude MCP client session",
    "MG-285": "human blind listening",
    "MG-286": "real model and human comparison",
    "MG-287": "human metric validation",
    "MG-294": "real speaker and approved instrument validation",
    "MG-295": "actual DAW import",
    "MG-296": "real VisualCore/projectM integration",
    "MG-298": "real authorized Claude smoke",
    "MG-299": "clean Windows VM",
    "MG-302": "native actual GUI screenshot inventory",
    "MG-314": "native measured task baseline",
    "MG-351": "optional actual hardware power-cut validation; simulated tests separate",
    "MG-375": "approved real Claude/Qwen full-song run",
    "MG-429": "native GPU and remote desktop evidence",
    "MG-431": "native visual/interaction smoke",
    "MG-496": "approved real Claude/Qwen smoke if needed",
    "MG-521": "actual MIDI input device",
    "MG-523": "actual MIDI output device",
    "MG-526": "actual speaker/DAW validation as available",
    "MG-540": "owner Narrator walkthrough",
    "MG-541": "owner accessibility walkthrough",
    "MG-567": "clean machine transfer if available",
    "MG-569": "owner feedback/listening, optional",
    "MG-571": "owner release approvals and real validation",
    "MG-579": "clean Windows VM and distribution rights",
}


def now() -> str:
    return dt.datetime.now(dt.timezone.utc).replace(microsecond=0).isoformat()


_GIT_CACHE: dict | None = None  # filled by _prefetch_git for the duration of one validate() run (HEAD is fixed then)


def _git_run(args: tuple) -> tuple[int, str]:
    p = subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True)
    return p.returncode, p.stdout.strip()


def git(*args: str) -> tuple[int, str]:
    if _GIT_CACHE is not None and args in _GIT_CACHE:
        return _GIT_CACHE[args]
    return _git_run(args)


def _prefetch_git(d: dict, head: str) -> None:
    """Run the read-only git queries validate() will ask, concurrently and once per distinct query.
    Results are identical to sequential calls; only the wall time changes."""
    global _GIT_CACHE
    from concurrent.futures import ThreadPoolExecutor
    keys = set()
    for f in d["features"]:
        rev = f.get("source_revision")
        if not rev or f.get("state") != "pass" or int(f["id"][3:]) < ROUND2_FIRST:
            continue
        keys.add(("cat-file", "-e", f"{rev}^{{commit}}"))
        keys.add(("merge-base", "--is-ancestor", rev, head))
        sp = f.get("spec_path") or ""
        if sp and not Path(sp).is_absolute():
            keys.add(("diff", "--name-only", rev, "HEAD", "--", f"{sp}/spec.md", f"{sp}/plan.md"))
    keys = sorted(keys)
    with ThreadPoolExecutor(max_workers=min(4, len(keys) or 1)) as ex:
        _GIT_CACHE = dict(zip(keys, ex.map(_git_run, keys)))


def load() -> dict:
    return json.loads(LEDGER.read_text(encoding="utf-8"))


def save(d: dict) -> None:
    d["updated_utc"] = now()
    tmp = LEDGER.with_suffix(".json.tmp")
    tmp.write_text(json.dumps(d, indent=2) + "\n", encoding="utf-8")
    tmp.replace(LEDGER)


def parse_spec() -> list[dict]:
    text = "\n".join(p.read_text(encoding="utf-8") for p in (LEGACY_SPEC, ROUND2_SPEC, SPEC))
    phase = None
    feats = []
    for line in text.splitlines():
        m = re.match(r"^### Phase — (.+)$", line)
        if m:
            phase = m.group(1).strip()
            continue
        m = re.match(r"^#### (MG-\d{3}) — (.+)$", line)
        if m:
            feats.append({"id": m.group(1), "name": m.group(2).strip(), "phase": phase})
            continue
        m = re.match(r"^\*\*Dependency:\*\* ([^.]+)\. \*\*Spec slug:\*\* ([a-z0-9-]+)\. \*\*Scope:\*\* (.+?) \*\*Acceptance:\*\* (.+)$", line)
        if m and feats:
            dep = m.group(1).strip()
            feats[-1].update(predecessors=[] if dep == "none" else [d.strip() for d in dep.split(",")],
                             slug=m.group(2), scope=m.group(3).strip(), acceptance=m.group(4).strip())
    return feats


def cmd_init(_a) -> int:
    if LEDGER.exists():
        print("ledger exists; refusing to overwrite", file=sys.stderr)
        return 1
    feats = []
    for i, f in enumerate(parse_spec(), start=1):
        feats.append({
            "id": f["id"], "name": f["name"], "phase": f["phase"], "predecessors": f.get("predecessors", []),
            "slug": f.get("slug"), "spec_path": f"specs/{i:03d}-{f.get('slug')}",
            "scope": f.get("scope"), "acceptance": f.get("acceptance"),
            "state": "pending", "attempts": 0, "source_revision": None, "started_utc": None, "updated_utc": None,
            "checks": [], "evidence": [], "blocker": None, "divergence": None, "notes": [],
            "real_validation": {"state": "pending", "scope": REAL_GATES[f["id"]], "evidence": [], "note": None}
            if f["id"] in REAL_GATES else {"state": "not_applicable"},
            "next_action": "run Spec Kit workflow and implement",
        })
    LEDGER.parent.mkdir(parents=True, exist_ok=True)
    save({"schema": "midigenesis.ledger", "version": 1, "spec": "autocreator.md", "created_utc": now(),
          "current": "MG-001", "features": feats})
    print(f"initialized {len(feats)} features")
    return 0


def find(d: dict, fid: str) -> dict:
    for f in d["features"]:
        if f["id"] == fid:
            return f
    raise SystemExit(f"unknown feature {fid}")


def validate(d: dict) -> list[str]:
    errs = []
    ids = [f["id"] for f in d["features"]]
    expected = [f["id"] for f in parse_spec()]
    if expected != [f"MG-{i:03d}" for i in range(1, len(expected) + 1)] or len(expected) < 581:
        errs.append("plan IDs must be unique and contiguous from MG-001")
    if ids != expected:
        errs.append(f"feature IDs must be exactly {expected[0]}..{expected[-1]} in order" if expected else "feature IDs missing from plan")
    by = {f["id"]: f for f in d["features"]}
    rc, head = git("rev-parse", "HEAD")
    global _GIT_CACHE
    if rc == 0:
        _prefetch_git(d, head)
    try:
        return _validate_body(d, errs, by, rc, head)
    finally:
        _GIT_CACHE = None


def _validate_body(d: dict, errs: list, by: dict, rc: int, head: str) -> list[str]:
    for f in d["features"]:
        fid, st = f["id"], f["state"]
        if st not in STATES:
            errs.append(f"{fid}: invalid state {st}")
            continue
        if st in ("blocked", "failed") and not f.get("blocker"):
            errs.append(f"{fid}: {st} requires blocker text")
        rv = f.get("real_validation", {})
        if rv.get("state") not in REAL_STATES:
            errs.append(f"{fid}: invalid real_validation state")
        if rv.get("state") == "pass" and not any(e.get("kind") in NON_MOCK_KINDS - {"native-windows"} for e in rv.get("evidence", [])):
            errs.append(f"{fid}: real_validation pass requires real (non-mock, non-build) evidence")
        if st != "pass":
            continue
        for p in f["predecessors"]:
            if by.get(p, {}).get("state") != "pass" and not f.get("divergence"):
                errs.append(f"{fid}: pass with predecessor {p} not passed (skipped dependency) and no divergence note")
        checks = f.get("checks", [])
        if not checks:
            errs.append(f"{fid}: pass without checks (fake pass)")
        if not any(c.get("kind") == "native-windows" for c in checks):
            errs.append(f"{fid}: pass without native-windows evidence (mock-only cannot pass)")
        for c in checks:
            if c.get("exit_code") != 0:
                errs.append(f"{fid}: check '{c.get('name')}' exit_code {c.get('exit_code')}")
            log = ROOT / c.get("log", "")
            if not log.is_file():
                errs.append(f"{fid}: missing evidence log {c.get('log')}")
            elif hashlib.sha256(log.read_bytes()).hexdigest() != c.get("log_sha256"):
                errs.append(f"{fid}: evidence hash mismatch for {c.get('log')}")
        rev = f.get("source_revision")
        if not rev:
            errs.append(f"{fid}: pass without source_revision")
        elif rc == 0:
            if int(fid[3:]) < ROUND2_FIRST:
                pass  # round-1 records are frozen; baseline_check.py verifies them against the frozen digest
            elif git("cat-file", "-e", f"{rev}^{{commit}}")[0] != 0:
                errs.append(f"{fid}: source_revision {rev} does not exist")
            elif git("merge-base", "--is-ancestor", rev, head)[0] != 0:
                errs.append(f"{fid}: source_revision {rev} is not an ancestor of HEAD (stale source)")
    if d.get("current") not in by:
        errs.append("current feature invalid")
    errs.extend(dependency_rules(d, {f["id"]: f for f in parse_spec()}))
    for f in d["features"]:
        rv = f.get("real_validation", {})
        if rv.get("state") == "blocked" and not str(rv.get("note") or "").strip():
            errs.append(f"{f['id']}: real_validation blocked without a note naming the owner action")
        if f["state"] == "pass" and int(f["id"][3:]) >= ROUND2_FIRST:
            errs.extend(round2_rules(f, rc == 0))
    return errs


# --- MG-146 round-2 gate audit -------------------------------------------------------------------------
ROUND2_FIRST = 137
SPEC_DOCS = ("spec.md", "plan.md", "tasks.md", "checklists/requirements.md")


def rpath(p: str) -> Path:
    q = Path(p)
    return q if q.is_absolute() else ROOT / q


def dependency_rules(d: dict, plan: dict) -> list[str]:
    errs, order = [], {f["id"]: i for i, f in enumerate(d["features"])}
    for f in d["features"]:
        fid, preds = f["id"], f.get("predecessors", [])
        for p in preds:
            if p not in order:
                errs.append(f"{fid}: predecessor {p} unknown")
            elif order[p] >= order[fid]:
                errs.append(f"{fid}: predecessor {p} is not earlier in the plan")
        if fid in plan and sorted(preds) != sorted(plan[fid].get("predecessors", [])):
            errs.append(f"{fid}: predecessors {preds} differ from plan {plan[fid].get('predecessors', [])}")
    return errs


def round2_rules(f: dict, have_git: bool) -> list[str]:
    fid, errs = f["id"], []
    # fabricated pass: every check must be a step of a recorded, existing, clean manifest at the same revision
    steps = {}
    for e in f.get("evidence", []):
        mp = rpath(e)
        if not mp.is_file():
            errs.append(f"{fid}: evidence manifest {e} missing")
            continue
        try:
            m = json.loads(mp.read_text(encoding="utf-8-sig"))
        except ValueError:
            errs.append(f"{fid}: evidence manifest {e} unreadable")
            continue
        if m.get("source_revision") != f.get("source_revision"):
            errs.append(f"{fid}: manifest {e} source_revision differs from the feature's")
        if m.get("worktree_dirty"):
            errs.append(f"{fid}: manifest {e} recorded a dirty worktree")
        for s in m.get("steps", []):
            steps[(m.get("run_id"), s.get("name"))] = s
    for c in f.get("checks", []):
        s = steps.get((c.get("run_id"), c.get("name")))
        if not s or any(s.get(k) != c.get(k) for k in ("command", "exit_code", "log", "log_sha256")):
            errs.append(f"{fid}: check '{c.get('name')}' run {c.get('run_id')} not found in any recorded manifest (fabricated pass)")
    # spec completeness
    sp = rpath(f.get("spec_path") or "")
    for doc in SPEC_DOCS:
        if not (sp / doc).is_file():
            errs.append(f"{fid}: spec directory lacks {doc}")
    docs = [sp / "tasks.md", *sorted((sp / "checklists").glob("*.md"))] if sp.is_dir() else []
    for md in docs:
        if md.is_file() and re.search(r"^\s*[-*] \[ \]", md.read_text(encoding="utf-8", errors="replace"), re.M):
            errs.append(f"{fid}: unchecked item in {md.name}")
    spec = sp / "spec.md"
    if spec.is_file() and "[NEEDS CLARIFICATION" in spec.read_text(encoding="utf-8", errors="replace"):
        errs.append(f"{fid}: open [NEEDS CLARIFICATION] marker in spec.md")
    # stale evidence: the promise (spec/plan) changed after the gated revision
    rev = f.get("source_revision")
    if have_git and rev and not Path(f.get("spec_path") or "").is_absolute():
        # content comparison (not commit listing): merges that only bring the same text in again are not drift
        rc, out = git("diff", "--name-only", rev, "HEAD", "--", f"{f['spec_path']}/spec.md", f"{f['spec_path']}/plan.md")
        if rc == 0 and out:
            errs.append(f"{fid}: stale evidence: spec/plan changed after gated revision {rev[:10]} ({', '.join(out.split())})")
    return errs


OWNER_REVIEW = ROOT / "docs" / "round2-owner-review.md"
DECISION_RE = re.compile(r"not owner approval|lead session|autonomous|owner|blocked on", re.I)


def render_owner_review(d: dict) -> str:
    feats = d["features"]
    L = ["# Cumulative owner review (Rounds 1–3)", "",
         "Generated from `.autonomy/ledger.json` by `python scripts/ledger.py owner-review --write` (MG-146).",
         "Do not edit by hand; CTest `governance.owner_review` fails when this file is stale.", "",
         "## Blocked features", "", "| Feature | Name | Blocker |", "|---|---|---|"]
    blocked = [f for f in feats if f["state"] in ("blocked", "failed")]
    L += [f"| {f['id']} | {f['name']} | {str(f.get('blocker') or '').replace('|', '/')} |" for f in blocked] or ["| none | | |"]
    L += ["", "## Real-validation sub-gates awaiting the owner", "",
          "| Feature | Scope | State | Owner action / note |", "|---|---|---|---|"]
    rows = [f for f in feats if f.get("real_validation", {}).get("state") in ("pending", "blocked")]
    for f in rows:
        rv = f["real_validation"]
        L.append(f"| {f['id']} | {rv.get('scope', '')} | {rv['state']} | {str(rv.get('note') or 'not started').replace('|', '/')} |")
    if not rows:
        L.append("| none | | | |")
    L += ["", "## Autonomous decisions recorded in the ledger", "",
          "Divergence notes and notes that record autonomous or lead-session decisions. The owner may revisit any of them.", ""]
    n = 0
    for f in feats:
        if int(f["id"][3:]) < ROUND2_FIRST:
            continue
        items = ([f"divergence: {f['divergence']}"] if f.get("divergence") else []) + \
                [f"note: {x}" for x in f.get("notes", []) if DECISION_RE.search(str(x))]
        for it in items:
            L.append(f"- {f['id']} ({f['name']}): {it}")
            n += 1
    if not n:
        L.append("- none")
    L += ["", f"Totals: {len(blocked)} blocked feature(s), {len(rows)} real-validation sub-gate(s) awaiting the owner, {n} recorded decision(s).", ""]
    return "\n".join(L)


def cmd_owner_review(a) -> int:
    text = render_owner_review(load())
    if a.write:
        OWNER_REVIEW.write_text(text, encoding="utf-8", newline="\n")
        print(f"wrote {OWNER_REVIEW.relative_to(ROOT).as_posix()}")
        return 0
    if a.check:
        cur = OWNER_REVIEW.read_text(encoding="utf-8").replace("\r\n", "\n") if OWNER_REVIEW.is_file() else None
        if cur != text:
            print(f"STALE {OWNER_REVIEW.relative_to(ROOT).as_posix()} differs from the ledger; run owner-review --write")
            return 1
        print("owner review up to date")
        return 0
    print(text)
    return 0


def cmd_validate(_a) -> int:
    errs = validate(load())
    for e in errs:
        print("ERROR", e)
    print("ledger valid" if not errs else f"{len(errs)} violation(s)")
    return 1 if errs else 0


def cmd_record(a) -> int:
    d = load()
    f = find(d, a.id)
    m = json.loads(Path(a.manifest).read_text(encoding="utf-8-sig"))
    if a.replace:
        f["checks"], f["evidence"] = [], []
    f["source_revision"] = m["source_revision"]
    for s in m["steps"]:
        f["checks"] = [c for c in f["checks"] if not (c["name"] == s["name"] and c.get("run_id") == m["run_id"])]
        f["checks"].append({"name": s["name"], "command": s["command"], "exit_code": s["exit_code"], "log": s["log"],
                            "log_sha256": s["log_sha256"], "kind": m.get("kind", "native-windows"), "run_id": m["run_id"],
                            "tests": a.tests})
    rel = str(Path(a.manifest).resolve().relative_to(ROOT)).replace("\\", "/")
    if rel not in f["evidence"]:
        f["evidence"].append(rel)
    f["attempts"] = f.get("attempts", 0) + 1
    f["updated_utc"] = now()
    save(d)
    print(f"recorded {len(m['steps'])} checks for {a.id}")
    return 0


def cmd_set(a) -> int:
    d = load()
    f = find(d, a.id)
    if a.state not in STATES:
        raise SystemExit(f"invalid state {a.state}")
    old = f["state"]
    f["state"] = a.state
    if a.blocker is not None:
        f["blocker"] = a.blocker
    if a.next is not None:
        f["next_action"] = a.next
    if a.divergence is not None:
        f["divergence"] = a.divergence
    if a.note:
        f.setdefault("notes", []).append(a.note)
    if a.state == "in_progress" and not f.get("started_utc"):
        f["started_utc"] = now()
    f["updated_utc"] = now()
    errs = [e for e in validate(d) if e.startswith(a.id + ":")]
    if errs:
        f["state"] = old
        for e in errs:
            print("REFUSED", e)
        return 1
    save(d)
    print(f"{a.id}: {old} -> {a.state}")
    return 0


def cmd_current(a) -> int:
    d = load()
    find(d, a.id)
    d["current"] = a.id
    save(d)
    return 0


def cmd_real(a) -> int:
    d = load()
    f = find(d, a.id)
    if f["real_validation"].get("state") == "not_applicable":
        raise SystemExit(f"{a.id} has no real-validation sub-gate")
    f["real_validation"]["state"] = a.state
    if a.note:
        f["real_validation"]["note"] = a.note
    if a.evidence:
        ev = Path(a.evidence)
        rel = str(ev.resolve().relative_to(ROOT)).replace("\\", "/")
        f["real_validation"]["evidence"].append({"kind": a.kind, "path": rel, "sha256": hashlib.sha256(ev.read_bytes()).hexdigest()})
    errs = [e for e in validate(d) if e.startswith(a.id + ":")]
    if errs:
        print("\n".join("REFUSED " + e for e in errs))
        return 1
    save(d)
    return 0


def cmd_summary(_a) -> int:
    d = load()
    counts: dict[str, int] = {}
    for f in d["features"]:
        counts[f["state"]] = counts.get(f["state"], 0) + 1
    real: dict[str, int] = {}
    for f in d["features"]:
        s = f["real_validation"]["state"]
        real[s] = real.get(s, 0) + 1
    print("current:", d["current"])
    print("states:", json.dumps(counts, sort_keys=True))
    print("real-validation:", json.dumps(real, sort_keys=True))
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("init").set_defaults(fn=cmd_init)
    sub.add_parser("validate").set_defaults(fn=cmd_validate)
    sub.add_parser("summary").set_defaults(fn=cmd_summary)
    p = sub.add_parser("record"); p.add_argument("id"); p.add_argument("manifest"); p.add_argument("--tests", default=None)
    p.add_argument("--replace", action="store_true", help="drop previously recorded checks/evidence"); p.set_defaults(fn=cmd_record)
    p = sub.add_parser("set"); p.add_argument("id"); p.add_argument("state"); p.add_argument("--blocker"); p.add_argument("--next")
    p.add_argument("--divergence"); p.add_argument("--note"); p.set_defaults(fn=cmd_set)
    p = sub.add_parser("current"); p.add_argument("id"); p.set_defaults(fn=cmd_current)
    p = sub.add_parser("real"); p.add_argument("id"); p.add_argument("state"); p.add_argument("--note")
    p.add_argument("--evidence"); p.add_argument("--kind", default="real-audio-device"); p.set_defaults(fn=cmd_real)
    p = sub.add_parser("owner-review", help="MG-146 owner-review report (print, --write or --check)")
    g = p.add_mutually_exclusive_group(); g.add_argument("--write", action="store_true"); g.add_argument("--check", action="store_true")
    p.set_defaults(fn=cmd_owner_review)
    a = ap.parse_args()
    return a.fn(a)


if __name__ == "__main__":
    sys.exit(main())
