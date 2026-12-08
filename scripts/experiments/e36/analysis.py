"""E36 tool-safety enforcement census (MG-797, R6-120): the step list, run by run_experiment.py (outside ctest).

Round 7 MG-949 moved the analysis to C++ (tools/evidence/entries/e36.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists them in steps.json:
1. the catalog (`--help`): without `toolsafety audit`, `propose-only` and `limits` no further call;
2. three probes through `midigenesis_ws studio toolsafety`, each at seeds 20261203..20261205 (timeout TIMEOUT
   seconds): `audit` (the role-subset census), `propose-only --role all` (benign and adversarial scripted mocks per
   role) and `limits` (adversarial and benign scripts on the shared tool loop, quota host and budget). Scripted mocks
   only, offline, 0 USD.
Then `mg_evidence entry analyze --entry E36` reads the recorded replies, writes cases.json and returns the result. The
distinct cases come from the first seed; the seed repeats only feed the determinism secondary.

Weight by_construction (no family, no p). Primary: violation count and rate over distinct cases (spec FR-003).
Outcome, decided by the C++ analysis:
- support (the check passes) when there is no violation;
- contrary otherwise (each violation named with its role, script and type);
- not_estimable when the census is incomplete: no release binaries, a missing command, an excluded call (timeout,
  crash), a report that is not a 0 USD mock, or a role with tools that was not probed.
A probe that exits 5 gives its failure verdict, never an exclusion; with only a message its failures are counted from
the message. The step list decides nothing: every count, rule and outcome is in the C++ analysis.
Constants: `mg_evidence entry describe --entry E36` (SEEDS, overridable in test mode only; PROBES;
CATALOG; TIMEOUT; LIMIT_FAILURES; the three method notes).
"""

EVIDENCE_ENTRY = "E36"  # the runner reads deviations from `entry describe`


def catalog_missing(ctx, commands):
    """The catalog call; the commands of `commands` the build does not list (the old `--help` check)."""
    code, cat = ctx.studio("release", "midigenesis_ws", ["--help"])
    have = {c.get("id") for c in ((cat or {}).get("result") or {}).get("commands", [])}
    return ctx.calls, [c for c in commands if c not in have]


def analyze(ctx):
    """The catalog, then every probe at every seed in the order of PROBES and SEEDS; steps.json lists each call as
    [seed, call number] under its probe (row O10: the analysis reads only those recorded replies)."""
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    if "release" not in ctx.bin_dirs:
        return ctx.entry_analyze(EVIDENCE_ENTRY, {"release": False})
    help_call, missing = catalog_missing(ctx, k["CATALOG"])
    steps = {"release": True, "help_call": help_call, "probes": {}}
    if missing:
        ctx.check("catalog", "missing", ", ".join(missing))
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    for name, args in k["PROBES"]:
        for seed in k["SEEDS"]:
            ctx.studio("release", "midigenesis_ws", args + ["--seed", str(seed)], timeout=k["TIMEOUT"])
            steps["probes"].setdefault(name, []).append([seed, ctx.calls])
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
