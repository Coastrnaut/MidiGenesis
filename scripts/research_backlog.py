#!/usr/bin/env python3
"""MG-290: check (and extract the measurements of) the round-2 research backlog docs/lab/engineering/research/round2-backlog.json.

Usage:
  python -I scripts/research_backlog.py check [--file PATH] [--root DIR]
  python -I scripts/research_backlog.py extract --before REV [--file PATH] [--root DIR]

check: schema, required fields, allowed values, evidence paths (and JSON pointers into JSON evidence), source ids
against docs/lab/engineering/research/register/, status rules, and for every iteration record: the recorded "after" summaries
must equal summaries recomputed from the committed benchmark and validity reports; the "before" summaries must
equal those recomputed from the reports at before_revision when git can read that revision (otherwise the
before-check is reported as skipped, never as passed).
extract: rewrites the benchmark/validity blocks of the LAST iteration record from REV (before) and the working tree
(after). It never edits backlog items.
Exit 0 valid, 1 violations (one 'ERROR ...' line each), 2 unreadable input. Never touches the network; never reads
the sealed holdout prompts or any human data.
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from source_register import load_register  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
BACKLOG = Path("docs/lab/engineering/research/round2-backlog.json")
BENCH = "docs/lab/engineering/benchmarks/round2-comparative-tuning.json"
VALIDITY = "docs/lab/engineering/metrics-studies/validity-study.json"
SOURCES = Path("docs/lab/engineering/research/register")
SCHEMA = "midigenesis.research_backlog"
DATA_STATEMENT = "tuning set only; no holdout; no human data"
STATUSES = {"open", "fixed", "reported", "owner-blocked", "rejected"}
SCOPES = {"in-scope", "needs-off-limits-module", "owner-blocked"}
PRIORITIES = {"P1", "P2", "P3"}
ITEM_TEXT = ("title", "finding", "hypothesis", "counterevidence", "planned_change", "module", "next_experiment")
ID_RE = re.compile(r"^RB-\d{3}$")
IT_RE = re.compile(r"^IT-\d+$")
MG_RE = re.compile(r"^MG-\d{3}$")
REV_RE = re.compile(r"^[0-9a-f]{7,40}$")
FORBIDDEN_PATHS = ("docs/lab/engineering/protocol/prompts/holdout",)


def _text(v):
    return isinstance(v, str) and v.strip() != ""


def resolve_pointer(doc, pointer):
    cur = doc
    for raw in pointer.split("/")[1:]:
        tok = raw.replace("~1", "/").replace("~0", "~")
        if isinstance(cur, list):
            if not tok.isdigit() or int(tok) >= len(cur):
                raise KeyError(pointer)
            cur = cur[int(tok)]
        elif isinstance(cur, dict):
            if tok not in cur:
                raise KeyError(pointer)
            cur = cur[tok]
        else:
            raise KeyError(pointer)
    return cur


# ---------------- summaries (the reproducible measurement extract) ----------------

def bench_summary(rep):
    comps = []
    for c in rep.get("comparisons", []):
        row = {"comparison": c["comparison"], "outcome": c["outcome"], "run": bool(c["run"]),
               "pairs": c["pairs"], "excluded": c["excluded_pairs"]}
        if c["run"]:
            row.update({"mean_difference": c["mean_difference"], "r": c["rank_biserial"], "ci95": c["ci95"],
                        "p": c["p"]})
            row["holm"] = ("rejected" if c["holm_rejected"] else "not rejected") if c["primary"] else "exploratory"
        else:
            row["holm"] = "not run"
        comps.append(row)
    failed, form_failures = {}, 0
    for cell in rep.get("cells", []):
        arm = cell["arm"]
        failed.setdefault(arm, 0)
        if cell.get("status") != "ok":
            failed[arm] += 1
            if "gen.unknown_form" in cell.get("error", ""):
                form_failures += 1
    unknown = {}
    for cell in rep.get("cells", []):
        if cell.get("status") != "ok":
            continue
        for o, v in cell.get("outcomes", {}).items():
            key = f"{cell['arm']}.{o}"
            unknown.setdefault(key, 0)
            if v is None:
                unknown[key] += 1
    return {"cells": len(rep.get("cells", [])), "failed_cells": dict(sorted(failed.items())),
            "form_lookup_failures": form_failures,
            "unknown_outcomes": {k: v for k, v in sorted(unknown.items()) if v},
            "comparisons": comps}


def validity_summary(rep):
    return {"failure_count": rep["failure_count"],
            "known_groups": {k["metric"]: k["verdict"] for k in rep["known_groups"]},
            "gaming": {g["metric"]: g["flag"] for g in rep["gaming"]},
            "rank_stability": [{"outcome": r["outcome"], "arms": r["arms"], "ranking": r.get("ranking", []),
                                "cases": r.get("cases", 0),
                                "seed_agreement": r.get("mean_seed_rank_agreement"),
                                "bootstrap_agreement": r.get("bootstrap_agreement")} for r in rep["rank_stability"]]}


def load_current(root, rel):
    return json.loads((root / rel).read_text(encoding="utf-8"))


def load_at(root, rev, rel):
    try:
        out = subprocess.run(["git", "-C", str(root), "show", f"{rev}:{rel}"], capture_output=True, timeout=60)
    except (OSError, subprocess.SubprocessError):
        return None
    if out.returncode != 0:
        return None
    return json.loads(out.stdout.decode("utf-8"))


def measurements(bench, validity):
    return {"benchmark": bench_summary(bench), "validity": validity_summary(validity)}


# ---------------- validation ----------------

def check_items(data, root, source_ids, iteration_ids):
    errs = []
    items = data.get("items")
    if not isinstance(items, list) or not items:
        return ["ERROR items: must be a non-empty list"]
    seen = set()
    for i, it in enumerate(items):
        where = f"items[{i}]"
        if not isinstance(it, dict):
            errs.append(f"ERROR {where}: must be an object")
            continue
        iid = it.get("id")
        if not isinstance(iid, str) or not ID_RE.match(iid):
            errs.append(f"ERROR {where}.id: must match RB-NNN")
        elif iid in seen:
            errs.append(f"ERROR {iid}: duplicate id")
        else:
            seen.add(iid)
            where = iid
        for f in ITEM_TEXT:
            if not _text(it.get(f)):
                errs.append(f"ERROR {where}.{f}: required non-empty text")
        if not isinstance(it.get("origin"), str) or not MG_RE.match(it["origin"]):
            errs.append(f"ERROR {where}.origin: must be MG-NNN")
        if it.get("priority") not in PRIORITIES:
            errs.append(f"ERROR {where}.priority: must be one of {sorted(PRIORITIES)}")
        if it.get("status") not in STATUSES:
            errs.append(f"ERROR {where}.status: unknown status {it.get('status')!r}")
        if it.get("scope") not in SCOPES:
            errs.append(f"ERROR {where}.scope: unknown scope {it.get('scope')!r}")
        st = it.get("status")
        if st == "fixed":
            if it.get("iteration") not in iteration_ids:
                errs.append(f"ERROR {where}: status fixed needs 'iteration' naming an iteration record with before/after values")
        if st == "reported" and it.get("scope") != "needs-off-limits-module":
            errs.append(f"ERROR {where}: status reported needs scope needs-off-limits-module")
        if st == "owner-blocked" and it.get("scope") != "owner-blocked":
            errs.append(f"ERROR {where}: status owner-blocked needs scope owner-blocked")
        if "iteration" in it and it["iteration"] not in iteration_ids:
            errs.append(f"ERROR {where}.iteration: unknown iteration {it['iteration']!r}")
        ev = it.get("evidence")
        if not isinstance(ev, list) or not ev:
            errs.append(f"ERROR {where}.evidence: needs at least one reference")
            ev = []
        for k, e in enumerate(ev):
            if not isinstance(e, dict) or not _text(e.get("path")) or not _text(e.get("locator")):
                errs.append(f"ERROR {where}.evidence[{k}]: needs path and locator")
                continue
            if any(e["path"].startswith(p) for p in FORBIDDEN_PATHS):
                errs.append(f"ERROR {where}.evidence[{k}]: the sealed holdout is never evidence")
                continue
            p = root / e["path"]
            if not p.is_file():
                errs.append(f"ERROR {where}.evidence[{k}]: missing file {e['path']}")
                continue
            if p.suffix == ".json" and e["locator"].startswith("/"):
                try:
                    resolve_pointer(json.loads(p.read_text(encoding="utf-8")), e["locator"])
                except (KeyError, ValueError):
                    errs.append(f"ERROR {where}.evidence[{k}]: pointer {e['locator']} does not resolve in {e['path']}")
        srcs = it.get("sources")
        if not isinstance(srcs, list):
            errs.append(f"ERROR {where}.sources: must be a list")
            srcs = []
        for s in srcs:
            if s not in source_ids:
                errs.append(f"ERROR {where}.sources: {s} is not in the research register")
    return errs


def check_iterations(data, root, verbose):
    errs, notes = [], []
    its = data.get("iterations")
    if not isinstance(its, list):
        return ["ERROR iterations: must be a list"], notes
    current = None
    for i, it in enumerate(its):
        where = it.get("id", f"iterations[{i}]") if isinstance(it, dict) else f"iterations[{i}]"
        if not isinstance(it, dict) or not isinstance(it.get("id"), str) or not IT_RE.match(it["id"]):
            errs.append(f"ERROR {where}: id must match IT-N")
            continue
        if it.get("data") != DATA_STATEMENT:
            errs.append(f"ERROR {where}.data: must be exactly '{DATA_STATEMENT}'")
        if not isinstance(it.get("changes"), list) or not it["changes"] or not all(_text(c) for c in it["changes"]):
            errs.append(f"ERROR {where}.changes: non-empty list of text")
        rev = it.get("before_revision")
        if not isinstance(rev, str) or not REV_RE.match(rev):
            errs.append(f"ERROR {where}.before_revision: must be a git revision")
            continue
        for part in ("benchmark", "validity"):
            blk = it.get(part)
            if not isinstance(blk, dict) or "before" not in blk or "after" not in blk:
                errs.append(f"ERROR {where}.{part}: needs before and after")
        if errs:
            continue
        if i == len(its) - 1:
            if current is None:
                current = measurements(load_current(root, BENCH), load_current(root, VALIDITY))
            for part in ("benchmark", "validity"):
                if it[part]["after"] != current[part]:
                    errs.append(f"ERROR {where}.{part}.after: differs from the committed report (re-run extract)")
        bb, bv = load_at(root, rev, BENCH), load_at(root, rev, VALIDITY)
        if bb is None or bv is None:
            notes.append(f"{where} before-check: skipped (revision {rev} not readable)")
        else:
            before = measurements(bb, bv)
            bad = [part for part in ("benchmark", "validity") if it[part]["before"] != before[part]]
            for part in bad:
                errs.append(f"ERROR {where}.{part}.before: differs from the reports at {rev}")
            if not bad:
                notes.append(f"{where} before-check: verified against {rev}")
    return errs, notes


def check(data, root):
    errs = []
    if not isinstance(data, dict):
        return ["ERROR backlog: top level must be an object"], []
    if data.get("schema") != SCHEMA or data.get("schema_version") != 1:
        errs.append(f"ERROR schema: must be {SCHEMA} version 1")
    if not _text(data.get("statement")):
        errs.append("ERROR statement: required")
    try:
        reg = load_register(root / SOURCES.parent)
        source_ids = {s["id"] for s in reg["sources"]}
    except (OSError, ValueError, KeyError):
        return ["ERROR sources: cannot read the research register"], []
    its = data.get("iterations") if isinstance(data.get("iterations"), list) else []
    iteration_ids = {x.get("id") for x in its if isinstance(x, dict)}
    errs += check_items(data, root, source_ids, iteration_ids)
    ierrs, notes = check_iterations(data, root, False)
    return errs + ierrs, notes


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("cmd", choices=["check", "extract"])
    ap.add_argument("--file", type=Path, default=None)
    ap.add_argument("--root", type=Path, default=ROOT)
    ap.add_argument("--before", default=None)
    a = ap.parse_args(argv)
    root = a.root.resolve()
    path = a.file or (root / BACKLOG)
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        print(f"ERROR cannot read {path}: {e}")
        return 2
    if a.cmd == "extract":
        if not a.before or not data.get("iterations"):
            print("ERROR extract needs --before REV and at least one iteration record")
            return 2
        bb, bv = load_at(root, a.before, BENCH), load_at(root, a.before, VALIDITY)
        if bb is None or bv is None:
            print(f"ERROR cannot read the reports at {a.before}")
            return 2
        before = measurements(bb, bv)
        after = measurements(load_current(root, BENCH), load_current(root, VALIDITY))
        it = data["iterations"][-1]
        it["before_revision"] = a.before
        for part in ("benchmark", "validity"):
            it[part] = {"before": before[part], "after": after[part]}
        path.write_text(json.dumps(data, indent=1, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")
        print(f"extracted {it['id']}: before {a.before}, after working tree")
        return 0
    errs, notes = check(data, root)
    for n in notes:
        print(n)
    for e in errs:
        print(e)
    if errs:
        print(f"research backlog: {len(errs)} violation(s)")
        return 1
    print(f"research backlog: OK {len(data['items'])} items, {len(data['iterations'])} iterations")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
