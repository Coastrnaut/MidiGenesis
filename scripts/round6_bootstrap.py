#!/usr/bin/env python3
"""Round 6 bootstrap preparation (lead tooling ahead of the Round 6 tooling bootstrap feature). Standard library only.

Reads the research proposal docs/lab/round6/ledger-proposal.json (placeholder ids R6-NNN), assigns MG ids from
MG-644 in the proposal's `mg_order` (batch order), rewrites predecessors, and renders the Round 6 feature section in
the AutoCreator plan format that `scripts/ledger.py` parses (`### Phase — ...`, `#### MG-NNN — name`, one
`**Dependency:** ... **Spec slug:** ... **Scope:** ... **Acceptance:** ...` line). It never writes the repository
ledger or the active plan.

Commands:
  map [--proposal P] [--order mg_order|r6] [--id-map-out P]
        print the R6 -> MG mapping with its batch; refuse (exit 1) when a predecessor is not earlier, e.g. with
        `--order r6` (ids assigned by R6 number), which `ledger.py validate` would reject
  plan-section [--proposal P] --out P
        write the Round 6 plan section (feature entries only) for the Round 6 AutoCreator
  dry-run [--proposal P] [--ledger P] --workdir DIR
        copy the ledger and the active plan into DIR, append the plan section to the plan copy, apply the Round 6
        extend (ledger.plan_extend with a Round 6 configuration) to the ledger copy, then run
        `python -I scripts/ledger.py validate` with MG_LEDGER_PATH and MG_PLAN_PATH pointing at the copies

Round 6 amendments (after the extend; the 184 MG ids MG-644..MG-827 of the id map are frozen and never renumbered):
the proposal may gain features later (rp178: R6-252..R6-259; cpptools: R6-260 onward). `map` would renumber the frozen
ids, so the amendment mode keeps the frozen id map, appends the new R6 ids of each amendment of AMENDMENTS (in order,
one at a time; MG ids contiguous after MG-827 and after the previous amendment),
rewrites predecessors through the combined map and refuses a new entry whose predecessor is not an existing or
earlier amended MG id. A frozen entry whose proposal predecessors now name a later (amended) id keeps its frozen
predecessors; the dropped dependencies are reported as notes, never applied.
  amend-map [--proposal P] [--id-map P]
        print the amended R6 -> MG pairs and the deferred predecessors; refuse (exit 1) on any problem
  amend-section [--proposal P] [--id-map P] --out P
        write the amendment plan entries (AutoCreator plan format) to P
  amend-apply [--proposal P] [--id-map P] [--round6-plan P] [--plan P] [--amendment NAME]
        append one amendment (default: the first one the id map does not list; refused when an earlier one is not
        applied or it has no R6 ids in the proposal yet): its entries to round6-plan.md and the active plan (feature index rows, phase count row and
        section 7 entries) and the amendment pairs to id-map.json (existing entries byte-identical); refuse when
        any amended id is already present
  amend-dry-run [--ledger P] --workdir DIR [--amendment NAME] [--id-map P]
        copy the ledger and the active plan into DIR, apply `ledger.py amend-round6` to the copy (in process) and run
        `python -I scripts/ledger.py validate` on the copies
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SCRIPTS = ROOT / "scripts"
DEFAULT_PROPOSAL = ROOT / "docs" / "lab" / "round6" / "ledger-proposal.json"
EXPERIMENTS = ROOT / "docs" / "lab" / "round6" / "experiments-r6.md"
PROPOSAL_FORMAT = "midigenesis.round6.ledger_proposal"
FIRST = 644
BASELINE = 643
# Proposal-only keys (the proposal's own warning): not ledger record fields; kept in the id map instead.
PROPOSAL_ONLY = ("speckit_prompts", "paper_claims", "theme", "experiments", "evidence_expected", "files", "kind", "cost")
R6_ID = re.compile(r"R6-\d{3}")
MG_ID = re.compile(r"MG-\d{3}")


def text_sha256(path: Path) -> str:
    """sha256 of the committed text: line endings normalized to LF, so a Windows checkout with CRLF reproduces the
    hash git stores (MG-644: the freeze reference must not depend on the checkout)."""
    return hashlib.sha256(Path(path).read_bytes().replace(b"\r\n", b"\n")).hexdigest()


def mg(n: int) -> str:
    return f"MG-{n:03d}"


def load_proposal(path: Path) -> dict:
    return json.loads(Path(path).read_text(encoding="utf-8"))


def assign_ids(prop: dict, order: str = "mg_order", first: int = FIRST) -> tuple[dict, list[str]]:
    """R6 id -> MG id. `order` is "mg_order" (the proposal's batch order) or "r6" (R6 number order)."""
    errs = []
    feats = prop.get("features") or []
    ids = [f.get("id") for f in feats]
    bad = [i for i in ids if not isinstance(i, str) or not R6_ID.fullmatch(i)]
    if bad:
        errs.append(f"feature ids not of the form R6-NNN: {bad[:5]}")
    if len(set(ids)) != len(ids):
        errs.append("duplicate feature ids in the proposal")
    if prop.get("format") != PROPOSAL_FORMAT:
        errs.append(f"proposal format {prop.get('format')!r}, expected {PROPOSAL_FORMAT!r}")
    if prop.get("historical_count") != first - 1:
        errs.append(f"historical_count {prop.get('historical_count')!r}, expected {first - 1}")
    if prop.get("new_count") != len(feats):
        errs.append(f"new_count {prop.get('new_count')!r} but {len(feats)} features")
    if prop.get("cumulative_count") != first - 1 + len(feats):
        errs.append(f"cumulative_count {prop.get('cumulative_count')!r}, expected {first - 1 + len(feats)}")
    if order == "mg_order":
        seq = list(prop.get("mg_order") or [])
        if sorted(seq) != sorted(ids) or len(seq) != len(set(seq)):
            missing = sorted(set(ids) - set(seq))
            extra = sorted(set(seq) - set(ids))
            errs.append(f"mg_order must list every feature id exactly once (missing {missing[:5]}, unknown "
                        f"{extra[:5]}, {len(seq) - len(set(seq))} duplicates)")
            return {}, errs
    elif order == "r6":
        seq = sorted(ids, key=lambda i: int(i[3:]))
    else:
        return {}, [f"unknown order {order!r}"]
    return {r6: mg(first + k) for k, r6 in enumerate(seq)}, errs


def map_pred(p: str, mapping: dict, first: int = FIRST) -> str | None:
    if p in mapping:
        return mapping[p]
    if isinstance(p, str) and MG_ID.fullmatch(p) and int(p[3:]) < first:
        return p
    return None


def order_problems(prop: dict, mapping: dict, first: int = FIRST) -> list[str]:
    """Every predecessor must map to a known id earlier than the feature (ledger.py dependency rule)."""
    errs = []
    for f in prop.get("features") or []:
        me = mapping.get(f.get("id"))
        if me is None:
            continue
        for p in f.get("predecessors") or []:
            q = map_pred(p, mapping, first)
            if q is None:
                errs.append(f"{f['id']} ({me}): predecessor {p} unknown")
            elif int(q[3:]) >= int(me[3:]):
                errs.append(f"{f['id']} ({me}): predecessor {p} ({q}) not earlier")
    return errs


def batch_of(prop: dict) -> dict:
    return {i: b.get("index") for b in prop.get("batches") or [] for i in b.get("features") or []}


def plan_slug(r6_slug: str, mgid: str) -> str:
    base = re.sub(r"^r6-\d{3}-", "", str(r6_slug or ""))
    return f"mg-{mgid[3:]}-{base}"


def entries(prop: dict, mapping: dict) -> list[dict]:
    """Plan entries in MG order, shaped like ledger.parse_spec() output."""
    by = {f["id"]: f for f in prop.get("features") or []}
    out = []
    for r6, mgid in sorted(mapping.items(), key=lambda kv: kv[1]):
        f = by[r6]
        out.append({"id": mgid, "r6": r6, "name": str(f.get("name", "")).strip(), "phase": f.get("phase"),
                    "predecessors": [map_pred(p, mapping) for p in f.get("predecessors") or []],
                    "slug": plan_slug(f.get("slug"), mgid), "scope": str(f.get("scope", "")).strip(),
                    "acceptance": str(f.get("acceptance", "")).strip(), "speckit_prompts": f.get("speckit_prompts")})
    return out


def entry_problems(es: list[dict]) -> list[str]:
    """Text the plan grammar of ledger.parse_spec cannot carry."""
    errs = []
    for e in es:
        fid = e["id"]
        for k in ("name", "phase", "scope", "acceptance"):
            v = e.get(k)
            if not v or not str(v).strip():
                errs.append(f"{fid}: empty {k}")
            elif "\n" in str(v) or "\r" in str(v):
                errs.append(f"{fid}: {k} contains a line break")
        if "**Acceptance:**" in e["scope"] or "**Scope:**" in e["scope"]:
            errs.append(f"{fid}: scope contains a field marker")
        if not re.fullmatch(r"[a-z0-9-]+", e["slug"]):
            errs.append(f"{fid}: slug {e['slug']!r} is not [a-z0-9-]+")
        if None in e["predecessors"]:
            errs.append(f"{fid}: unmapped predecessor")
    return errs


def _period(s: str) -> str:
    return s if s.endswith(".") else s + "."


def render_section(es: list[dict], intros: dict | None = None) -> str:
    """`intros` (MG id -> paragraph) adds a paragraph right before that entry (after its phase heading), e.g. the
    provenance line of a Round 6 amendment."""
    L, phase = [], object()
    for e in es:
        if e["phase"] != phase:
            phase = e["phase"]
            L += [f"### Phase — {phase}", ""]
        if intros and e["id"] in intros:
            L += [intros[e["id"]], ""]
        deps = ", ".join(e["predecessors"]) or "none"
        L += [f"#### {e['id']} — {e['name']}", "",
              f"**Dependency:** {deps}. **Spec slug:** {e['slug']}. **Scope:** {_period(e['scope'])} "
              f"**Acceptance:** {_period(e['acceptance'])}", ""]
        ref = f"**Research id:** {e['r6']}."
        if e.get("speckit_prompts"):
            ref += f" **Spec Kit prompts:** {e['speckit_prompts']} (R6 ids resolve through the Round 6 id map)."
        L += [ref, ""]
    return "\n".join(L)


def round6_cfg(n_new: int) -> dict:
    """The Round 6 extend configuration (shape of ledger.ROUND5) the tooling bootstrap feature adds to ledger.py."""
    return {
        "round": 6, "first": FIRST, "last": FIRST + n_new - 1, "baseline_count": BASELINE,
        "plan": "docs/lab/engineering/autocreator.md",
        "historical_plan": "docs/lab/engineering/rounds/archive/autocreator-round5.md",
        "manifest": "docs/lab/engineering/rounds/round6/ledger-append.json",
        "owner_plan": "docs/lab/round6/round6-plan.md", "format": "midigenesis.round6.ledger_append_provenance",
        "requires": "round5", "audit": "ctest --preset windows-msvc-release -R governance.round6_migration",
        "scope_note": (f"Round 6 owner started after MG-643; the {BASELINE} prior records are preserved exactly as data "
                       f"(digest baseline_records_sha256 at baseline_revision); {n_new} new records appended pending "
                       "by `ledger.py extend --round 6` with MG ids assigned in the proposal's mg_order; never "
                       "re-append."),
    }


def record_diffs(prop: dict, mapping: dict, records: list[dict]) -> list[str]:
    """Fields where the ledger record built from the plan differs from the proposal record (after id mapping and
    stripping the proposal-only keys): schema notes for the lead, not refusals."""
    by = {f["id"]: f for f in prop.get("features") or []}
    inv = {v: k for k, v in mapping.items()}
    notes = []
    for r in records:
        p = dict(by[inv[r["id"]]])
        for k in PROPOSAL_ONLY:
            p.pop(k, None)
        p["id"] = r["id"]
        p["predecessors"] = [map_pred(x, mapping) for x in p.get("predecessors") or []]
        for k in sorted(set(p) | set(r)):
            if k in ("slug", "spec_path"):
                continue  # rewritten from R6 to MG numbering by design
            a, b = p.get(k), r.get(k)
            if isinstance(a, str) and isinstance(b, str) and a.rstrip(".") == b.rstrip("."):
                continue
            if json.dumps(a, sort_keys=True) != json.dumps(b, sort_keys=True):
                notes.append(f"{r['id']} ({inv[r['id']]}): {k} proposal {a!r} -> ledger {b!r}")
    return notes


def id_map(prop: dict, mapping: dict, experiments: Path | None = None) -> dict:
    """R6 -> MG map with batches, proposal-only keys and the sha256 of the preregistration (experiments-r6.md beside
    the proposal, else the repository copy) as the freeze reference."""
    bt = batch_of(prop)
    by = {f["id"]: f for f in prop.get("features") or []}
    exp = Path(experiments) if experiments else EXPERIMENTS
    sha = text_sha256(exp) if exp.is_file() else None
    return {"format": "midigenesis.round6.id_map", "first": mg(FIRST), "count": len(mapping),
            "experiments_r6_sha256": sha,
            "features": [{"r6": r6, "mg": m, "batch": bt.get(r6), "name": by[r6].get("name"),
                          **{k: by[r6][k] for k in PROPOSAL_ONLY if k in by[r6]}}
                         for r6, m in sorted(mapping.items(), key=lambda kv: kv[1])]}


def prepare(prop: dict, order: str = "mg_order") -> tuple[dict, list[dict], list[str]]:
    mapping, errs = assign_ids(prop, order)
    if not mapping:
        return {}, [], errs
    errs += order_problems(prop, mapping)
    es = entries(prop, mapping)
    errs += entry_problems(es)
    return mapping, es, errs


def _ledger_module():
    sys.path.insert(0, str(SCRIPTS))
    import ledger  # noqa: E402
    return ledger


def dry_run(prop: dict, ledger_path: Path, workdir: Path, plan_path: Path | None = None,
            experiments: Path | None = None) -> tuple[int, dict]:
    """Returns (exit code, report). Never touches the repository ledger or the active plan."""
    workdir = Path(workdir)
    workdir.mkdir(parents=True, exist_ok=True)
    rep = {"errors": [], "notes": []}
    mapping, es, errs = prepare(prop)
    if errs:
        rep["errors"] = errs
        return 1, rep
    plan_src = Path(plan_path) if plan_path else ROOT / "docs" / "lab" / "engineering" / "autocreator.md"
    plan_copy, ledger_copy = workdir / "autocreator-round6-dryrun.md", workdir / "ledger-round6-dryrun.json"
    section = render_section(es)
    base = plan_src.read_text(encoding="utf-8").replace("\r\n", "\n")
    # MG-644: once the active plan is the Round 6 plan it already holds the section; never append it twice
    text = base if f"#### {es[0]['id']} — " in base else base.rstrip("\n") + "\n\n" + section
    plan_copy.write_text(text, encoding="utf-8", newline="\n")
    (workdir / "round6-plan-section.md").write_text(section, encoding="utf-8", newline="\n")
    L = _ledger_module()
    saved = (L.SPEC, L.LEDGER)
    L.SPEC, L.LEDGER = plan_copy, ledger_copy  # in-process only; restored below
    try:
        cfg = round6_cfg(len(es))
        d = json.loads(Path(ledger_path).read_text(encoding="utf-8"))
        plan = L.parse_spec()
        records, errs = L.round_records(plan, [f["id"] for f in d["features"]], cfg)
        if errs:
            rep["errors"] = [f"plan: {e}" for e in errs]
            return 1, rep
        manifest = L.build_manifest(records, cfg)
        (workdir / "ledger-append-dryrun.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
        rc, head = L.git("rev-parse", "HEAD")
        out, errs = L.plan_extend(d, plan, manifest, head if rc == 0 else "HEAD", cfg)
        if errs:
            rep["errors"] = [f"extend: {e}" for e in errs]
            return 1, rep
    finally:
        L.SPEC, L.LEDGER = saved
    ledger_copy.write_text(json.dumps(out, indent=2) + "\n", encoding="utf-8")
    (workdir / "id-map-dryrun.json").write_text(json.dumps(id_map(prop, mapping, experiments), indent=2) + "\n",
                                                encoding="utf-8")
    rep["notes"] = record_diffs(prop, mapping, records)
    env = dict(os.environ, MG_LEDGER_PATH=str(ledger_copy), MG_PLAN_PATH=str(plan_copy))
    v = subprocess.run([sys.executable, "-I", str(SCRIPTS / "ledger.py"), "validate"], cwd=ROOT, env=env,
                       capture_output=True, text=True)
    rep.update(validate_rc=v.returncode, validate_out=(v.stdout + v.stderr).strip(), appended=len(records),
               span=f"{records[0]['id']}..{records[-1]['id']}", total=len(out["features"]))
    return (0 if v.returncode == 0 else 1), rep


# --- Round 6 amendments (MG ids fixed after the extend; the frozen id map is never renumbered) ------------------------
ID_MAP = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round6" / "id-map.json"
ROUND6_PLAN = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round6" / "round6-plan.md"
ACTIVE_PLAN = ROOT / "docs" / "lab" / "engineering" / "autocreator.md"
FROZEN_COUNT = 184  # MG-644..MG-827, appended by `ledger.py extend --round 6`
# In application order; each amendment's MG ids follow the previous ones without a gap. An amendment either fixes its
# R6 -> MG pairs ("map") or takes its R6 ids from the proposal: every R6 id from "r6_first" (default: the one after the
# previous amendment's last R6 id) up to "r6_last" (default: open, only for the last amendment), in R6 order (an id
# whose proposal predecessor is a later id of the same amendment moves right after it, r6_dependency_order), with MG
# ids continuing after the previous amendment. `amend-apply` writes one amendment at a time to the plan documents and
# the id map (whose `amendments` header then lists it); `python scripts/ledger.py amend-round6` appends it to the
# ledger. An applied open amendment is closed with "r6_last" before a later amendment is declared.
AMENDMENTS = (
    {"name": "rp178", "date": "2026-12-04",
     "provenance": ("research handoff RP-178 2026-12-04 (end-user bug audit, docs/lab/eng-support/bug-audit/); "
                    "owner request to fix end-user bugs"),
     "map": (("R6-252", "MG-828"), ("R6-253", "MG-829"), ("R6-254", "MG-830"), ("R6-255", "MG-831"),
             ("R6-256", "MG-832"), ("R6-257", "MG-833"), ("R6-258", "MG-834"), ("R6-259", "MG-835"))},
    {"name": "cpptools", "date": "2026-12-04",
     "provenance": ("owner approval 2026-12-04 of the C++/CMake tooling consolidation (research Round 6 plan block "
                    "A13, docs/lab/round6/prompts.md)")},
)


def _num(i: str) -> int:
    return int(str(i)[3:])


def r6_dependency_order(ids: list[str], prop: dict | None) -> list[str]:
    """`ids` in R6 order, except that an id whose proposal predecessor is a later id of the same list moves right after
    it (stable topological order: the lowest R6 id whose predecessors in the list are placed comes next), so every MG
    predecessor is earlier, as ledger.py requires. A cycle keeps the remaining ids in R6 order (refused later)."""
    preds = {f.get("id"): set(f.get("predecessors") or []) for f in (prop or {}).get("features") or []
             if isinstance(f, dict)}
    left, out = sorted(ids, key=_num), []
    while left:
        nxt = next((i for i in left if not (preds.get(i, set()) & set(left))), left[0])
        out.append(nxt)
        left.remove(nxt)
    return out


def resolve_amendments(prop: dict | None, amendments=AMENDMENTS) -> tuple[list[dict], list[str]]:
    """Each amendment with its R6 -> MG pairs ("map"): fixed pairs as declared; an open amendment takes the proposal's
    R6 ids of its range in R6 dependency order (none while research has not delivered them), MG ids following the previous
    amendment's last MG id."""
    out, errs = [], []
    prev_r6, nxt = 0, FIRST + FROZEN_COUNT
    pids = sorted({f.get("id") for f in (prop or {}).get("features") or []
                   if isinstance(f, dict) and isinstance(f.get("id"), str) and R6_ID.fullmatch(f["id"])}, key=_num)
    for k, a in enumerate(amendments):
        if a.get("map") is not None:
            pairs = tuple(tuple(p) for p in a["map"])
        else:
            if prop is None:
                errs.append(f"amendment {a['name']}: its R6 ids come from the proposal, none given")
            lo = _num(a["r6_first"]) if a.get("r6_first") else prev_r6 + 1
            hi = _num(a["r6_last"]) if a.get("r6_last") else None
            if hi is None and k != len(amendments) - 1 and amendments is AMENDMENTS:
                errs.append(f"amendment {a['name']}: open R6 range but a later amendment follows; close it with "
                            "r6_last")
            sel = r6_dependency_order([i for i in pids if _num(i) >= lo and (hi is None or _num(i) <= hi)], prop)
            pairs = tuple((r6, mg(nxt + j)) for j, r6 in enumerate(sel))
        out.append({**a, "map": pairs})
        if pairs:
            prev_r6 = max(prev_r6, max(_num(r6) for r6, _m in pairs))
            nxt = max(nxt, _num(pairs[-1][1]) + 1)
    return out, errs


def _default_proposal() -> dict | None:
    try:
        return load_proposal(DEFAULT_PROPOSAL)
    except (OSError, ValueError):
        return None


def _resolved(amendments, prop: dict | None) -> list[dict]:
    if prop is None and any(a.get("map") is None for a in amendments):
        prop = _default_proposal()
    return resolve_amendments(prop, amendments)[0]


def amendment_pairs(amendments=AMENDMENTS, prop: dict | None = None) -> list[tuple[str, str]]:
    """R6 -> MG pairs of the amendments, in order (open ones resolved from `prop`, default the repository proposal)."""
    return [tuple(p) for a in _resolved(amendments, prop) for p in a["map"]]


def amendment_intros(amendments=AMENDMENTS, prop: dict | None = None) -> dict:
    """MG id of each amendment's first entry -> its provenance paragraph in the plan documents."""
    out = {}
    for a in _resolved(amendments, prop):
        ids = [m for _r6, m in a["map"]]
        if not ids:
            continue
        out[ids[0]] = (f"Round 6 amendment {a['name']} ({ids[0]}..{ids[-1]}): {a['provenance']}. MG ids fixed after "
                       f"the extend, MG-{FIRST}..{mg(FIRST + FROZEN_COUNT - 1)} never renumbered; appended to the "
                       "ledger by `python scripts/ledger.py amend-round6`.")
    return out


def applied_amendments(id_map: dict, amendments=AMENDMENTS) -> tuple[list[dict], list[str]]:
    """The declared amendments the id map's `amendments` header lists (a prefix of `amendments`, in order)."""
    names = [h.get("name") for h in id_map.get("amendments") or [] if isinstance(h, dict)]
    declared = [a["name"] for a in amendments]
    errs = []
    if names != declared[:len(names)]:
        errs.append(f"id map amendments {names} are not the first of round6_bootstrap.AMENDMENTS {declared} in order")
    return [a for a in amendments if a["name"] in names], errs


def frozen_mapping(id_map: dict, amendments=AMENDMENTS, prop: dict | None = None) -> tuple[dict, list[str]]:
    """The extend's R6 -> MG pairs of the id map (every entry that is not an amendment pair)."""
    amended = {r6 for r6, _m in amendment_pairs(amendments, prop)}
    feats = [e for e in id_map.get("features") or [] if isinstance(e, dict)]
    frozen = {e.get("r6"): e.get("mg") for e in feats if e.get("r6") not in amended}
    errs = []
    if len(frozen) != sum(1 for e in feats if e.get("r6") not in amended):
        errs.append("frozen id map: an R6 id appears twice")
    want = [mg(n) for n in range(FIRST, FIRST + FROZEN_COUNT)]
    if sorted(frozen.values(), key=str) != want:
        errs.append(f"frozen id map: MG ids are not {want[0]}..{want[-1]} once each ({len(frozen)} entries)")
    return frozen, errs


def _pending_hint(r6: str, prop: dict, applied: set) -> str:
    """Why a proposal R6 id has no MG id yet: it belongs to a declared amendment that is not applied."""
    for a in resolve_amendments(prop, AMENDMENTS)[0]:
        if a["name"] not in applied and any(x == r6 for x, _m in a["map"]):
            return (f"; it belongs to amendment {a['name']}, declared in round6_bootstrap.AMENDMENTS but not applied: "
                    f"run `python -I scripts/round6_bootstrap.py amend-apply --amendment {a['name']}`")
    return ""


def assign_amended(prop: dict, id_map: dict, amendments=None) -> tuple[dict, list[str]]:
    """Frozen id map plus the amendment pairs (default: the amendments the id map lists as applied); every proposal R6
    id must be mapped exactly once."""
    errs = []
    if amendments is None:
        amendments, errs = applied_amendments(id_map)
    resolved, rerrs = resolve_amendments(prop, amendments)
    errs += rerrs
    mapping, ferrs = frozen_mapping(id_map, resolved, prop)
    errs += ferrs
    feats = prop.get("features") or []
    ids = [f.get("id") for f in feats]
    if prop.get("format") != PROPOSAL_FORMAT:
        errs.append(f"proposal format {prop.get('format')!r}, expected {PROPOSAL_FORMAT!r}")
    if prop.get("historical_count") != BASELINE:
        errs.append(f"historical_count {prop.get('historical_count')!r}, expected {BASELINE}")
    if prop.get("new_count") != len(feats) or prop.get("cumulative_count") != BASELINE + len(feats):
        errs.append(f"new_count/cumulative_count {prop.get('new_count')!r}/{prop.get('cumulative_count')!r} but "
                    f"{len(feats)} features")
    if len(set(ids)) != len(ids):
        errs.append("duplicate feature ids in the proposal")
    nxt = FIRST + FROZEN_COUNT
    for a in resolved:
        for r6, m in a["map"]:
            if r6 in mapping:
                errs.append(f"amendment {a['name']}: {r6} is already mapped to {mapping[r6]}")
                continue
            if m != mg(nxt):
                errs.append(f"amendment {a['name']}: {r6} -> {m}, expected {mg(nxt)} (amended ids follow "
                            f"{mg(nxt - 1)} without a gap)")
            mapping[r6] = m
            nxt += 1
    applied = {a["name"] for a in amendments}
    for r6 in [i for i in ids if i not in mapping]:
        errs.append(f"proposal R6 id {r6} has no MG id (neither in the frozen id map nor in an applied amendment"
                    f"{_pending_hint(r6, prop, applied)})")
    for r6 in sorted(set(mapping) - set(ids), key=str):
        errs.append(f"{r6} ({mapping[r6]}) is not in the proposal")
    return mapping, errs


def amended_order(prop: dict, mapping: dict, amendments=AMENDMENTS) -> tuple[list[str], list[str]]:
    """(refusals, deferred notes). An amended entry's predecessor must be an existing or earlier amended MG id; a
    frozen or earlier amended entry's predecessor that now maps to a later id is deferred (the existing record keeps
    its predecessors)."""
    group = {r6: k for k, a in enumerate(_resolved(amendments, prop)) for r6, _m in a["map"]}
    errs, deferred = [], []
    for f in prop.get("features") or []:
        me = mapping.get(f.get("id"))
        if me is None:
            continue
        for p in f.get("predecessors") or []:
            q = map_pred(p, mapping)
            if q is None:
                errs.append(f"{f['id']} ({me}): predecessor {p} unknown")
            elif _num(q) >= _num(me):
                if f["id"] in group and group.get(p, -1) <= group[f["id"]]:
                    errs.append(f"{f['id']} ({me}): predecessor {p} ({q}) is not an existing or earlier amended "
                                "MG id")
                else:
                    deferred.append(f"{f['id']} ({me}): proposal predecessor {p} ({q}) is later; the existing entry "
                                    "keeps its predecessors (dependency not applied)")
    return errs, deferred


def prepare_amended(prop: dict, id_map: dict, amendments=None) -> tuple[dict, list[dict], list[str], list[str]]:
    """(mapping, plan entries of every mapped feature in MG order, deferred notes, refusals). `amendments` defaults to
    the ones the id map lists as applied."""
    errs = []
    if amendments is None:
        amendments, errs = applied_amendments(id_map)
    mapping, aerrs = assign_amended(prop, id_map, amendments)
    errs += aerrs
    if errs:
        return mapping, [], [], errs
    order_errs, deferred = amended_order(prop, mapping, amendments)
    errs += order_errs
    es = entries(prop, mapping)
    for e in es:  # frozen entries: drop the deferred (later) predecessors
        e["predecessors"] = [p for p in e["predecessors"] if p is None or _num(p) < _num(e["id"])]
    errs += entry_problems(es)
    return mapping, es, deferred, errs


def amendment_entries(es: list[dict], amendments=AMENDMENTS, prop: dict | None = None) -> list[dict]:
    new = {m for _r6, m in amendment_pairs(amendments, prop)}
    return [e for e in es if e["id"] in new]


def amended_id_map(id_map: dict, prop: dict, amendments=None) -> dict:
    """The id map with the amendment pairs appended (existing entries unchanged) and an `amendments` header listing
    `amendments` (default: the ones the id map already lists)."""
    if amendments is None:
        amendments = applied_amendments(id_map)[0]
    resolved = [a for a in _resolved(amendments, prop) if a["map"]]
    bt = batch_of(prop)
    by = {f["id"]: f for f in prop.get("features") or []}
    out = {k: v for k, v in id_map.items() if k != "features"}
    feats = list(id_map.get("features") or [])
    have = {e.get("r6") for e in feats if isinstance(e, dict)}
    for a in resolved:
        for r6, m in a["map"]:
            if r6 not in have:
                feats.append({"r6": r6, "mg": m, "batch": bt.get(r6), "name": by[r6].get("name"),
                              **{k: by[r6][k] for k in PROPOSAL_ONLY if k in by[r6]}})
    out["count"] = len(feats)
    out["frozen_count"] = FROZEN_COUNT
    out["amendments"] = [{"name": a["name"], "date": a["date"], "provenance": a["provenance"],
                          "first": a["map"][0][1], "last": a["map"][-1][1], "count": len(a["map"])}
                         for a in resolved]
    out["features"] = feats
    return out


def _lf(path: Path) -> str:
    return Path(path).read_text(encoding="utf-8").replace("\r\n", "\n")


def insert_index_rows(text: str, es: list[dict]) -> tuple[str, list[str]]:
    """Active plan section 6: one `| MG-NNN | name | pending |` row per amended entry after the last index row, and
    the phase count row (added, or its count raised)."""
    i6, i7 = text.find("\n## 6. "), text.find("\n## 7. ")
    if i6 < 0 or i7 < i6:
        return text, ["active plan: sections 6 and 7 not found"]
    head, sec, tail = text[:i6], text[i6:i7], text[i7:]
    lines = sec.split("\n")
    rows = [k for k, l in enumerate(lines) if re.match(r"^\| MG-\d{3} \| .+ \| \w+ \|\s*$", l)]
    if not rows:
        return text, ["active plan: feature index has no rows"]
    lines[rows[-1] + 1:rows[-1] + 1] = [f"| {e['id']} | {e['name']} | pending |" for e in es]
    count_re = re.compile(r"^\| ([^|]+?) \| (\d+) \|\s*$")
    for phase in dict.fromkeys(e["phase"] for e in es):
        n = sum(1 for e in es if e["phase"] == phase)
        counts = [k for k, l in enumerate(lines) if count_re.match(l) and not l.startswith("| Total |")]
        hit = next((k for k in counts if lines[k].startswith(f"| {phase} | ")), None)
        if hit is not None:
            lines[hit] = f"| {phase} | {int(lines[hit].split('|')[2]) + n} |"
        elif counts:
            lines.insert(counts[-1] + 1, f"| {phase} | {n} |")
    total = next((k for k, l in enumerate(lines) if l.startswith("| Total |") and count_re.match(l)), None)
    if total is not None:  # the Total row of the phase count table is the sum of its rows
        lines[total] = "| Total | " + str(sum(int(count_re.match(l).group(2)) for l in lines
                                              if count_re.match(l) and not l.startswith("| Total |"))) + " |"
    return head + "\n".join(lines) + tail, []


def apply_amendment(prop: dict, id_map_path: Path, round6_plan: Path, active_plan: Path,
                    amendments=AMENDMENTS, name: str | None = None) -> tuple[list[str], list[str]]:
    """Append one amendment (`name`, default the first one the id map does not list) to the two plan documents and the
    id map. Refused when it is unknown, already applied, has no R6 ids in the proposal, or an earlier amendment is not
    applied. Returns (written paths, refusals)."""
    id_map = json.loads(Path(id_map_path).read_text(encoding="utf-8"))
    applied, errs = applied_amendments(id_map, amendments)
    if errs:
        return [], errs
    done = {a["name"] for a in applied}
    resolved, rerrs = resolve_amendments(prop, amendments)
    if rerrs:
        return [], rerrs

    def already(a):
        return f"amendment {a['name']} already applied ({a['map'][0][1] if a['map'] else 'id map header'} already in " \
               "the id map)"
    if name is None:
        target = next((a for a in resolved if a["name"] not in done), None)
        if target is None or not target["map"]:
            errs = [already(a) for a in resolved if a["name"] in done]
            if target is not None:
                errs.append(f"amendment {target['name']} has no R6 ids in the proposal yet")
            elif not errs:
                errs.append("round6_bootstrap.AMENDMENTS declares no amendment")
            return [], errs
    else:
        target = next((a for a in resolved if a["name"] == name), None)
        if target is None:
            return [], [f"amendment {name} is not declared in round6_bootstrap.AMENDMENTS "
                        f"({', '.join(a['name'] for a in resolved)})"]
        if name in done:
            return [], [already(target)]
        missing = [a["name"] for a in resolved[:resolved.index(target)] if a["name"] not in done]
        if missing:
            return [], [f"amendment {m} is not applied; amendments apply in order ({', '.join(a['name'] for a in resolved)})"
                        for m in missing]
        if not target["map"]:
            return [], [f"amendment {name} has no R6 ids in the proposal yet"]
    use = [a for a in amendments if a["name"] in done or a["name"] == target["name"]]
    _mapping, es, _deferred, errs = prepare_amended(prop, id_map, use)
    if errs:
        return [], errs
    new = amendment_entries(es, [target], prop)
    own, act = _lf(round6_plan), _lf(active_plan)
    for e in new:
        for label, text in (("round6-plan.md", own), ("active plan", act)):
            if f"#### {e['id']} — " in text or f"| {e['id']} |" in text:
                errs.append(f"{e['id']} already in the {label}")
        if any(x.get("r6") == e["r6"] or x.get("mg") == e["id"] for x in id_map.get("features") or []):
            errs.append(f"{e['id']} ({e['r6']}) already in the id map")
    if errs:
        return [], errs
    section = render_section(new, amendment_intros([target], prop))
    act, errs = insert_index_rows(act, new)
    if errs:
        return [], errs
    Path(round6_plan).write_text(own.rstrip("\n") + "\n\n" + section, encoding="utf-8", newline="\n")
    Path(active_plan).write_text(act.rstrip("\n") + "\n\n" + section, encoding="utf-8", newline="\n")
    Path(id_map_path).write_text(json.dumps(amended_id_map(id_map, prop, use), indent=2) + "\n",
                                 encoding="utf-8", newline="\n")
    return [str(round6_plan), str(active_plan), str(id_map_path)], []


def amend_dry_run(ledger_path: Path, workdir: Path, plan_path: Path | None = None,
                  manifest_path: Path | None = None, name: str | None = None,
                  id_map_path: Path | None = None) -> tuple[int, dict]:
    """`ledger.py amend-round6` on copies of the ledger and the active plan, then `ledger.py validate` on them."""
    import shutil
    workdir = Path(workdir)
    workdir.mkdir(parents=True, exist_ok=True)
    plan_copy, ledger_copy = workdir / "autocreator-amend-dryrun.md", workdir / "ledger-amend-dryrun.json"
    shutil.copyfile(Path(plan_path) if plan_path else ACTIVE_PLAN, plan_copy)
    shutil.copyfile(ledger_path, ledger_copy)
    env = dict(os.environ, MG_LEDGER_PATH=str(ledger_copy), MG_PLAN_PATH=str(plan_copy))
    if id_map_path:
        env["MG_ID_MAP_PATH"] = str(id_map_path)
    cmd = [sys.executable, "-I", str(SCRIPTS / "ledger.py"), "amend-round6"]
    if manifest_path:
        cmd += ["--manifest", str(manifest_path)]
    if name:
        cmd += ["--amendment", name]
    a = subprocess.run(cmd, cwd=ROOT, env=env, capture_output=True, text=True)
    rep = {"amend_rc": a.returncode, "amend_out": (a.stdout + a.stderr).strip()}
    if a.returncode:
        return 1, rep
    v = subprocess.run([sys.executable, "-I", str(SCRIPTS / "ledger.py"), "validate"], cwd=ROOT, env=env,
                       capture_output=True, text=True)
    d = json.loads(ledger_copy.read_text(encoding="utf-8"))
    rep.update(validate_rc=v.returncode, validate_out=(v.stdout + v.stderr).strip(), total=len(d["features"]))
    return (0 if v.returncode == 0 else 1), rep


def beside(proposal: str) -> Path | None:
    p = Path(proposal).parent / "experiments-r6.md"
    return p if p.is_file() else None


def cmd_map(a) -> int:
    prop = load_proposal(a.proposal)
    mapping, _es, errs = prepare(prop, a.order)
    bt = batch_of(prop)
    for r6, m in sorted(mapping.items(), key=lambda kv: kv[1]):
        print(f"{r6}\t{m}\tbatch {bt.get(r6)}")
    if errs:
        for e in errs:
            print("REFUSED", e)
        print(f"map refused ({len(errs)} problem(s)) with order {a.order}")
        return 1
    if a.id_map_out:
        Path(a.id_map_out).write_text(json.dumps(id_map(prop, mapping, beside(a.proposal)), indent=2) + "\n", encoding="utf-8")
    print(f"mapped {len(mapping)} features {mg(FIRST)}..{mg(FIRST + len(mapping) - 1)} in {a.order}; every "
          "predecessor earlier")
    return 0


def cmd_plan_section(a) -> int:
    mapping, es, errs = prepare(load_proposal(a.proposal))
    if errs:
        for e in errs:
            print("REFUSED", e)
        return 1
    head = ("# Round 6 feature entries with MG ids\n\n"
            f"Generated by `python -I scripts/round6_bootstrap.py plan-section` from {Path(a.proposal).name} "
            f"(sha256 {text_sha256(Path(a.proposal))} over LF text); MG ids assigned in the proposal's mg_order. The research "
            "plan, prompts and preregistration stay in docs/lab/round6/. Regenerate, never hand-edit.\n\n")
    Path(a.out).parent.mkdir(parents=True, exist_ok=True)
    Path(a.out).write_text(head + render_section(es), encoding="utf-8", newline="\n")
    print(f"wrote {a.out} ({len(es)} entries)")
    return 0


def _retired(successor: str) -> int:
    """MG-870 retired scripts/ledger.py, which this subcommand ran; MG-873 retires this script."""
    print(f"REFUSED this subcommand ran scripts/ledger.py, retired by MG-870; use `{successor}`")
    return 2


def cmd_dry_run(a) -> int:
    return _retired("mg_ledger round bootstrap dry-run --workdir DIR")
    rc, rep = dry_run(load_proposal(a.proposal), Path(a.ledger), Path(a.workdir), experiments=beside(a.proposal))
    for e in rep["errors"]:
        print("REFUSED", e)
    for n in rep["notes"]:
        print("NOTE", n)
    if "validate_out" in rep:
        print(f"dry run: appended {rep['appended']} records ({rep['span']}), ledger copy holds {rep['total']}")
        print("validate:", rep["validate_out"])
    print("dry run OK" if rc == 0 else "dry run FAILED")
    return rc


def _amend_prepare(a):
    """Preview of every declared amendment (applied or not) through the frozen id map."""
    prop = load_proposal(a.proposal)
    id_map = json.loads(Path(a.id_map).read_text(encoding="utf-8"))
    return (prop, id_map) + prepare_amended(prop, id_map, AMENDMENTS)


def cmd_amend_map(a) -> int:
    prop, _m, mapping, es, deferred, errs = _amend_prepare(a)
    bt = batch_of(prop)
    pairs = amendment_pairs(AMENDMENTS, prop)
    for r6, m in pairs:
        print(f"{r6}\t{m}\tbatch {bt.get(r6)}")
    for n in deferred:
        print("DEFERRED", n)
    if errs:
        for e in errs:
            print("REFUSED", e)
        print(f"amend map refused ({len(errs)} problem(s))")
        return 1
    print(f"amended {len(pairs)} features {pairs[0][1]}..{pairs[-1][1]} after the frozen {FROZEN_COUNT} "
          f"({len(mapping)} mapped); every amended predecessor is an existing or earlier amended MG id")
    return 0


def cmd_amend_section(a) -> int:
    _p, _m, _mapping, es, _deferred, errs = _amend_prepare(a)
    if errs:
        for e in errs:
            print("REFUSED", e)
        return 1
    prop = _p
    new = amendment_entries(es, AMENDMENTS, prop)
    Path(a.out).parent.mkdir(parents=True, exist_ok=True)
    Path(a.out).write_text(render_section(new, amendment_intros(AMENDMENTS, prop)), encoding="utf-8", newline="\n")
    print(f"wrote {a.out} ({len(new)} entries)")
    return 0


def cmd_amend_apply(a) -> int:
    written, errs = apply_amendment(load_proposal(a.proposal), Path(a.id_map), Path(a.round6_plan), Path(a.plan),
                                    name=a.amendment)
    for e in errs:
        print("REFUSED", e)
    if errs:
        print(f"amend apply refused ({len(errs)} problem(s)); nothing written")
        return 1
    for w in written:
        print("wrote", w)
    return 0


def cmd_amend_dry_run(a) -> int:
    return _retired("mg_ledger round amend dry-run --workdir DIR")
    rc, rep = amend_dry_run(Path(a.ledger), Path(a.workdir), manifest_path=a.manifest, name=a.amendment,
                            id_map_path=a.id_map)
    print("amend-round6:", rep["amend_out"])
    if "validate_out" in rep:
        print(f"dry run: ledger copy holds {rep['total']} records")
        print("validate:", rep["validate_out"])
    print("amend dry run OK" if rc == 0 else "amend dry run FAILED")
    return rc


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name, fn in (("amend-map", cmd_amend_map), ("amend-section", cmd_amend_section),
                     ("amend-apply", cmd_amend_apply)):
        p = sub.add_parser(name); p.add_argument("--proposal", default=str(DEFAULT_PROPOSAL))
        p.add_argument("--id-map", default=str(ID_MAP)); p.set_defaults(fn=fn)
        if name == "amend-section":
            p.add_argument("--out", required=True)
        if name == "amend-apply":
            p.add_argument("--round6-plan", default=str(ROUND6_PLAN)); p.add_argument("--plan", default=str(ACTIVE_PLAN))
            p.add_argument("--amendment", default=None, metavar="NAME",
                           help="default: the first declared amendment the id map does not list")
    p = sub.add_parser("amend-dry-run"); p.add_argument("--ledger", default=str(ROOT / ".autonomy" / "ledger.json"))
    p.add_argument("--workdir", required=True); p.add_argument("--manifest", default=None)
    p.add_argument("--amendment", default=None); p.add_argument("--id-map", default=None)
    p.set_defaults(fn=cmd_amend_dry_run)
    p = sub.add_parser("map"); p.add_argument("--proposal", default=str(DEFAULT_PROPOSAL))
    p.add_argument("--order", choices=("mg_order", "r6"), default="mg_order"); p.add_argument("--id-map-out")
    p.set_defaults(fn=cmd_map)
    p = sub.add_parser("plan-section"); p.add_argument("--proposal", default=str(DEFAULT_PROPOSAL))
    p.add_argument("--out", required=True); p.set_defaults(fn=cmd_plan_section)
    p = sub.add_parser("dry-run"); p.add_argument("--proposal", default=str(DEFAULT_PROPOSAL))
    p.add_argument("--ledger", default=str(ROOT / ".autonomy" / "ledger.json")); p.add_argument("--workdir", required=True)
    p.set_defaults(fn=cmd_dry_run)
    a = ap.parse_args()
    return a.fn(a)


if __name__ == "__main__":
    sys.exit(main())
