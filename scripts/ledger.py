#!/usr/bin/env python3
"""MidiGenesis execution ledger tool (MG-006). Standard library only.

Commands:
  init                      build ledger from the archived rounds and active autocreator.md (all features pending; never overwrite)
  extend --round 4 [--dry-run] [--baseline-rev REV] [--manifest P] [--write-manifest|--check-manifest]
                            MG-582: append the Round 4 plan entries (MG-582..MG-610) as pending records after the 581
                            existing ones, checked against the provenance manifest docs/lab/engineering/rounds/round4/ledger-append.json, and
                            declare `round4`; never alters an existing record, refuses a second run (lead only)
  extend --round 5 [same options]
                            MG-612: append the Round 5 plan entries (MG-612..MG-643) after the 611 records
                            MG-001..MG-611 (Round 4 owner amendment included), checked against
                            docs/lab/engineering/rounds/round5/ledger-append.json, and declare `round5` (requires `round4`; lead only)
  extend --round 6 [same options]
                            MG-644: append the Round 6 plan entries (MG-644..MG-827) after the 643 records, checked
                            against docs/lab/engineering/rounds/round6/ledger-append.json, each with its R6 id and the
                            proposal-only keys of docs/lab/engineering/rounds/round6/id-map.json as notes, and declare
                            `round6` (requires `round5`; lead only)
  amend-round4 ID [--dry-run] MG-611: append one owner-amendment plan entry (ROUND4_AMENDMENTS, e.g. MG-611 from the
                            owner's chat request of 2026-12-02) as a pending record after the Round 4 records; the
                            manifest, the round4 block and every existing record stay unchanged (lead only);
                            refused once the ledger declares `round5` (MG-612: the amendment list is frozen)
  amend-round6 [--amendment NAME] [--dry-run] [--id-map P] [--manifest P] [--write-manifest|--check-manifest]
                            Round 6 amendments (features added after the extend, MG ids after MG-827, never renumbered):
                            append the next amendment of the id map docs/lab/engineering/rounds/round6/id-map.json
                            (its `amendments` header, in order: rp178 MG-828..MG-835 from research handoff RP-178, then
                            cpptools, ...; written by `round6_bootstrap.py amend-apply`) as pending records from the
                            active plan, each with its R6 id, the id-map proposal notes and the amendment note, checked
                            against docs/lab/engineering/rounds/round6/ledger-amend-<name>.json, and record it in
                            `round6_amendments`; the extend manifest, the round blocks and every existing record stay
                            unchanged. --amendment NAME (default: the first one the ledger lacks) is refused when an
                            earlier amendment is missing, when it is already applied, before `round6` or once a later
                            round is declared (lead only). --check-manifest without NAME checks every amendment manifest
  validate                 enforce ledger invariants; exit 1 on any violation
  record ID MANIFEST [--tests REGEX]   attach a gate-run manifest as checks/evidence for a feature
  set ID STATE [--blocker TEXT] [--next TEXT] [--divergence TEXT] [--reopen-owner REASON]
                            a feature that is `pass` is never moved to another state (no reopen: use a new MG ID or
                            the next round) unless the owner override --reopen-owner gives a reason (recorded as a note)
  wording ID --note TEXT    accept a spec.md/plan.md edit made after the gated revision as wording: refused unless the
                            FR-/SC- id set of spec.md equals the gated revision's; stores the note with the git blob
                            hashes of the current spec.md/plan.md (any later edit needs a new note)
  lint [--before FILE | --base REV] [--from N] [--no-frozen]
                            MG-652: compare the ledger with an earlier one (file, or REV:ledger/ledger.json, default
                            HEAD) and report REOPEN-NO-REASON (pass -> other state without a new notes entry),
                            ATTEMPT-NO-GATE (attempts rose without a new check run_id), NO-START (feature numbered N=644+
                            leaving pending in the change without started_utc or {spec_path}/started.json) and the frozen-spec findings of
                            scripts/premerge_check.py (FROZEN-DRIFT, AMENDMENT-UNREFERENCED, NO-REVISION); exit 0/1/2
  current ID                set the active feature
  real ID STATE [--note TEXT]          set optional external real-validation sub-gate state
  summary                   print state counts

Invariants checked by `validate`:
  * exactly the ordered IDs from the archived and active AutoCreator plans, no duplicates, valid states; the ledger
    holds the plan's first N IDs where N is the cumulative count its newest round block declares (MG-582: planned
    entries beyond N are "planned, not appended" until the lead runs `extend`)
  * predecessor rule: a feature may be `pass` only if its predecessor is `pass`, unless an explicit
    `divergence` note records why it is independent of a blocked/failed predecessor
  * fake-pass rule: `pass` requires >=1 check, every check exit_code == 0, every log recorded with
    its SHA-256 (verified when the file is present locally under out/evidence/; absent is reported as info), and at least one check of kind native-windows (mock-only cannot pass)
  * stale-source rule: a passing feature's source_revision must exist and be an ancestor of HEAD
  * real-validation sub-gates may be pending/blocked/pass; pass needs evidence of a non-mock kind
  * `blocked`/`failed` require a blocker text
  * MG-146 (all features): predecessors are known, earlier and equal to the plan; a blocked real-validation
    sub-gate names the owner action
  * MG-146 (round-2 passes, MG-137+): every check is a step of a recorded manifest (when present locally) with the same run id,
    command, exit code, log and hash; the manifest's source_revision equals the feature's and its tree was clean;
    spec.md/plan.md unchanged after the gated revision (stale evidence), except a wording change: same FR-/SC- id set
    and a wording note whose blob hashes equal the current files; spec/plan/tasks/requirements checklist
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
# Layout (lead chore 2026-12-05): the tracked ledger state is ledger/; gate evidence is local only under out/evidence/
# (gitignored). Records made before the move name .autonomy/evidence/<rest>, which resolves to out/evidence/<rest>.
LEDGER_REL = "ledger/ledger.json"
LEGACY_LEDGER_REL = ".autonomy/ledger.json"  # only for `git show REV:` of revisions before the move
EVIDENCE_REL = "out/evidence"
LEGACY_EVIDENCE_PREFIX = ".autonomy/evidence/"
LEDGER = Path(os.environ.get("MG_LEDGER_PATH", ROOT / "ledger" / "ledger.json"))
# MG_PLAN_PATH (like MG_LEDGER_PATH) points the active plan at a temporary copy, e.g. the Round 6 bootstrap dry run
# (scripts/round6_bootstrap.py); unset in every normal run.
SPEC = Path(os.environ.get("MG_PLAN_PATH", ROOT / "docs" / "lab" / "engineering" / "autocreator.md"))  # moved from the repository root (docs cleanup 2026-12-03)
LEGACY_SPEC = ROOT / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round1.md"
ROUND2_SPEC = ROOT / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round2.md"
ROUND3_SPEC = ROOT / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round3.md"  # MG-582: Round 3 plan archived at Round 4 start
ROUND4_SPEC = ROOT / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round4.md"  # MG-612: Round 4 plan archived at Round 5 start
ROUND5_SPEC = ROOT / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round5.md"  # MG-644: Round 5 plan archived at Round 6 start
REPO_LEDGER = ROOT / "ledger" / "ledger.json"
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
    # Round 4 (MG-582 defaults, reversible by the lead before the extend; manifest and constant change together)
    "MG-607": "approved real Claude and local Qwen connect run within the owner spend cap",
    "MG-608": "owner Narrator checks",
    "MG-609": "owner visual review of native screenshots",
    # Round 5 (MG-612 default, reversible by the lead before the extend; manifest and constant change together)
    "MG-642": "approved real Claude and local Qwen song and album production run within a new owner spend cap",
}


def now() -> str:
    return dt.datetime.now(dt.timezone.utc).replace(microsecond=0).isoformat()


_GIT_CACHE: dict | None = None  # filled by _prefetch_git for the duration of one validate() run (HEAD is fixed then)
_READ_CACHE: dict | None = None  # evidence bytes hashes / manifests read once per validate() run (files are fixed then)
_SAFE_REV = re.compile(r"[0-9A-Za-z_./~^@{}-]+")
_SAFE_SPEC = re.compile(r"[0-9A-Za-z_.-]+(?:/[0-9A-Za-z_.-]+)*")


def _git_run(args: tuple, stdin: str | None = None) -> tuple[int, str]:
    p = subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True, input=stdin)
    return p.returncode, p.stdout.strip()


def git(*args: str) -> tuple[int, str]:
    if _GIT_CACHE is not None and args in _GIT_CACHE:
        return _GIT_CACHE[args]
    return _git_run(args)


def _file_sha256(p: Path) -> str:
    if _READ_CACHE is None:
        return hashlib.sha256(p.read_bytes()).hexdigest()
    key = ("sha256", str(p))
    if key not in _READ_CACHE:
        _READ_CACHE[key] = hashlib.sha256(p.read_bytes()).hexdigest()
    return _READ_CACHE[key]


def _read_manifest(p: Path):
    """Parsed manifest JSON (ValueError when unreadable); cached within one validate() run."""
    if _READ_CACHE is None:
        return json.loads(p.read_text(encoding="utf-8-sig"))
    key = ("manifest", str(p))
    if key not in _READ_CACHE:
        try:
            _READ_CACHE[key] = json.loads(p.read_text(encoding="utf-8-sig"))
        except ValueError as e:
            _READ_CACHE[key] = e
    v = _READ_CACHE[key]
    if isinstance(v, ValueError):
        raise v
    return v


def _disk_cache_path(head: str) -> Path | None:
    """Per-checkout file holding the git answers for one HEAD (RP-172 B). The answers of these queries never change
    for a fixed (revision, HEAD) pair, so later `ledger.py validate` runs at the same HEAD reuse them. Only answers that
    cannot change are kept: existing commits, ancestry of an existing commit and spec/plan diffs. MG_LEDGER_GIT_CACHE=0
    turns it off."""
    if os.environ.get("MG_LEDGER_GIT_CACHE", "1") == "0" or not re.fullmatch(r"[0-9a-f]{40,64}", head or ""):
        return None
    import tempfile
    tag = hashlib.sha256(str(ROOT.resolve()).lower().encode("utf-8")).hexdigest()[:16]
    return Path(tempfile.gettempdir()) / f"mg-ledger-git-{tag}.json"


def _load_disk_cache(head: str) -> dict:
    path = _disk_cache_path(head)
    if path is None:
        return {}
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
        if data.get("head") != head:
            return {}
        return {tuple(k): (int(rc), str(out)) for k, rc, out in data["entries"]}
    except (OSError, ValueError, KeyError, TypeError):
        return {}


def _store_disk_cache(head: str, cache: dict) -> None:
    path = _disk_cache_path(head)
    if path is None:
        return
    keep = [[list(k), rc, out] for k, (rc, out) in sorted(cache.items())
            if not (k[0] == "cat-file" and rc != 0)]  # a missing object may arrive later: never kept
    tmp = path.with_name(f"{path.name}.{os.getpid()}.tmp")
    try:
        tmp.write_text(json.dumps({"head": head, "entries": keep}), encoding="utf-8")
        tmp.replace(path)
    except OSError:
        try:
            tmp.unlink()
        except OSError:
            pass


def _prefetch_git(d: dict, head: str) -> None:
    """Answer the read-only git queries validate() will ask with a few batched git calls (RP-172 B).

    Per passed Round 2+ record validate() asks `cat-file -e REV^{commit}`, `merge-base --is-ancestor REV HEAD` and
    `diff --name-only REV HEAD -- SPEC/spec.md SPEC/plan.md`. Instead of one process per record (about 580), this runs
    one `cat-file --batch-check` for all revisions, one `rev-list HEAD` for the ancestry test and one
    `diff --name-only --no-renames REV HEAD` per distinct revision, filtered in Python (about 41 processes). Results
    keep the keys and the meaning of the single queries; a query that cannot be batched safely runs on its own."""
    global _GIT_CACHE
    from concurrent.futures import ThreadPoolExecutor
    stored = _load_disk_cache(head)
    cache: dict = {}
    want = []  # (rev, spec_path or None)
    for f in d["features"]:
        rev = f.get("source_revision")
        if not rev or f.get("state") != "pass" or int(f["id"][3:]) < ROUND2_FIRST:
            continue
        sp = f.get("spec_path") or ""
        sp = sp if sp and not Path(sp).is_absolute() else None
        keys = [("cat-file", "-e", f"{rev}^{{commit}}"), ("merge-base", "--is-ancestor", rev, head)]
        if sp:
            keys.append(("diff", "--name-only", rev, "HEAD", "--", f"{sp}/spec.md", f"{sp}/plan.md"))
        if all(k in stored for k in keys):
            cache.update((k, stored[k]) for k in keys)
        else:
            want.append((rev, sp))
    revs = sorted({r for r, _ in want})
    batch = [r for r in revs if _SAFE_REV.fullmatch(r)]
    resolved: dict = {}
    if batch:
        rc, out = _git_run(("cat-file", "--batch-check"), "".join(f"{r}^{{commit}}\n" for r in batch))
        lines = out.splitlines() if rc == 0 else []
        if len(lines) == len(batch):
            for r, line in zip(batch, lines):
                parts = line.split()
                if len(parts) == 3 and parts[1] == "commit":
                    resolved[r] = parts[0]
                    cache[("cat-file", "-e", f"{r}^{{commit}}")] = (0, "")
                elif line.endswith(" missing"):
                    cache[("cat-file", "-e", f"{r}^{{commit}}")] = (1, "")
                # anything else (ambiguous names, ...) stays uncached and is asked on its own
    if resolved:
        rc, out = _git_run(("rev-list", head))
        if rc == 0:
            reach = set(out.split())
            for r, full in resolved.items():
                cache[("merge-base", "--is-ancestor", r, head)] = (0, "") if full in reach else (1, "")
    diff_revs = sorted({r for r, sp in want if sp and r in resolved and _SAFE_SPEC.fullmatch(sp)})

    def full_diff(r):
        return r, _git_run(("diff", "--name-only", "--no-renames", r, "HEAD"))

    with ThreadPoolExecutor(max_workers=min(4, len(diff_revs) or 1)) as ex:
        diffs = dict(ex.map(full_diff, diff_revs))
    for r, sp in want:
        if not sp or r not in diffs or diffs[r][0] != 0:
            continue
        paths = (f"{sp}/spec.md", f"{sp}/plan.md")
        changed = [p for p in diffs[r][1].splitlines() if p in paths]
        cache[("diff", "--name-only", r, "HEAD", "--", *paths)] = (0, "\n".join(changed))
    if want:
        _store_disk_cache(head, {**stored, **cache})
    _GIT_CACHE = cache


def load() -> dict:
    return json.loads(LEDGER.read_text(encoding="utf-8"))


def save(d: dict) -> None:
    d["updated_utc"] = now()
    tmp = LEDGER.with_suffix(".json.tmp")
    tmp.write_text(json.dumps(d, indent=2) + "\n", encoding="utf-8")
    tmp.replace(LEDGER)


def plan_docs() -> list[Path]:
    """Cumulative plan documents in ID order. Without the Round 3 archive (checkouts before MG-582) the active
    autocreator.md is the Round 3 plan; without the Round 4 archive (before MG-612) it is the Round 4 plan; without the
    Round 5 archive (before MG-644) it is the Round 5 plan."""
    return [p for p in (LEGACY_SPEC, ROUND2_SPEC, ROUND3_SPEC, ROUND4_SPEC, ROUND5_SPEC, SPEC)
            if p not in (ROUND3_SPEC, ROUND4_SPEC, ROUND5_SPEC) or p.is_file()]


def canon(obj) -> str:
    """Canonical JSON used for record equality and the round4 baseline digest (same rule as the migration audits)."""
    return json.dumps(obj, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def round_blocks(d: dict) -> list[tuple[int, dict]]:
    """The ledger's well-formed `round<N>` blocks as (N, block), oldest first."""
    return sorted((int(str(k)[5:]), b) for k, b in d.items()
                  if re.fullmatch(r"round\d+", str(k)) and isinstance(b, dict)
                  and isinstance(b.get("baseline_count"), int) and isinstance(b.get("new_count"), int))


def newest_round(d: dict) -> int | None:
    blocks = round_blocks(d)
    return blocks[-1][0] if blocks else None


def declared_total(d: dict) -> int | None:
    """Cumulative feature count declared by the ledger's newest round block (`round<N>`), or None without one."""
    blocks = round_blocks(d)
    if not blocks:
        return None
    n, b = blocks[-1]
    total = max(x["baseline_count"] + x["new_count"] for _, x in blocks)
    # MG-611: owner amendments appended after the Round 4 records (amend-round4) extend the declared scope by the
    # amendment records actually present; the round blocks themselves never change. MG-612: only while `round4` is
    # the newest block; a later round's baseline already counts them. The Round 6 amendment (amend-round6) works the
    # same way while `round6` is the newest block, for every amendment of the id map.
    # Once `round6_amendments` records an amendment, the declared scope includes all of its ids, so a missing
    # amendment record is an error rather than "planned, not appended".
    ids = {f.get("id") for f in d.get("features", []) if isinstance(f, dict)}
    if n == 4:
        total += sum(1 for a in ROUND4_AMENDMENTS if a in ids)
    elif n == 6:
        declared = declared_amendment_ids(d)
        total += len(declared) + sum(1 for a in ROUND6_AMENDMENTS if a in ids and a not in declared)
    return total


def parse_spec() -> list[dict]:
    text = "\n".join(p.read_text(encoding="utf-8") for p in plan_docs())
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


def resolve_recorded(p: str) -> Path:
    """Local path of a recorded path: the legacy evidence prefix maps to out/evidence/; absolute paths stay."""
    s = p.replace("\\", "/")
    if s.startswith(LEGACY_EVIDENCE_PREFIX):
        return ROOT / EVIDENCE_REL / s[len(LEGACY_EVIDENCE_PREFIX):]
    return ROOT / p


def is_evidence_path(p: str) -> bool:
    s = p.replace("\\", "/")
    return s.startswith(LEGACY_EVIDENCE_PREFIX) or s.startswith(EVIDENCE_REL + "/")


def absent_evidence_note(n: int) -> str:
    return (f"info: local evidence not available for {n} recorded evidence reference(s) under out/evidence/ "
            "(not an error; present files are hash-checked)")


_ABSENT = [0]  # recorded evidence references whose file is not available locally (validate's info line)


def git_show_ledger(rev: str):
    """(rc, text) of the ledger at REV: ledger/ledger.json, or .autonomy/ledger.json for revisions before the move."""
    rc, out = _git_run(("show", f"{rev}:{LEDGER_REL}"))
    if rc != 0:
        rc, out = _git_run(("show", f"{rev}:{LEGACY_LEDGER_REL}"))
    return rc, out


def validate(d: dict) -> list[str]:
    _ABSENT[0] = 0
    errs = []
    ids = [f["id"] for f in d["features"]]
    planned = [f["id"] for f in parse_spec()]
    if planned != [f"MG-{i:03d}" for i in range(1, len(planned) + 1)] or len(planned) < 581:
        errs.append("plan IDs must be unique and contiguous from MG-001")
    n = declared_total(d)
    if n is not None and n > len(planned):
        errs.append(f"plan defines {len(planned)} IDs but the ledger declares {n}")
    expected = planned if n is None or n > len(planned) else planned[:n]
    if ids != expected:
        errs.append(f"feature IDs must be exactly {expected[0]}..{expected[-1]} in order" if expected else "feature IDs missing from plan")
    by = {f["id"]: f for f in d["features"]}
    rc, head = git("rev-parse", "HEAD")
    global _GIT_CACHE
    global _READ_CACHE
    if rc == 0:
        _prefetch_git(d, head)
    _READ_CACHE = {}
    try:
        return _validate_body(d, errs, by, rc, head)
    finally:
        _GIT_CACHE = None
        _READ_CACHE = None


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
            logv = c.get("log", "")
            log = resolve_recorded(logv)  # raises on a non-str value as ROOT / value did
            if not logv or "\0" in logv:
                errs.append(f"{fid}: missing evidence log {c.get('log')}")  # no log recorded: a defective record
            elif not log.is_file():
                _ABSENT[0] += 1  # local evidence not available: not an error
            elif _file_sha256(log) != c.get("log_sha256"):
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
    steps, absent_runs = {}, set()
    for e in f.get("evidence", []):
        mp = resolve_recorded(e)  # raises on a non-str value as Path(e) did
        if not e or "\0" in e:
            errs.append(f"{fid}: evidence manifest {e} missing")
            continue
        if not mp.is_file():
            # local evidence not available: the checks of this run cannot be cross-checked here (not an error)
            _ABSENT[0] += 1
            absent_runs.add(os.path.normpath(mp.parent))
            continue
        try:
            m = _read_manifest(mp)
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
        if not s and c.get("log") and os.path.normpath(resolve_recorded(c["log"]).parent) in absent_runs:
            continue  # its run's manifest is not available locally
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
            why = wording_drift_problem(f, rev)
            if why:
                errs.append(f"{fid}: stale evidence: spec/plan changed after gated revision {rev[:10]} "
                            f"({', '.join(out.split())}); {why}")
    return errs


# --- wording notes (owner 2026-12-04, process speed-up item 4) ----------------------------------------------------
# A spec.md/plan.md edit after the gated revision is accepted without a new gate only when it is wording: the set of
# FR-/SC- identifiers in spec.md is unchanged, and the feature carries a wording note made by `ledger.py wording`
# that pinned the git blob hashes of the edited spec.md and plan.md. Any later edit changes a hash and needs a new note.
REQ_ID_RE = re.compile(r"\b(?:FR|SC)-\d{3,}[a-z]?\b")
WORDING_DOCS = ("spec.md", "plan.md")


def req_ids(text: str | None) -> set[str]:
    return set(REQ_ID_RE.findall(text or ""))


def committed_doc(rev: str, rel: str) -> str | None:
    rc, out = _git_run(("show", f"{rev}:{rel}"))
    return out if rc == 0 else None


def doc_blob(rel: str) -> str | None:
    """git blob hash of the working-tree file (equals HEAD:<rel> on a clean tree); None when the file is absent."""
    if not (ROOT / rel).is_file():
        return None
    rc, out = _git_run(("hash-object", "--", rel))
    return out if rc == 0 else None


def id_set_change(f: dict, rev: str) -> str:
    """'' when spec.md has the same FR-/SC- id set as at the gated revision, else a description of the change."""
    rel = f"{f['spec_path']}/spec.md"
    old = committed_doc(rev, rel)
    if old is None:
        return f"spec.md is missing at gated revision {rev[:10]}"
    cur_path = ROOT / rel
    cur = cur_path.read_text(encoding="utf-8", errors="replace") if cur_path.is_file() else ""
    a, b = req_ids(old), req_ids(cur)
    if a == b:
        return ""
    added, removed = sorted(b - a), sorted(a - b)
    return "FR/SC id set changed (" + "; ".join(x for x in (
        f"added {', '.join(added)}" if added else "", f"removed {', '.join(removed)}" if removed else "") if x) + ")"


def wording_drift_problem(f: dict, rev: str) -> str:
    """Why the spec/plan drift is not an accepted wording change ('' when it is)."""
    note = f.get("wording_note")
    if not note:
        return "a wording-only change needs `ledger.py wording ID --note TEXT`; otherwise re-gate"
    if note.get("source_revision") != rev:
        return f"the wording note was made for gated revision {str(note.get('source_revision'))[:10]}, not {rev[:10]}"
    for doc in WORDING_DOCS:
        if doc_blob(f"{f['spec_path']}/{doc}") != (note.get("blobs") or {}).get(doc):
            return f"{doc} was edited after the wording note; a further edit needs a new note"
    change = id_set_change(f, rev)
    return change + "; not a wording change, re-gate" if change else ""


def cmd_wording(a) -> int:
    d = load()
    f = find(d, a.id)
    note = (a.note or "").strip()
    if not note:
        raise SystemExit("wording: --note must not be empty")
    rev, sp = f.get("source_revision"), f.get("spec_path") or ""
    if not rev:
        print(f"REFUSED {a.id}: no gated revision (source_revision) to compare against")
        return 1
    if not sp or Path(sp).is_absolute():
        print(f"REFUSED {a.id}: no repository-relative spec_path")
        return 1
    change = id_set_change(f, rev)
    if change:
        print(f"REFUSED {a.id}: {change}; a requirement change is not wording: re-gate (or use a new MG ID)")
        return 1
    blobs = {doc: doc_blob(f"{sp}/{doc}") for doc in WORDING_DOCS}
    f["wording_note"] = {"note": note, "source_revision": rev, "blobs": blobs, "utc": now()}
    f["updated_utc"] = now()
    save(d)
    print(f"{a.id}: wording note recorded for spec.md/plan.md at gated revision {rev[:10]}")
    return 0


OWNER_REVIEW = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round2" / "owner-review.md"
DECISION_RE = re.compile(r"not owner approval|lead session|autonomous|owner|blocked on", re.I)
# MG-644: notes carrying Round 6 proposal data (R6 id and proposal-only keys) are not decisions
PROPOSAL_NOTE_PREFIXES = ("R6 id:", "R6 proposal ", "R6 amendment ")


def render_owner_review(d: dict) -> str:
    feats = d["features"]
    L = [f"# Cumulative owner review (Rounds 1–{max(3, newest_round(d) or 3)})", "",
         "Generated from `ledger/ledger.json` by `python scripts/ledger.py owner-review --write` (MG-146).",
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
                [f"note: {x}" for x in f.get("notes", []) if DECISION_RE.search(str(x))
                 and not str(x).startswith(PROPOSAL_NOTE_PREFIXES)]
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
    if _ABSENT[0]:
        print(absent_evidence_note(_ABSENT[0]))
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
    fill_started(f)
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
    if old == "pass" and a.state != "pass":
        reason = (a.reopen_owner or "").strip()
        if not reason:
            print(f"REFUSED {a.id}: is pass; a passed feature is never reopened. Use a new MG ID or the next round for "
                  f"further work (owner override: --reopen-owner \"<reason>\")")
            return 1
        f.setdefault("notes", []).append(f"owner reopen {now()} (pass -> {a.state}): {reason}")
    f["state"] = a.state
    if a.blocker is not None:
        f["blocker"] = a.blocker
    if a.next is not None:
        f["next_action"] = a.next
    if a.divergence is not None:
        f["divergence"] = a.divergence
    if a.note:
        f.setdefault("notes", []).append(a.note)
    fill_started(f)  # MG-652: the bind time from {spec_path}/started.json wins over the time of this call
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


# --- MG-652 (R6-250, RP-167 P2): start record and transition lint ------------------------------------------------
ROUND6_FIRST = 644


def bound_start(f: dict) -> str | None:
    """started_utc from {spec_path}/started.json, written once by scripts/speckit_feature.py at bind time."""
    sp = f.get("spec_path") or ""
    if not sp or Path(sp).is_absolute():
        return None
    try:
        v = json.loads((ROOT / sp / "started.json").read_text(encoding="utf-8")).get("started_utc")
    except (OSError, ValueError, AttributeError):
        return None
    return v if isinstance(v, str) and v else None


def fill_started(f: dict) -> None:
    if not f.get("started_utc"):
        v = bound_start(f)
        if v:
            f["started_utc"] = v


def _fnum(fid: str) -> int:
    m = re.fullmatch(r"MG-(\d+)", fid or "")
    return int(m.group(1)) if m else -1


def lint_transitions(before: dict, after: dict, frm: int = ROUND6_FIRST) -> list[tuple]:
    old = {f["id"]: f for f in before.get("features", [])}
    out = []
    for f in after.get("features", []):
        fid, b = f["id"], old.get(f["id"])
        if b is not None:
            if b.get("state") == "pass" and f.get("state") != "pass":
                new_notes = [n for n in (f.get("notes") or []) if n not in (b.get("notes") or [])]
                if not any(str(n).strip() for n in new_notes):
                    out.append(("REOPEN-NO-REASON", fid, f"pass -> {f.get('state')}", "no new notes entry gives a reason"))
            if int(f.get("attempts") or 0) > int(b.get("attempts") or 0):
                runs_b = {c.get("run_id") for c in (b.get("checks") or [])}
                if not any(c.get("run_id") and c.get("run_id") not in runs_b for c in (f.get("checks") or [])):
                    out.append(("ATTEMPT-NO-GATE", fid, f"attempts {b.get('attempts')} -> {f.get('attempts')}",
                                "no check with a new gate run_id"))
        # NO-START only for a transition out of pending in this comparison: records that left pending before the
        # tooling existed (MG-644..650) are not reported again on every lint
        left_pending = b is None or b.get("state") in (None, "pending")
        if (_fnum(fid) >= frm and left_pending and f.get("state") not in (None, "pending") and not f.get("started_utc")
                and not bound_start(f)):
            out.append(("NO-START", fid, f.get("spec_path") or "-", "started_utc missing in the record and started.json"))
    return out


def cmd_lint(a) -> int:
    try:
        after = load()
        if a.before:
            before = json.loads(Path(a.before).read_text(encoding="utf-8"))
        else:
            rc, out = git_show_ledger(a.base)
            if rc != 0:
                raise ValueError(f"cannot read {a.base}:{LEDGER_REL}")
            before = json.loads(out)
        if not isinstance(before.get("features"), list) or not isinstance(after.get("features"), list):
            raise ValueError("ledger without a features list")
    except (OSError, ValueError) as e:
        print(f"lint: ERROR unreadable ledger: {e}", file=sys.stderr)
        return 2
    findings = lint_transitions(before, after, a.frm)
    if not a.no_frozen:
        sys.path.insert(0, str(ROOT / "scripts"))
        import premerge_check as PC  # noqa: E402  (python -I does not add the script directory)
        try:
            findings += PC.frozen_findings(ROOT, "HEAD", after, a.frm)
        except PC.UsageError as e:
            print(f"lint: ERROR {e}", file=sys.stderr)
            return 2
    for code, fid, path, detail in findings:
        print(f"{code} {fid} {path} ({detail})")
    print(f"ledger lint: {'FAIL' if findings else 'OK'} ({len(findings)} finding(s))")
    return 1 if findings else 0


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
        # An updated evidence file replaces its earlier entry (same path): the stored digest must match the file.
        kept = [e for e in f["real_validation"]["evidence"] if e.get("path") != rel]
        kept.append({"kind": a.kind, "path": rel, "sha256": hashlib.sha256(ev.read_bytes()).hexdigest()})
        f["real_validation"]["evidence"] = kept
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
    planned = [f["id"] for f in parse_spec()][len(d["features"]):]
    if planned:
        how = "`amend-round6`" if set(planned) <= set(ROUND6_AMENDMENTS) else "`extend`"
        print(f"planned, not appended: {planned[0]}..{planned[-1]} ({len(planned)}); the lead appends them with {how}")
    print("states:", json.dumps(counts, sort_keys=True))
    print("real-validation:", json.dumps(real, sort_keys=True))
    return 0


# --- MG-582 round extension ------------------------------------------------------------------------------------
ROUND4 = {
    "first": 582, "last": 610, "baseline_count": 581, "plan": "autocreator.md",
    "historical_plan": "docs/lab/engineering/rounds/archive/autocreator-round3.md", "manifest": "docs/lab/engineering/rounds/round4/ledger-append.json",
    "owner_plan": "docs/lab/engineering/rounds/round4/round4-plan.md", "format": "midigenesis.round4.ledger_append_provenance",
    "scope_note": ("Round 4 (AI-first studio) owner authorized 2026-12-01; the 581 prior records are preserved exactly as "
                   "data (digest baseline_records_sha256 at baseline_revision); 29 new records appended pending by "
                   "`ledger.py extend --round 4`; never re-append."),
    "round": 4, "requires": None, "audit": "python scripts/ledger.py validate",
}
NEXT_ACTION_NEW = "bind feature and execute actual SpecKit workflow"
# MG-611: owner amendments to Round 4 (ID -> date of the owner's chat request), appended after MG-610 in both plan
# documents and as one pending record each by `amend-round4`, in this order. Never part of the extend manifest.
ROUND4_AMENDMENTS = {"MG-611": "2026-12-02"}
ROUND4["amendments"] = ROUND4_AMENDMENTS
# MG-612: Round 5 (full songs and albums with Claude and Qwen), owner approved 2026-12-03. Its baseline is the whole
# Round 4 ledger including the owner amendment MG-611.
ROUND5 = {
    "round": 5, "first": 612, "last": 643, "baseline_count": 611, "plan": "autocreator.md",
    "historical_plan": "docs/lab/engineering/rounds/archive/autocreator-round4.md", "manifest": "docs/lab/engineering/rounds/round5/ledger-append.json",
    "owner_plan": "docs/lab/engineering/rounds/round5/round5-plan.md", "format": "midigenesis.round5.ledger_append_provenance",
    "requires": "round4", "audit": "python scripts/ledger.py validate",
    "scope_note": ("Round 5 (full songs and albums with Claude and Qwen) owner approved 2026-12-03; the 611 prior records "
                   "(Round 4 owner amendment MG-611 included) are preserved exactly as data (digest "
                   "baseline_records_sha256 at baseline_revision); 32 new records appended pending by "
                   "`ledger.py extend --round 5`; never re-append."),
}
# MG-644: Round 6 (the Paper v2 evidence pack), started when MG-643 passed; 184 features from the research proposal
# docs/lab/round6/ledger-proposal.json with MG ids assigned in its mg_order (scripts/round6_bootstrap.py round6_cfg(184));
# each record carries its R6 id and the proposal-only keys from the id map as notes (MG-644 clarification Q1).
ROUND6 = {
    "round": 6, "first": 644, "last": 827, "baseline_count": 643,
    "plan": "docs/lab/engineering/autocreator.md",
    "historical_plan": "docs/lab/engineering/rounds/archive/autocreator-round5.md",
    "manifest": "docs/lab/engineering/rounds/round6/ledger-append.json",
    "owner_plan": "docs/lab/round6/round6-plan.md", "format": "midigenesis.round6.ledger_append_provenance",
    "requires": "round5", "audit": "ctest --preset windows-msvc-release -R governance.round6_migration",
    "id_map": "docs/lab/engineering/rounds/round6/id-map.json",
    "scope_note": ("Round 6 owner started after MG-643; the 643 prior records are preserved exactly as data (digest "
                   "baseline_records_sha256 at baseline_revision); 184 new records appended pending by "
                   "`ledger.py extend --round 6` with MG ids assigned in the proposal's mg_order; never re-append."),
}
# Round 6 amendments: features added to Round 6 after the extend, with MG ids fixed after MG-827 (the extend's
# MG-644..MG-827 are never renumbered). scripts/round6_bootstrap.py AMENDMENTS declares them in order (rp178, then
# cpptools, ...) and `round6_bootstrap.py amend-apply` writes each one to the plan documents and to the id map, whose
# `amendments` header is the data every count here derives from. `amend-round6` appends them to the ledger one at a
# time, in that order, each checked against its own manifest ledger-amend-<name>.json (the extend manifest
# ledger-append.json stays the record of the 184); never part of the extend.
ROUND6_DIR = "docs/lab/engineering/rounds/round6"
AMEND_FORMAT = "midigenesis.round6.ledger_amendment_provenance"
SPAN_RE = re.compile(r"^MG-(\d{3,})\.\.MG-(\d{3,})$")


def id_map_path() -> Path:
    """The Round 6 id map; MG_ID_MAP_PATH (like MG_LEDGER_PATH) points it at a temporary copy in tests and dry runs."""
    p = os.environ.get("MG_ID_MAP_PATH")
    return Path(p) if p else ROOT / ROUND6["id_map"]


def span_ids(span) -> list[str]:
    """`MG-828..MG-835` -> the MG ids of the span (empty when malformed or reversed)."""
    m = SPAN_RE.match(str(span or ""))
    if not m or int(m.group(1)) > int(m.group(2)):
        return []
    return [f"MG-{n:03d}" for n in range(int(m.group(1)), int(m.group(2)) + 1)]


def round6_amendments(id_map=None) -> list[dict]:
    """The Round 6 amendments applied to the plan and the id map, in order (the id map's `amendments` header): name,
    date, provenance, MG ids, the cumulative count before it (base_count), its manifest path and ledger note. `id_map`
    is a parsed id map, a path, or None for id_map_path(); an unreadable id map has no amendments."""
    if not isinstance(id_map, dict):
        try:
            id_map = json.loads(Path(id_map or id_map_path()).read_text(encoding="utf-8"))
        except (OSError, ValueError):
            id_map = {}
    out, base = [], ROUND6["last"]
    for h in id_map.get("amendments") or [] if isinstance(id_map, dict) else []:
        if not isinstance(h, dict) or not isinstance(h.get("name"), str):
            continue
        ids = span_ids(f"{h.get('first')}..{h.get('last')}")
        if not ids:
            continue
        out.append({"name": h["name"], "date": h.get("date"), "provenance": h.get("provenance"), "ids": ids,
                    "first": ids[0], "last": ids[-1], "base_count": base,
                    "manifest": f"{ROUND6_DIR}/ledger-amend-{h['name']}.json", "format": AMEND_FORMAT,
                    "note": f"R6 amendment {h['name']}: {h.get('provenance')}"})
        base += len(ids)
    return out


def declared_amendment_ids(d: dict, amendments: list[dict] | None = None) -> list[str]:
    """MG ids the ledger's `round6_amendments` entries declare (their `ids` span, else the id map's ids of that
    name), in order: once declared, a missing record is an error rather than "planned, not appended"."""
    known = {a["name"]: a for a in (ROUND6_AMENDMENT_LIST if amendments is None else amendments)}
    out = []
    for x in d.get("round6_amendments") or []:
        if not isinstance(x, dict):
            continue
        ids = span_ids(x.get("ids")) or list(known.get(x.get("name"), {}).get("ids") or [])
        out += [i for i in ids if i not in out]
    return out


ROUND6_AMENDMENT_LIST = round6_amendments()
# every amendment MG id of the id map -> its amendment date (planned until `amend-round6` appends it)
ROUND6_AMENDMENTS = {i: a["date"] for a in ROUND6_AMENDMENT_LIST for i in a["ids"]}
ROUND6["amendments"] = ROUND6_AMENDMENTS
# the first amendment (rp178) and its record note, kept for callers that name it
ROUND6_AMENDMENT = ROUND6_AMENDMENT_LIST[0] if ROUND6_AMENDMENT_LIST else {}
AMENDMENT_NOTE = ROUND6_AMENDMENT.get("note")
ROUNDS = {4: ROUND4, 5: ROUND5, 6: ROUND6}


def round6_planned_last() -> int:
    """Last MG number of Round 6 in the plan: the extend's last id plus every amendment of the id map."""
    return ROUND6["last"] + len(ROUND6_AMENDMENTS)
# Proposal-only keys of the Round 6 proposal, in note order (scripts/round6_bootstrap.py PROPOSAL_ONLY)
ROUND6_PROPOSAL_KEYS = ("speckit_prompts", "paper_claims", "theme", "experiments", "evidence_expected", "files", "kind",
                        "cost")


def _mg(n: int) -> str:
    return f"MG-{n:03d}"


def _strip_period(s: str) -> str:
    s = str(s).strip()
    return s[:-1] if s.endswith(".") else s


def build_record(e: dict) -> dict:
    """A new pending ledger record from a plan entry: the field set and order of the Round 3 append."""
    fid = e["id"]
    return {
        "id": fid, "name": e["name"], "phase": e["phase"], "predecessors": list(e.get("predecessors", [])),
        "slug": e.get("slug"), "spec_path": f"specs/{int(fid[3:]):03d}-{e.get('slug')}",
        "scope": _strip_period(e.get("scope", "")), "acceptance": _strip_period(e.get("acceptance", "")),
        "state": "pending", "attempts": 0, "source_revision": None, "started_utc": None, "updated_utc": None,
        "checks": [], "evidence": [], "blocker": None, "divergence": None, "notes": [],
        "real_validation": ({"state": "pending", "scope": REAL_GATES[fid], "evidence": [], "note": None}
                            if fid in REAL_GATES else {"state": "not_applicable"}),
        "next_action": NEXT_ACTION_NEW,
    }


def _id_problems(got: list, expected: list, label: str) -> list[str]:
    if got == expected:
        return []
    errs, seen = [], {}
    for i in got:
        seen[i] = seen.get(i, 0) + 1
    errs += [f"{i} missing from {label}" for i in expected if i not in seen]
    errs += [f"{i} duplicate in {label} ({n} times)" for i, n in seen.items() if n > 1]
    errs += [f"{i} unexpected in {label} (expected {expected[0]}..{expected[-1]})" for i in seen if i not in expected]
    if not errs:
        k = next(k for k, (a, b) in enumerate(zip(got, expected)) if a != b)
        errs.append(f"{got[k]} out of order in {label} at position {k + 1} (expected {expected[k]})")
    return errs


def proposal_notes(entry: dict) -> list[str]:
    """MG-644: one note per proposal fact of an id-map entry: `R6 id: R6-NNN`, then `R6 proposal <key>: <value>` for
    each proposal-only key present (strings verbatim, other values compact JSON)."""
    out = [f"R6 id: {entry['r6']}"]
    for k in ROUND6_PROPOSAL_KEYS:
        if k in entry:
            v = entry[k]
            out.append(f"R6 proposal {k}: " + (v if isinstance(v, str) else
                                                json.dumps(v, ensure_ascii=False, separators=(",", ":"))))
    return out


def id_map_notes(cfg: dict, ids: list) -> tuple[dict, list[str]]:
    """Notes per MG id from the round's id map (cfg["id_map"], relative to the repository or absolute)."""
    p = Path(cfg["id_map"])
    p = p if p.is_absolute() else ROOT / p
    try:
        m = json.loads(p.read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        return {}, [f"id map {cfg['id_map']} unreadable ({e})"]
    by = {}
    for e in m.get("features") or []:
        if isinstance(e, dict) and e.get("mg") in by:
            return {}, [f"{e.get('mg')} appears twice in the Round {cfg['round']} id map"]
        if isinstance(e, dict) and isinstance(e.get("mg"), str) and isinstance(e.get("r6"), str):
            by[e["mg"]] = proposal_notes(e)
    errs = [f"{i} is not in the Round {cfg['round']} id map" for i in ids if i not in by]
    return by, errs


def round_records(plan: list[dict], prior_ids: list, cfg: dict) -> tuple[list[dict], list[str]]:
    """The records a round's extend appends: the plan entries cfg.first..cfg.last after the prior ledger IDs (MG-582,
    generalized by MG-612). The round's owner amendments are never extend records."""
    errs = []
    n = cfg["baseline_count"]
    if [e["id"] for e in plan[:n]] != list(prior_ids):
        errs.append(f"plan MG-001..MG-{n:03d} differ from the prior ledger IDs")
    skip = cfg.get("amendments") or {}
    # entries of later rounds (planned after cfg.last) belong to those rounds; anything else is reported
    entries = [e for e in plan[n:] if e["id"] not in skip
               and not (re.fullmatch(r"MG-\d{3,}", str(e["id"])) and int(e["id"][3:]) > cfg["last"] + len(skip))]
    errs += _id_problems([e["id"] for e in entries], [_mg(i) for i in range(cfg["first"], cfg["last"] + 1)],
                         f"the Round {cfg['round']} plan")
    known = set(prior_ids)
    for e in entries:
        if not e.get("slug") or "predecessors" not in e:
            errs.append(f"{e['id']} has no dependency line in the plan")
        for p in e.get("predecessors", []):
            if p not in known:
                errs.append(f"{e['id']}: predecessor {p} is unknown or not earlier in the plan")
        known.add(e["id"])
    notes = {}
    if not errs and cfg.get("id_map"):
        notes, errs = id_map_notes(cfg, [e["id"] for e in entries])
    if errs:
        return [], errs
    records = [build_record(e) for e in entries]
    for r in records:
        r["notes"] = list(notes.get(r["id"], []))
    return records, []


def round4_records(plan: list[dict], prior_ids: list) -> tuple[list[dict], list[str]]:
    """The records the Round 4 extend appends (MG-582..MG-610), built from the plan entries after the prior IDs."""
    return round_records(plan, prior_ids, ROUND4)


def build_manifest(records: list[dict], cfg: dict | None = None) -> dict:
    cfg = cfg or ROUND4
    return {"format": cfg["format"], "historical_count": cfg["baseline_count"], "new_count": len(records),
            "cumulative_count": cfg["baseline_count"] + len(records), "plan": cfg["plan"],
            "owner_plan": cfg["owner_plan"],
            "warning": f"Applied once by the lead with `python scripts/ledger.py extend --round {cfg['round']}`; never "
                       "re-append. Historical entries are authoritative in ledger/ledger.json.",
            "features": records}


def uncommitted_change(target: Path, current_text: str, committed_text: str | None) -> bool:
    """True when target is the repository ledger and its content differs from the committed HEAD version (the
    extend's baseline must be a committed revision the round's migration audit can reproduce)."""
    try:
        is_repo = Path(target).resolve() == REPO_LEDGER.resolve()
    except OSError:
        is_repo = False
    if not is_repo:
        return False
    norm = lambda t: t.replace("\r\n", "\n")  # noqa: E731
    return committed_text is None or norm(current_text) != norm(committed_text)


def plan_extend(d: dict, plan: list[dict], manifest: dict, baseline_rev: str,
                cfg: dict | None = None) -> tuple[dict | None, list[str]]:
    """Pure core of `extend --round N` (default Round 4): returns (extended copy, []) or (None, refusals). Never
    mutates `d`."""
    import copy
    cfg = cfg or ROUND4
    key, n = f"round{cfg['round']}", cfg["baseline_count"]
    errs = []
    if key in d:
        return None, [f"{key} already declared; the Round {cfg['round']} records were appended already "
                      "(never re-append)"]
    ids = [f.get("id") for f in d.get("features", [])]
    later = [i for i in ids if isinstance(i, str) and re.fullmatch(r"MG-\d{3,}", i) and int(i[3:]) >= cfg["first"]]
    if later:
        errs.append(f"{later[0]} already in the ledger" if len(later) == 1 else
                    f"{later[0]}..{later[-1]} already in the ledger ({len(later)} records)")
    if not later and ids != [_mg(i) for i in range(1, n + 1)]:
        errs.append(f"prior ledger is not MG-001..MG-{n:03d} in order ({len(ids)} records)")
    req = cfg.get("requires")
    if req and not isinstance(d.get(req), dict):
        errs.append(f"{req} is not declared; the prior round must be appended first")
    elif req and not later and declared_total(d) != n:
        errs.append(f"the ledger declares {declared_total(d)} records, expected {n} before Round {cfg['round']}")
    if errs:
        return None, errs
    records, errs = round_records(plan, ids, cfg)
    if errs:
        return None, errs
    want = build_manifest(records, cfg)
    for k in ("format", "historical_count", "new_count", "cumulative_count"):
        if manifest.get(k) != want[k]:
            errs.append(f"manifest {k}: {manifest.get(k)!r}, expected {want[k]!r}")
    mf = manifest.get("features") or []
    if [f.get("id") for f in mf] != [r["id"] for r in records]:
        errs.append(f"manifest records are not {_mg(cfg['first'])}..{_mg(cfg['last'])} in order")
    else:
        for m, r in zip(mf, records):
            if canon(m) != canon(r):
                diff = sorted(k for k in set(m) | set(r) if canon(m.get(k)) != canon(r.get(k)))
                errs.append(f"{r['id']} differs from manifest ({', '.join(diff)})")
    if errs:
        return None, errs
    before = [canon(f) for f in d["features"]]
    out = copy.deepcopy(d)
    out["features"] = out["features"] + copy.deepcopy(records)
    out[key] = {"baseline_revision": baseline_rev, "baseline_count": n, "new_count": len(records),
                "baseline_records_sha256": hashlib.sha256(canon(d["features"]).encode("utf-8")).hexdigest(),
                "plan": cfg["plan"], "historical_plan": cfg["historical_plan"],
                "append_manifest": cfg["manifest"], "owner_plan": cfg["owner_plan"],
                "scope_note": cfg["scope_note"]}
    errs += [f"validator: {e}" for e in validate(out)]
    errs += [f"{f['id']}: prior record would change" for f, b in zip(out["features"], before) if canon(f) != b]
    return (None, errs) if errs else (out, [])


def cmd_extend(a) -> int:
    if a.round not in ROUNDS:
        print(f"extend: only --round {' or '.join(str(r) for r in ROUNDS)} is supported (got {a.round})",
              file=sys.stderr)
        return 2
    cfg = ROUNDS[a.round]
    man_path = Path(a.manifest) if a.manifest else ROOT / cfg["manifest"]
    plan = parse_spec()
    if a.write_manifest or a.check_manifest:
        records, errs = round_records(plan, [_mg(i) for i in range(1, cfg["baseline_count"] + 1)], cfg)
        for e in errs:
            print("REFUSED", e)
        if errs:
            return 1
        text = json.dumps(build_manifest(records, cfg), indent=2) + "\n"
        if a.write_manifest:
            man_path.parent.mkdir(parents=True, exist_ok=True)
            man_path.write_text(text, encoding="utf-8", newline="\n")
            print(f"wrote {man_path} ({len(records)} records)")
            return 0
        try:
            cur = json.loads(man_path.read_text(encoding="utf-8"))
        except (OSError, ValueError) as e:
            print(f"STALE {man_path}: unreadable ({e})")
            return 1
        if canon(cur) != canon(json.loads(text)):
            print(f"STALE {man_path} differs from the plan; run `ledger.py extend --round {cfg['round']} "
                  "--write-manifest`")
            return 1
        print(f"manifest up to date ({len(records)} records)")
        return 0
    errs = []
    try:
        manifest = json.loads(man_path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        manifest = {}
        errs.append(f"manifest {man_path} unreadable ({e})")
    rc, rev = git("rev-parse", "--verify", "--quiet", f"{a.baseline_rev}^{{commit}}")
    if rc != 0 or not rev:
        errs.append(f"baseline revision {a.baseline_rev} not found")
    current = LEDGER.read_text(encoding="utf-8")
    shown = subprocess.run(["git", "show", f"HEAD:{LEDGER_REL}"], cwd=ROOT, capture_output=True)
    committed = shown.stdout.decode("utf-8", errors="replace") if shown.returncode == 0 else None
    if uncommitted_change(LEDGER, current, committed):
        errs.append("repository ledger has uncommitted changes; commit it first so the baseline revision reproduces it")
    out = None
    if not errs:
        out, errs = plan_extend(json.loads(current), plan, manifest, rev, cfg)
    if errs:
        for e in errs:
            print("REFUSED", e)
        print(f"extend refused ({len(errs)} problem(s)); nothing written")
        return 1
    new = out["features"][cfg["baseline_count"]:]
    span = f"{new[0]['id']}..{new[-1]['id']}"
    if a.dry_run:
        print(f"dry run: would append {len(new)} records ({span}); nothing written")
        return 0
    save(out)
    print(f"extended round {cfg['round']}: {len(new)} records appended ({span}); {cfg['baseline_count']} prior records "
          "unchanged")
    print("next: python -I scripts/feature_evidence.py; python scripts/ledger.py owner-review --write; "
          f"{cfg['audit']}")  # MG-867: the audit command itself (round 3-5 audits retired)
    return 0


def plan_amend(d: dict, plan: list[dict], fid: str) -> tuple[dict | None, list[str]]:
    """Pure core of `amend-round4 ID` (MG-611): returns (amended copy, []) or (None, refusals). Never mutates `d`."""
    import copy
    errs = []
    if fid not in ROUND4_AMENDMENTS:
        return None, [f"{fid} is not a listed Round 4 owner amendment ({', '.join(ROUND4_AMENDMENTS)})"]
    if not isinstance(d.get("round4"), dict):
        return None, ["round4 is not declared; extend the ledger with `extend --round 4` first"]
    if "round5" in d:
        return None, ["round5 is declared; the Round 4 owner amendments are frozen (MG-612)"]
    ids = [f.get("id") for f in d.get("features", [])]
    if fid in ids:
        return None, [f"{fid} already in the ledger (never re-append)"]
    order = list(ROUND4_AMENDMENTS)
    want_before = [_mg(i) for i in range(1, ROUND4["last"] + 1)] + order[:order.index(fid)]
    if ids != want_before:
        errs.append(f"ledger is not {want_before[0]}..{want_before[-1]} in order before {fid}")
    entry = next((e for e in plan if e["id"] == fid), None)
    if entry is None:
        errs.append(f"{fid} is not defined in the plan")
    elif not entry.get("slug") or "predecessors" not in entry:
        errs.append(f"{fid} has no dependency line in the plan")
    else:
        for p in entry.get("predecessors", []):
            if p not in ids:
                errs.append(f"{fid}: predecessor {p} is not in the ledger")
    if errs:
        return None, errs
    before = [canon(f) for f in d["features"]]
    out = copy.deepcopy(d)
    out["features"].append(build_record(entry))
    errs += [f"validator: {e}" for e in validate(out)]
    errs += [f"{f['id']}: prior record would change" for f, b in zip(out["features"], before) if canon(f) != b]
    return (None, errs) if errs else (out, [])


def cmd_amend_round4(a) -> int:
    out, errs = plan_amend(load(), parse_spec(), a.id)
    if errs:
        for e in errs:
            print("REFUSED", e)
        print(f"amend refused ({len(errs)} problem(s)); nothing written")
        return 1
    if a.dry_run:
        print(f"dry run: would append {a.id} as a pending record; nothing written")
        return 0
    save(out)
    print(f"amended round 4: {a.id} appended pending (owner amendment {ROUND4_AMENDMENTS[a.id]}); prior records unchanged")
    return 0


def amend6_records(plan: list[dict], prior_ids: list, amendment: dict | None = None,
                   id_map=None) -> tuple[list[dict], list[str]]:
    """The pending records `amend-round6` appends for one amendment (default the first, rp178), in its MG order, from
    the active plan: identity fields from the plan entry, notes = the id-map proposal notes (R6 id and proposal-only
    keys) plus the amendment note. `id_map` is the id map path (default id_map_path())."""
    a = ROUND6_AMENDMENT if amendment is None else amendment
    if not a:
        return [], ["the Round 6 id map declares no amendment"]
    errs, entries = [], []
    known = set(prior_ids)
    by = {}
    for e in plan:
        by.setdefault(e["id"], e)
    dup = sorted({e["id"] for e in plan if e["id"] in a["ids"] and sum(x["id"] == e["id"] for x in plan) > 1})
    errs += [f"{i} is defined more than once in the plan" for i in dup]
    for fid in a["ids"]:
        e = by.get(fid)
        if e is None:
            errs.append(f"{fid} is not defined in the plan")
            continue
        if not e.get("slug") or "predecessors" not in e:
            errs.append(f"{fid} has no dependency line in the plan")
        for p in e.get("predecessors", []):
            if p not in known:
                errs.append(f"{fid}: predecessor {p} is not in the ledger or an earlier amendment record")
        known.add(fid)
        entries.append(e)
    if errs:
        return [], errs
    notes, errs = id_map_notes({"round": 6, "id_map": str(id_map or id_map_path())}, list(a["ids"]))
    if errs:
        return [], errs
    records = [build_record(e) for e in entries]
    for r in records:
        r["notes"] = list(notes[r["id"]]) + [a["note"]]
    return records, []


def build_amend6_manifest(records: list[dict], amendment: dict | None = None) -> dict:
    a = ROUND6_AMENDMENT if amendment is None else amendment
    return {"format": a["format"], "amendment": a["name"], "date": a["date"], "provenance": a["provenance"],
            "base_count": a["base_count"], "new_count": len(records), "cumulative_count": a["base_count"] + len(records),
            "plan": ROUND6["plan"], "owner_plan": ROUND6["owner_plan"], "id_map": ROUND6["id_map"],
            "warning": "Applied once by the lead with `python scripts/ledger.py amend-round6`; never re-append. The "
                       f"Round 6 extend manifest ledger-append.json stays the record of {_mg(ROUND6['first'])}.."
                       f"{_mg(ROUND6['last'])}.",
            "features": records}


def select_amendment(d: dict, name: str | None, amendments: list[dict]) -> tuple[dict | None, list[str]]:
    """The amendment `amend-round6` appends: `name`, or the first one of the id map the ledger lacks. Refused when it
    is unknown, already applied (records or a `round6_amendments` entry) or an earlier amendment is missing."""
    names = [a["name"] for a in amendments]
    ids = {f.get("id") for f in d.get("features", []) if isinstance(f, dict)}
    done = {x.get("name") for x in d.get("round6_amendments") or [] if isinstance(x, dict)}

    def applied(a):
        return a["name"] in done or any(i in ids for i in a["ids"])

    def already(a):
        have = [i for i in a["ids"] if i in ids]
        return (f"Round 6 amendment {a['name']} already applied ({', '.join(have) or 'round6_amendments'}; never "
                "re-append)")
    if not amendments:
        return None, ["the Round 6 id map declares no amendment; apply one to the plan and the id map first with "
                      "`python -I scripts/round6_bootstrap.py amend-apply`"]
    if name is None:
        target = next((a for a in amendments if not applied(a)), None)
        if target is None:
            return None, [already(amendments[-1]) + "; every amendment of the id map is in the ledger (" +
                          ", ".join(names) + "); a new one is first applied to the plan and the id map with "
                          "`python -I scripts/round6_bootstrap.py amend-apply`"]
    else:
        target = next((a for a in amendments if a["name"] == name), None)
        if target is None:
            return None, [f"Round 6 amendment {name} is not in the id map (applied there: {', '.join(names)}); apply "
                          "it to the plan and the id map first with `python -I scripts/round6_bootstrap.py "
                          f"amend-apply --amendment {name}`"]
        if applied(target):
            return None, [already(target)]
    errs = [f"Round 6 amendment {a['name']} ({a['first']}..{a['last']}) is not in the ledger; apply it first "
            f"(`amend-round6 --amendment {a['name']}`; amendments apply in order: {', '.join(names)})"
            for a in amendments[:amendments.index(target)] if not applied(a)]
    return (None, errs) if errs else (target, [])


def plan_amend6(d: dict, plan: list[dict], manifest: dict | None, base_rev: str = "HEAD", name: str | None = None,
                amendments: list[dict] | None = None, id_map=None) -> tuple[dict | None, list[str]]:
    """Pure core of `amend-round6`: returns (amended copy, []) or (None, refusals). Appends one Round 6 amendment
    (`name`, default the first one of the id map the ledger lacks) pending after the earlier records and records it in
    `round6_amendments`; never changes an existing record, round block or earlier amendment entry. `amendments`
    defaults to the id map's (round6_amendments(id_map)). Never mutates `d`."""
    import copy
    if amendments is None:
        amendments = ROUND6_AMENDMENT_LIST if id_map is None else round6_amendments(id_map)
    if not isinstance(d.get("round6"), dict):
        return None, ["round6 is not declared; extend the ledger with `extend --round 6` first"]
    if (newest_round(d) or 0) > 6:
        return None, [f"round{newest_round(d)} is declared; the Round 6 amendments are frozen"]
    a, errs = select_amendment(d, name, amendments)
    if errs:
        return None, errs
    ids = [f.get("id") for f in d.get("features", [])]
    base = [_mg(i) for i in range(1, a["base_count"] + 1)]
    if ids != base:
        errs.append(f"ledger is not {base[0]}..{base[-1]} in order before the amendment ({len(ids)} records)")
    elif declared_total(d) != a["base_count"]:
        errs.append(f"the ledger declares {declared_total(d)} records, expected {a['base_count']}")
    if errs:
        return None, errs
    records, errs = amend6_records(plan, ids, a, id_map)
    if errs:
        return None, errs
    if manifest is not None:
        want = build_amend6_manifest(records, a)
        for k in ("format", "amendment", "base_count", "new_count", "cumulative_count"):
            if manifest.get(k) != want[k]:
                errs.append(f"amendment manifest {k}: {manifest.get(k)!r}, expected {want[k]!r}")
        mf = manifest.get("features") or []
        if [f.get("id") for f in mf] != [r["id"] for r in records]:
            errs.append(f"amendment manifest records are not {a['first']}..{a['last']} in order")
        else:
            for m, r in zip(mf, records):
                if canon(m) != canon(r):
                    diff = sorted(k for k in set(m) | set(r) if canon(m.get(k)) != canon(r.get(k)))
                    errs.append(f"{r['id']} differs from the amendment manifest ({', '.join(diff)})")
        if errs:
            return None, errs
    before = [canon(f) for f in d["features"]]
    blocks = {k: canon(v) for k, v in d.items() if k not in ("features", "round6_amendments")}
    prior_amends = canon(list(d.get("round6_amendments") or []))
    out = copy.deepcopy(d)
    out["features"] = out["features"] + copy.deepcopy(records)
    out["round6_amendments"] = list(out.get("round6_amendments") or []) + [{
        "name": a["name"], "date": a["date"], "ids": f"{a['first']}..{a['last']}", "count": len(records),
        "provenance": a["provenance"], "base_revision": base_rev, "base_count": a["base_count"],
        "base_records_sha256": hashlib.sha256(canon(d["features"]).encode("utf-8")).hexdigest(),
        "manifest": a["manifest"], "plan": ROUND6["plan"], "id_map": ROUND6["id_map"]}]
    errs += [f"validator: {e}" for e in validate(out)]
    errs += [f"{f['id']}: prior record would change" for f, b in zip(out["features"], before) if canon(f) != b]
    errs += [f"{k}: would change" for k, v in blocks.items() if canon(out.get(k)) != v]
    if canon(out["round6_amendments"][:-1]) != prior_amends:
        errs.append("round6_amendments: an earlier entry would change")
    return (None, errs) if errs else (out, [])


def _amend6_manifest_text(plan: list[dict], a: dict, id_map) -> tuple[str | None, list[str], int]:
    records, errs = amend6_records(plan, [_mg(i) for i in range(1, a["base_count"] + 1)], a, id_map)
    if errs:
        return None, errs, 0
    return json.dumps(build_amend6_manifest(records, a), indent=2) + "\n", [], len(records)


def cmd_amend_round6(a) -> int:
    id_map = Path(a.id_map) if a.id_map else id_map_path()
    amendments = round6_amendments(id_map)
    plan = parse_spec()
    if a.write_manifest or a.check_manifest:
        if a.amendment is not None:
            chosen = [x for x in amendments if x["name"] == a.amendment]
            if not chosen:
                print(f"REFUSED Round 6 amendment {a.amendment} is not in the id map ("
                      f"{', '.join(x['name'] for x in amendments) or 'none'})")
                return 1
        elif a.check_manifest:
            chosen = amendments  # every amendment manifest
        else:
            target, errs = select_amendment(load(), None, amendments)
            for e in errs:
                print("REFUSED", e, "(name one with --amendment to rewrite its manifest)")
            if errs:
                return 1
            chosen = [target]
        if not chosen:
            print("REFUSED the Round 6 id map declares no amendment")
            return 1
        if a.manifest and len(chosen) != 1:
            print("REFUSED --manifest needs one amendment (--amendment NAME)")
            return 1
        rc = 0
        for am in chosen:
            man_path = Path(a.manifest) if a.manifest else ROOT / am["manifest"]
            text, errs, n = _amend6_manifest_text(plan, am, id_map)
            for e in errs:
                print("REFUSED", e)
            if errs:
                return 1
            if a.write_manifest:
                man_path.parent.mkdir(parents=True, exist_ok=True)
                man_path.write_text(text, encoding="utf-8", newline="\n")
                print(f"wrote {man_path} ({n} records)")
                continue
            try:
                cur = json.loads(man_path.read_text(encoding="utf-8"))
            except (OSError, ValueError) as e:
                print(f"STALE {man_path}: unreadable ({e})")
                rc = 1
                continue
            if canon(cur) != canon(json.loads(text)):
                print(f"STALE {man_path} differs from the plan; run `ledger.py amend-round6 --amendment {am['name']} "
                      "--write-manifest`")
                rc = 1
                continue
            print(f"amendment manifest up to date ({n} records)" if len(chosen) == 1 else
                  f"amendment manifest {am['name']} up to date ({n} records)")
        return rc
    d = load()
    target, errs = (select_amendment(d, a.amendment, amendments) if isinstance(d.get("round6"), dict)
                    and (newest_round(d) or 0) <= 6 else (None, []))
    manifest = None
    if not errs and target is not None:
        man_path = Path(a.manifest) if a.manifest else ROOT / target["manifest"]
        try:
            manifest = json.loads(man_path.read_text(encoding="utf-8"))
        except (OSError, ValueError) as e:
            print(f"REFUSED amendment manifest {man_path} unreadable ({e})")
            print("amend refused (1 problem(s)); nothing written")
            return 1
    rc, rev = git("rev-parse", "HEAD")
    out, errs = plan_amend6(d, plan, manifest, rev if rc == 0 and rev else "HEAD", a.amendment, amendments, id_map)
    if errs:
        for e in errs:
            print("REFUSED", e)
        print(f"amend refused ({len(errs)} problem(s)); nothing written")
        return 1
    am = next(x for x in amendments if x["name"] == out["round6_amendments"][-1]["name"])
    span = f"{am['first']}..{am['last']}"
    if a.dry_run:
        print(f"dry run: would append {len(am['ids'])} records ({span}) as Round 6 amendment {am['name']}; "
              "validator: 0 errors; nothing written")
        return 0
    save(out)
    print(f"amended round 6: {len(am['ids'])} records appended pending ({span}, amendment {am['name']}); "
          f"{am['base_count']} prior records unchanged")
    print("next: python -I scripts/feature_evidence.py; python scripts/ledger.py owner-review --write; "
          "ctest --preset windows-msvc-release -R governance.round6_migration")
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
    p.add_argument("--divergence"); p.add_argument("--note")
    p.add_argument("--reopen-owner", default=None, metavar="REASON",
                   help="owner override: allow moving a passed feature to another state (reason recorded as a note)")
    p.set_defaults(fn=cmd_set)
    p = sub.add_parser("wording", help="accept a wording-only spec/plan edit after the gate (FR/SC ids unchanged)")
    p.add_argument("id"); p.add_argument("--note", required=True); p.set_defaults(fn=cmd_wording)
    p = sub.add_parser("lint", help="MG-652: transition lint against an earlier ledger (file or git revision)")
    g = p.add_mutually_exclusive_group(); g.add_argument("--before", default=None); g.add_argument("--base", default="HEAD")
    p.add_argument("--from", dest="frm", type=int, default=ROUND6_FIRST); p.add_argument("--no-frozen", action="store_true")
    p.set_defaults(fn=cmd_lint)
    p = sub.add_parser("current"); p.add_argument("id"); p.set_defaults(fn=cmd_current)
    p = sub.add_parser("real"); p.add_argument("id"); p.add_argument("state"); p.add_argument("--note")
    p.add_argument("--evidence"); p.add_argument("--kind", default="real-audio-device"); p.set_defaults(fn=cmd_real)
    p = sub.add_parser("extend", help="MG-582: append the next round's planned records (lead only)")
    p.add_argument("--round", type=int, required=True); p.add_argument("--dry-run", action="store_true")
    p.add_argument("--baseline-rev", default="HEAD"); p.add_argument("--manifest", default=None)
    g = p.add_mutually_exclusive_group(); g.add_argument("--write-manifest", action="store_true")
    g.add_argument("--check-manifest", action="store_true"); p.set_defaults(fn=cmd_extend)
    p = sub.add_parser("amend-round4", help="MG-611: append one Round 4 owner amendment as a pending record (lead only)")
    p.add_argument("id"); p.add_argument("--dry-run", action="store_true"); p.set_defaults(fn=cmd_amend_round4)
    p = sub.add_parser("amend-round6", help="append the next Round 6 amendment of the id map as pending records (lead only)")
    p.add_argument("--amendment", default=None, metavar="NAME", help="default: the first amendment the ledger lacks")
    p.add_argument("--id-map", default=None, help="Round 6 id map (default: MG_ID_MAP_PATH or the repository copy)")
    p.add_argument("--dry-run", action="store_true"); p.add_argument("--manifest", default=None)
    g = p.add_mutually_exclusive_group(); g.add_argument("--write-manifest", action="store_true")
    g.add_argument("--check-manifest", action="store_true"); p.set_defaults(fn=cmd_amend_round6)
    p = sub.add_parser("owner-review", help="MG-146 owner-review report (print, --write or --check)")
    g = p.add_mutually_exclusive_group(); g.add_argument("--write", action="store_true"); g.add_argument("--check", action="store_true")
    p.set_defaults(fn=cmd_owner_review)
    a = ap.parse_args()
    return a.fn(a)


if __name__ == "__main__":
    sys.exit(main())
