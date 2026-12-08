"""E35 schema fuzz rejection census (MG-794, R6-119): the step list, run by run_experiment.py.

Round 7 MG-949 moved the analysis to C++ (tools/evidence/entries/e35.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists them in steps.json:
1. `midigenesis_ws studio toolsafety audit`: the R6-113 tool census (which tools exist and on which paths, MCP and
   in-app, each is exposed); without a census no further call;
2. one `studio toolsafety fuzz --tools all --per-tool 200 --seed S` (MG-698) with the run's first seed: every tool
   fuzzed on both paths, every generated input labelled by the independent oracle (timeout FUZZ_TIMEOUT seconds).
   Both calls are offline: no provider, 0 USD.
Then `mg_evidence entry analyze --entry E35` reads the two recorded replies, writes per-class.json,
counterexamples.json and coverage.json and returns the result.

A verification check (weight by_construction, never moves a claim reason). Primary: the false-accept rate
(oracle-invalid inputs whose handler runs) over all tools, classes and paths with its Wilson 95% interval (the upper
bound is the reported limit; the rule of three 3/n beside it at zero). Secondaries: the false-reject rate, per class
and per path tables, path disagreements, shrunk counterexamples, classes the generator could not produce and the
chore C37 (tool, path) cells. No test, no p.

Outcome (spec FR-005), decided by the C++ analysis:
- contrary: any false pass, extra-field false pass or crash (each named);
- not_estimable: no census, a timeout, a refused call, an audited tool missing on a path it is exposed on, or an
  offered (tool, path) cell with nothing fuzzed;
- support otherwise.
Constants: `mg_evidence entry describe --entry E35` (PER_TOOL, overridable in test mode only; FUZZ_TIMEOUT; PATHS;
COUNTS; the three method notes).
"""

EVIDENCE_ENTRY = "E35"  # the runner reads deviations from `entry describe`


def census_size(ctx):
    """The audit call; the number of tools in its census (0 unless it exited 0 with a non-empty tool list)."""
    code, env = ctx.studio("release", "midigenesis_ws", ["toolsafety", "audit"])
    tools = (((env or {}).get("result") or {}).get("tools") or []) if code == 0 else []
    return ctx.calls, len(tools)


def analyze(ctx):
    """The audit, then (with a census) the one fuzz call; steps.json names the call number of each (row O10) and the
    seed; fuzz_call stays None when the audit gave no census."""
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    seed = ctx.seeds[0]
    audit_call, size = census_size(ctx)
    steps = {"seed": seed, "audit_call": audit_call, "fuzz_call": None}
    if not size:
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    ctx.studio("release", "midigenesis_ws", ["toolsafety", "fuzz", "--tools", "all", "--per-tool", str(k["PER_TOOL"]),
                                             "--seed", str(seed)], timeout=k["FUZZ_TIMEOUT"])
    steps["fuzz_call"] = ctx.calls
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
