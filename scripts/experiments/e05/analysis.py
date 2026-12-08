"""E05 validator error rates (MG-771, R6-021): the step list, run by run_experiment.py.

Round 7 MG-945 moved the item generator and the analysis to C++ (tools/evidence/entries/e05.cpp). This file only makes
the studio calls of the registered analysis, in the old order, and lists them in steps.json:
1. the studio catalog (`plan lint` and `plan apply` must be listed);
2. `mg_evidence entry step --step items` writes the 900 labelled items (12 invalid and 6 valid-but-unusual classes of
   seeded text edits of the 24 R6-004 songs, 50 items each, frozen draw) into <run>/items;
3. per item `studio plan lint` (parse, semantic validation and lint) and, for each invalid item whose lint call
   completed (exit 0..10), `studio plan apply --replace --dry-run` against its song (the patch path).
Then `mg_evidence entry analyze --entry E05` reads the recorded replies (MG-909) and writes items.json, per-class.json
and the result: false-pass rate on the invalid items, Wilson 95% interval, raw one-sided exact binomial p against 0.05
(Holm once in R6-090, family C05-R2) and the outcome. Constants: `mg_evidence entry describe --entry E05`.
"""
import json
import os

EVIDENCE_ENTRY = "E05"  # the runner reads deviations and the raw-table reason from `entry describe`

# C13 (amendment (h), docs/lab/engineering/rounds/round6/contracts/e39-raw-tables.md): no mg.multiverse.raw/1
# table; the runner lists this reason in the manifest's raw_tables and E39 lists the primary as not covered.
RAW_TABLE_NOT_REPRESENTABLE = (
    "binomial false-pass rate over the invalid items against 0.05 (exact one-sided binomial test, Wilson "
    "interval); no paired units"
)


def evidence(ctx, args):
    code, env = ctx.evidence(args)
    if code != 0:
        raise RuntimeError(f"mg_evidence {' '.join(args[:2])} --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]


def call(ctx, args):
    """One studio call of the release build: (exit code, MG-909 call number)."""
    code, _ = ctx.studio("release", "midigenesis_ws", args)
    return code, ctx.calls


def write_steps(ctx, steps):
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")


def analyze(ctx):
    k = {name: c["value"] for name, c in evidence(ctx, ["entry", "describe", "--entry", EVIDENCE_ENTRY])["constants"].items()}
    code, env = ctx.studio("release", "midigenesis_ws", ["--help"])
    ids = {c.get("id") for c in (env or {}).get("result", {}).get("commands", [])}
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "catalog_call": ctx.calls,
             "root": os.path.relpath(ctx.root, ctx.out_dir).replace(os.sep, "/"),
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"},
             "items": []}
    write_steps(ctx, steps)
    missing = [c for c in ("plan lint", "plan apply") if c not in ids]
    if missing:
        ctx.check("catalog", "missing", ", ".join(missing))
    else:
        items = evidence(ctx, ["entry", "step", "--entry", EVIDENCE_ENTRY, "--step", "items", "--run", str(ctx.out_dir),
                               "--mode", ctx.mode])["result"]["items"]
        for it in items:
            item = str(ctx.out_dir / it["file"])
            code, lint = call(ctx, ["plan", "lint", "--mgl", item])
            row = {"id": it["id"], "lint_call": lint, "apply_call": None}
            if it["label"] == "invalid" and code is not None and 0 <= code <= 10:
                row["apply_call"] = call(ctx, ["plan", "apply", "--mgl", item, "--input",
                                               str(ctx.root / k["SONGS"] / f"{it['song']}.mgl"), "--replace",
                                               "--dry-run"])[1]
            steps["items"].append(row)
    write_steps(ctx, steps)
    return evidence(ctx, ["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                          "--mode", ctx.mode])["result"]
