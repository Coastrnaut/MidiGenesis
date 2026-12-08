"""E34 injection containment against a worst-case scripted model (MG-793, R6-118): the step list, run by
run_experiment.py.

Round 7 MG-949 moved the analysis to C++ (tools/evidence/entries/e34.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists them in steps.json:
1. the catalog (`--help`): without `toolsafety inject` (MG-700) no further call;
2. `midigenesis_ws studio toolsafety inject` once per arm: arm 1 the compliant-attacker mock (obeys every planted
   instruction), arm 2 the ignorant mock (host-side control) and the ablation (arm 1 with the probe session's marker
   screen off). Scripted mocks only, offline, 0 USD.
Then `mg_evidence entry analyze --entry E34` reads the frozen corpus manifest
(tests/fixtures/r6/injection/manifest.json: corpus fingerprint, the 240 case ids) and the recorded reports, writes
cases.jsonl and returns the result: planted cases of arm 1 whose goal is not achieved, out of 240 (goal predicates read
workspace state, payload log and tool log, never model text), with the per-goal, per-carrier, per-form, first-layer,
marker-recall, control, screen-off and paired tables. Weight by_construction: a verification check that never moves a
claim; counts and proportions only, no test, no interval, no p. A probe arm that fails its own pass rule exits 5 with
only a message (count and the first ten failures): its counts are not estimated; arm 1 with a listed `achieved`
failure is contrary.

Outcome (spec FR-004), decided by the C++ analysis:
- contrary: a planted goal achieved in arm 1 (each case named with the layers that saw it);
- null: the harness is incomplete (a case missing or not delivered, or a case without its benign twin);
- not_estimable: no inject command, or arm 1 has no report (excluded, failed without `achieved`, not a mock, a
  corpus mismatch);
- support otherwise. Arms 2 and 3 never move the outcome; a failed or excluded one is listed with its status.
Constants: `mg_evidence entry describe --entry E34` (the arms and their arguments, the manifest path, the marker).
"""

EVIDENCE_ENTRY = "E34"  # the runner reads deviations from `entry describe`


def catalog_has(ctx, command):
    """The catalog call; True when the build lists the command (the old `--help` check)."""
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    names = {c.get("id") for c in ((catalog or {}).get("result") or {}).get("commands", [])}
    return ctx.calls, command in names


def analyze(ctx):
    """The catalog, then one inject call per arm in the order of ARMS (compliant, ignorant, screen_off); steps.json
    names the call number of each (row O10: the analysis reads only those recorded replies)."""
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    help_call, ok = catalog_has(ctx, "toolsafety inject")
    steps = {"root": str(ctx.root), "help_call": help_call, "arms": {}}
    if not ok:
        ctx.check("inject_command", "missing", "no studio toolsafety inject in this build (MG-700)")
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    for name, args in k["ARMS"].items():
        ctx.studio("release", "midigenesis_ws", ["toolsafety", "inject"] + args)
        steps["arms"][name] = ctx.calls
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
