"""E13 telemetry and stored-attempt mining (MG-778, R6-046): the step list, run by run_experiment.py.

A census of the recorded provider calls. Round 7 MG-947 moved the analysis to C++ (tools/evidence/entries/e13.cpp).
This file only makes the studio calls of the registered analysis and lists them in steps.json:
1. corpus.missing_local_sources names the recorded sources absent from this checkout (recorded evidence is local only,
   owner 2026-12-05; corpus.py is the one reader of the source list); with any absent the census is not made;
2. otherwise the R6-220 loader through the studio CLI (MG-913, the loader ported byte for byte):
   `midigenesis_studio_core studio corpus census --root ROOT` and `studio corpus read --root ROOT`;
3. `studio audit export` on the committed mock audit (dry run: nothing written).
The paper's stated figures, when research provides them in paper_figures.py beside this file, go into steps.json too.
Then `mg_evidence entry analyze --entry E13` reads the recorded replies (MG-909): per provider and call class the
calls, cap stops, refusals, malformed replies, stop reasons and usage completeness, the cost table, the RT-C12-1
verdict, per-source parity with the loader's census and the audit export completeness. Counts and proportions only.
Constants: `mg_evidence entry describe --entry E13`.
"""

import corpus

EVIDENCE_ENTRY = "E13"

try:  # the paper's stated figures, when research provides them: {provider: {"cap_hits": n, "refusals": n}}
    from paper_figures import FIGURES
except ImportError:
    FIGURES = None


def corpus_call(ctx, steps, command):
    """One loader call through the studio CLI; its call number goes into steps.json."""
    ctx.studio("release", "midigenesis_studio_core", ["corpus", command, "--root", str(ctx.root)])
    steps[f"{command}_call"] = ctx.calls


def audit_export(ctx, steps, fixture):
    """Field completeness of `studio audit export` on the mock audit (dry run: nothing written)."""
    if steps["no_binaries"]:
        return
    ctx.studio("release", "midigenesis_studio_core",
               ["audit", "export", str(ctx.root / fixture), "--out", str(ctx.out_dir / "audit-calls.jsonl"),
                "--dry-run"])
    steps["audit_call"] = ctx.calls


def analyze(ctx):
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    steps = {"root": str(ctx.root), "no_binaries": not ctx.bin_dirs.get("release"), "figures": FIGURES,
             "census_call": None, "read_call": None, "audit_call": None}
    absent = steps["absent"] = corpus.missing_local_sources(ctx.root)
    if absent:
        ctx.check("recorded_sources", "missing", f"{len(absent)} listed source(s) absent from this checkout")
        audit_export(ctx, steps, k["AUDIT_FIXTURE"])
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    corpus_call(ctx, steps, "census")
    corpus_call(ctx, steps, "read")
    audit_export(ctx, steps, k["AUDIT_FIXTURE"])
    res = ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    par = res["census_parity"]
    ctx.check("census_parity", "ok" if par["ok"] else "differs", f"{len(par['differences'])} difference(s)")
    return res
