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


def render_section(es: list[dict]) -> str:
    L, phase = [], object()
    for e in es:
        if e["phase"] != phase:
            phase = e["phase"]
            L += [f"### Phase — {phase}", ""]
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
        "requires": "round5", "audit": "round6_migration_check.py",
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


def cmd_dry_run(a) -> int:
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


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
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
