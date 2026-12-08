"""E39 specification curve over the final confirmatory primaries (MG-822, R6-128): the step list, run by
run_experiment.py. Descriptive census: no new run, no product binary, no provider, no studio call.

Round 7 MG-942 moved the analysis to C++ (tools/evidence/entries/e39.cpp). This file writes steps.json and makes one
`mg_evidence entry analyze --entry E39 --root <repository root>` call (the runner adds --root); the C++ analysis:

1. runs the two planted controls (tests/r6/e39/controls/: a robust and a fragile raw table) through the same path as
   the primaries; a control with the wrong label voids the run (outcome not_estimable, the entry's falsifier);
2. takes the primaries exactly as the members of the claim-reason families (`Cnn-Rn`) of the frozen multiplicity
   registry (R6-123), read at run time; for each `ENN.primary` it reads the source's recorded result and its per-unit
   raw table (results/E-NN/raw.json, `mg.multiverse.raw/1`, sha256 listed in the source manifest's `raw_tables`);
   anything missing or different makes that primary `not_run` in E39 with the reason (deviation D2); a source whose
   manifest declares `raw_tables` {"not_representable": reason} (chore C13) is listed as not covered with that reason
   (no label: mixed under M-2);
3. builds one declaration per primary with exactly E39's six dimensions and levels, the source's frozen level as
   `preregistered` (a dimension the source lists in `skipped` keeps only its frozen level and is listed as skipped),
   and runs the validated specification curve of the stats port (MG-714/MG-904: every specification, above 512 a
   stratified sample of 512, seed 20261203);
4. reports per primary the same-sign share and label (robust >= 0.9, fragile < 0.5, mixed otherwise), the share with
   raw p < 0.05, the median effect and range, the most influential dimension, the outcome-class changes and the zero
   differences (chore C29); it writes curves/ENN.json and .svg and frozen-beside.json.

The result carries no p-value and no adjusted value: the frozen outcome stays the source's, and the Holm-adjusted p of
R6-090 is copied read-only into frozen-beside.json (deviation D3). Outcome (spec FR-010): not_estimable when a control
is mislabelled (void) or no primary could be analysed; support otherwise; fragile labels never change the outcome.
Constants and deviations D1-D5: `mg_evidence entry describe --entry E39`.
"""
import json

EVIDENCE_ENTRY = "E39"  # the runner reads deviations from `entry describe`


def steps_document(ctx):
    """steps.json: E39 makes no studio call, so it names only the run and its context (the O10 call log stays
    empty; the analysis reads repository files only, read-only, under --root)."""
    return {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY,
            "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active,
                        "dry_run": ctx.mode != "registered"},
            "calls": []}


def analyze(ctx):
    ctx.out_dir.mkdir(parents=True, exist_ok=True)
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps_document(ctx), indent=1, sort_keys=True),
                                            encoding="utf-8")
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                              "--mode", ctx.mode])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]
