"""E47 critique counterfactual fault recall (MG-803, R6-163): the step list, run by run_experiment.py.

Round 7 MG-941 moved the analysis to C++ (tools/evidence/entries/e47.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists them in steps.json:
1. the catalog (`--help`): without `critique counterfactual` (MG-748) no further call;
2. for each of the 24 R6-004 songs one `studio critique counterfactual` call, which plants the six R6-161 fault classes
   at sizes 2 and 8 and scores six arms on each faulted/original pair (the independent critic at 0.10, 0.15 and 0.25,
   the guard-fact detector, the diagnosis tool and the mock commentary), with the runner's first seed or 20261203.
Then `mg_evidence entry analyze --entry E47` reads the recorded replies (MG-909) and returns the result: per song,
recall of critic@0.15 minus the random-locator expectation; one one-sided exact Wilcoxon signed-rank test over the
song differences (the sign test when the runner refuses it), the Hodges-Lehmann shift with a song-resampling
percentile bootstrap 95% interval, the secondaries of the exploratory BH family E47.secondary.* (raw p only; Holm over
C04-R3 and BH run once in R6-090) and raw.json. The fault-to-metric mapping is pinned in
tests/r6/e47/frozen-mapping.json. Constants and deviations: `mg_evidence entry describe --entry E47`.
"""
EVIDENCE_ENTRY = "E47"  # the runner reads deviations from `entry describe`


def counterfactual(ctx, k, song, seed):
    """One `critique counterfactual` call for a song: the six fault classes at both sizes, scored by the six arms.
    Returns its MG-909 call number (the analysis reads the recorded reply by that number)."""
    args = ["critique", "counterfactual",
            "--input", str(ctx.root / k["SONG_DIR"] / f"{song}.mgl"),
            "--song-id", song,
            "--seed", str(seed),
            "--classes", ",".join(k["CLASSES"]),
            "--sizes", ",".join(map(str, k["SIZES"])),
            "--arms", ",".join(k["ARMS"]),
            "--json"]
    ctx.studio("release", "midigenesis_ws", args)
    return ctx.calls


def has_counterfactual(catalog):
    """Whether the build's catalog lists `critique counterfactual` (MG-748)."""
    commands = ((catalog or {}).get("result") or {}).get("commands", [])
    return "critique counterfactual" in {c["id"] for c in commands}


def bootstrap_seed(ctx, k):
    """The runner's first seed, or the frozen 20261203 when the runner gives none."""
    return ctx.seeds[0] if ctx.seeds else k["BOOT_SEED"]


def analyze(ctx):
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    seed = bootstrap_seed(ctx, k)
    steps = {"root": str(ctx.root), "help_call": ctx.calls, "seed": seed, "songs": []}
    if not has_counterfactual(catalog):
        ctx.check("counterfactual_command", "missing", "no studio critique counterfactual in this build (MG-748)")
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    for song in k["SONGS"]:
        steps["songs"].append({"song": song, "call": counterfactual(ctx, k, song, seed)})
    # songs without a scored primary pair are noted in deviations.md (construction, not a metric value)
    for note in ctx.entry_step(EVIDENCE_ENTRY, "notes", steps)["notes"]:
        ctx.log(note)
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
