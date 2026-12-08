"""E17 seam baseline (MG-785, R6-055): the step list, run by run_experiment.py.
Round 7 MG-932 moved the analysis to C++ (tools/evidence/entries/e17.cpp). This file makes the old studio calls in the
old order: `studio --help` (the MG-891 route), then per R6-004 plan x seed x engine mode `studio snapshot` (unhumanised,
kept .mid) and two `studio analyze --all` (scored and the default user realisation), each with `--seed S`; a failed call
excludes the unit and stops it, as before. `mg_evidence entry step` answers the two questions the call plan depends on
(the route; after the originals, whether the analysis goes on and which songs get the exploratory variant plans), and
`mg_evidence entry analyze --entry E17` reads the recorded results (MG-909) and writes the raw table and the result.
Constants: `mg_evidence entry describe --entry E17`.
"""
EVIDENCE_ENTRY = "E17"  # the runner reads deviations from `entry describe`


def snapshot_args(plan, seed, mode, out):
    return ["snapshot", "--input", plan, "--seed", seed, "--engine-mode", mode, "--humanize", "off", "--groove", "0",
            "--out", out]


def analyze_args(plan, seed, mode, unhumanised=True):
    tail = ["--humanize", "off", "--groove", "0"] if unhumanised else []
    return ["analyze", "--all", "--input", plan, "--seed", seed, "--engine-mode", mode] + tail


def realise(ctx, plan, song, seed, mode, plan_set, melody_only=None):
    """The calls of one (plan, seed, mode): their call numbers, or calls None when one failed (excluded, listed)."""
    unit = f"{plan_set}/{song}/s{seed}/{mode}"
    folder = ctx.out_dir / "realised" / plan_set
    folder.mkdir(parents=True, exist_ok=True)
    out = folder / f"{song}_{mode}_s{seed}.mid"
    rec = {"set": plan_set, "song": song, "seed": seed, "mode": mode, "calls": [],
           "smf": out.relative_to(ctx.out_dir).as_posix(), "off": None}
    for args in (snapshot_args(plan, seed, mode, str(out)), analyze_args(plan, seed, mode),
                 analyze_args(plan, seed, mode, unhumanised=False)):
        code, env = ctx.studio("release", "midigenesis_ws", args)
        if code is None or code != 0 or env is None:
            ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
            return dict(rec, calls=None)
        rec["calls"].append(ctx.calls)
    if mode == "boundary-aware" and melody_only:  # the MG-766 transition-off snapshot (never excluded)
        off = folder / f"{song}_{melody_only}_s{seed}.mid"
        ctx.studio("release", "midigenesis_ws", snapshot_args(plan, seed, melody_only, str(off)))
        rec["off"] = {"call": ctx.calls, "smf": off.relative_to(ctx.out_dir).as_posix()}
    return rec


def analyze(ctx):
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    if not ctx.bin_dirs.get("release"):
        return ctx.entry_analyze(EVIDENCE_ENTRY, {"early": {"kind": "no_binaries"}})
    if list(ctx.seeds[:5]) != k["SEEDS"]:
        return ctx.entry_analyze(EVIDENCE_ENTRY, {"early": {"kind": "seeds_differ"}})
    ctx.studio("release", "midigenesis_ws", ["--help"])
    steps = {"help_call": ctx.calls, "root": str(ctx.root)}
    route = ctx.entry_step(EVIDENCE_ENTRY, "route", steps)
    if route["missing"]:
        ctx.check("studio_route", "missing", "; ".join(route["missing"]))
        return ctx.entry_analyze(EVIDENCE_ENTRY, dict(steps, early={"kind": "route"}))
    plans = {p.stem: p for p in sorted((ctx.root / k["SONGS"]).glob("*.mgl"))}
    steps["plans"] = {s: p.relative_to(ctx.root).as_posix() for s, p in plans.items()}
    steps["records"] = [realise(ctx, str(plans[s]), s, sd, m, "original", route["melody_only"])
                        for s in sorted(plans) for sd in k["SEEDS"] for m in k["MODES"]]
    steps["variants"] = []
    pre = ctx.entry_step(EVIDENCE_ENTRY, "scored", steps)
    if pre["proceed"]:  # the exploratory variant plans (set and plan hashes checked by mg_evidence)
        for s in pre["scored"]:
            name = pre["variant_plans"].get(s)
            if name:
                plan = str(ctx.root / k["VARIANT_DIR"] / name)
                steps["variants"] += [realise(ctx, plan, s, sd, m, "variant") for sd in k["SEEDS"] for m in k["MODES"]]
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
