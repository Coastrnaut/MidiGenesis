"""E41 metamorphic census of metrics, engines and analyzers (MG-798, R6-143): the step list, run by run_experiment.py
(outside ctest).

Round 7 MG-949 moved the analysis to C++ (tools/evidence/entries/e41.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists them in steps.json:
1. the catalog (`--help`): without `validity metamorphic` no further call;
2. `midigenesis_ws studio validity metamorphic --seed SEED --cases CASES --out <run>/counterexamples --overwrite`:
   every registered metric under every declared relation on CASES generated cases (timeout TIMEOUT seconds);
3. the same command with `--component canary`: the negative control (a pitch-order metric declared invariant under
   transposition, which must be flagged).
Then `mg_evidence entry analyze --entry E41` reads the two recorded replies and, under the root, the MG-715 suites'
recorded verdict tables (engines, analyzers, export; CTest keeps them equal to the computed tables), writes pairs.json
and returns the result.

Weight check (no family, no p). Primary: count and share of declared (invariant or equivariant) metric-relation pairs
that hold; a pair holds when it has no violation and at least one passed case, with the rule-of-three detectable rate
beside it. Outcome, decided by the C++ analysis:
- support (the check passes): no violation anywhere and the canary flagged;
- contrary: any metric violation or any recorded component fail;
- not_estimable: no release binaries, the command is missing, a call is excluded (timeout, crash), a metric was
  skipped, or the canary was not flagged (the harness then cannot detect violations).
Constants: `mg_evidence entry describe --entry E41` (CASES and SEED, overridable in test mode only; TIMEOUT; DECLARED;
SUITES; the four method notes).
"""

EVIDENCE_ENTRY = "E41"  # the runner reads deviations from `entry describe`


def catalog_has(ctx, command):
    """The catalog call; True when the build lists the command (the old `--help` check)."""
    code, cat = ctx.studio("release", "midigenesis_ws", ["--help"])
    have = {c.get("id") for c in ((cat or {}).get("result") or {}).get("commands", [])}
    return ctx.calls, command in have


def analyze(ctx):
    """The catalog, the metric census and the canary; steps.json names the call number of each and the root of the
    verdict tables (row O10: the analysis reads only those recorded replies and files)."""
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    if "release" not in ctx.bin_dirs:
        return ctx.entry_analyze(EVIDENCE_ENTRY, {"release": False})
    help_call, ok = catalog_has(ctx, "validity metamorphic")
    steps = {"release": True, "help_call": help_call, "root": str(ctx.root)}
    if not ok:
        ctx.check("catalog", "missing", "validity metamorphic")
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    cex = ctx.out_dir / "counterexamples"
    cex.mkdir(parents=True, exist_ok=True)
    base = ["validity", "metamorphic", "--seed", str(k["SEED"])]
    ctx.studio("release", "midigenesis_ws", base + ["--cases", str(k["CASES"]), "--out", str(cex), "--overwrite"],
               timeout=k["TIMEOUT"])
    steps["metric_call"] = ctx.calls
    ctx.studio("release", "midigenesis_ws", base + ["--component", "canary"], timeout=k["TIMEOUT"])
    steps["canary_call"] = ctx.calls
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
