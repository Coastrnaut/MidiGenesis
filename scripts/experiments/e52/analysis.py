"""E52 key-estimation accuracy, agreement and chord-map circularity (MG-809, R6-180): the step list, run by
run_experiment.py.

Round 7 MG-937 moved the analysis to C++ (tools/evidence/entries/e52.cpp). This file only prepares the inputs and makes
the studio calls of the registered analysis, in the old order, and lists them in steps.json:
1. `studio --help`: without `theory key` (MG-757) no further call;
2. the key and contradiction passages of SPLIT (the committed dev files, or the test split built with
   validity.make_item and checked against the frozen group hashes; a differing group stops here);
3. LIMIT passages per (class, length) or contradiction case, in label-file order, each estimated with `studio theory
   key --input P <options>` per product estimator (a refused estimator is probed once) and with the frozen reference
   key finder in process (theory_reference.py, untouched).
Then `mg_evidence entry analyze --entry E52` reads the recorded results (MG-909), writes per-passage.jsonl and returns
the result. Constants: `mg_evidence entry describe --entry E52`.
"""
import importlib.util
import json
from pathlib import Path

import validity

EVIDENCE_ENTRY = "E52"  # the runner reads the raw-table reason from `entry describe`
REFUSALS = ("key.unknown_option", "key.invalid_option")


def constants(ctx):
    code, env = ctx.evidence(["entry", "describe", "--entry", EVIDENCE_ENTRY])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry describe --entry {EVIDENCE_ENTRY}: exit {code}")
    return {name: c["value"] for name, c in env["result"]["constants"].items()}


def reference():
    path = Path(validity.__file__).resolve().parent / "theory_reference" / "theory_reference.py"
    spec = importlib.util.spec_from_file_location("e52_theory_reference", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def materialise(ctx, split):
    """({name: bytes} of the passages, [groups that differ from the frozen hashes])."""
    if split == "dev":
        d = ctx.root / validity.FIXTURES / "dev"
        return {p.name: p.read_bytes() for p in sorted(d.iterdir()) if p.name.startswith(("key-", "contra-"))}, []
    manifest = json.loads((ctx.root / validity.FIXTURES / "manifest.json").read_text(encoding="utf-8"))
    defs, files, groups = validity.definitions_sha(), {}, {}
    for index, (kind, params) in enumerate(validity.plan_split(split)):
        if kind in ("key", "contradiction"):
            out, group = validity.make_item(split, index, kind, params, defs)
            files.update(out)
            groups.setdefault(group, []).extend(sorted(out))
    bad = [g for g, ps in groups.items() if manifest[split]["groups"].get(g, {}).get("sha256") !=
           validity.set_hash({p: validity.sha256(files[p]) for p in ps})]
    return files, bad


def selected(files, limit):
    """The labels of the passages to estimate: LIMIT per (class, length) or contradiction case."""
    out, taken = [], {}
    for name in sorted(n for n in files if n.endswith(".label.json")):
        lab = json.loads(files[name])
        if lab["kind"] not in ("key", "contradiction"):
            continue
        con = lab["construction"]
        cell = (con["key_class"] if lab["kind"] == "key" else con["case"], lab["length_bars"])
        taken[cell] = taken.get(cell, 0) + 1
        if limit is None or taken[cell] <= limit:
            out.append(lab)
    return out


def analyze(ctx):
    k = constants(ctx)
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "help_call": None,
             "bad_groups": [], "passages": []}
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    steps["help_call"] = ctx.calls
    if "theory key" not in {c.get("id") for c in ((catalog or {}).get("result") or {}).get("commands", [])}:
        ctx.check("theory_key_command", "missing", "no studio theory key in this build (MG-757)")
    else:
        files, steps["bad_groups"] = materialise(ctx, k["SPLIT"])
        ref, work, refused = reference(), ctx.out_dir / "split", set()
        work.mkdir(parents=True, exist_ok=True)
        for lab in selected(files, k["LIMIT"]) if not steps["bad_groups"] else []:
            f = lab["files"]
            src = f["mgl"] if f.get("mgl") and f["mgl"] in files else f["smf"]
            (work / src).write_bytes(files[src])
            doc = json.loads(files[f["notes"]])
            p = {"label": lab, "notes": doc, "src": src, "calls": {}}
            for name, opts in k["ESTIMATORS"]:
                if name in refused:
                    continue
                c, env = ctx.studio("release", "midigenesis_ws", ["theory", "key", "--input", str(work / src)] + opts)
                p["calls"][name] = ctx.calls
                if c == 2 and ((env or {}).get("error") or {}).get("code") in REFUSALS:
                    refused.add(name)
            try:
                e = ref.estimate_key(ref.load_passage(doc, version=1)["voices"], profile="kk")
                p["reference"] = {"key": e["key"], "tied_keys": e["tied_keys"]}
            except ref.InputError as exc:
                p["reference"] = {"refused": str(exc)}
            steps["passages"].append(p)
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                              "--mode", ctx.mode])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]
