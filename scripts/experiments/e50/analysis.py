"""E50 diagnostic information and fix effectiveness (MG-806, R6-175): the step list, run by run_experiment.py.

Round 7 MG-943 moved the analysis to C++ (tools/evidence/entries/e50.cpp). This file only makes the studio calls of
the registered analysis, in the old order, lists each call with its unit and step in steps.json, and asks
`mg_evidence entry analyze --entry E50 --stage S` what to call next:
1. the studio catalog (`--help`); stage catalog names any missing command (not_estimable, the old check line);
2. the diagnostic registry (`mgl diagnostics --list`); stage codes gives its error codes in the old order;
3. per code, `mgl diagnostics --explain`; stage seed writes the registry's plan example as an item; its
   `mgl validate --fixes` decides (stage reachable) whether the code is reachable, and then the example's body
   re-seeded into each R6-004 song is validated too (declared procedure, spec FR-003);
4. stage items freezes the item set (items.json, the item_set check line) or ends the run with fewer than 25 codes;
5. per item and information arm A..D, one offline repair turn (`mgl repair --provider mock --info code|locator|hint|
   fix`: the frozen mechanical repairer as the mock provider's reply, 0 USD, never resent, never another provider).
Then the full analysis replays the old exclusion rule over the recorded calls and grades the run: per code the mean
one-turn success of C minus B, the one-sided cluster_mean_t raw p (sign-test fallback), the code-cluster bootstrap
interval, secondaries, raw.json and per-code.json (Holm runs in R6-090). Constants and the four method notes:
`mg_evidence entry describe --entry E50`. Rules: specs/806-*/ and specs/943-mg-943-migrate-e50-e04-to-cli/.
"""
import json

EVIDENCE_ENTRY = "E50"  # the runner reads constants and deviations from `entry describe`


def constants(ctx):
    code, env = ctx.evidence(["entry", "describe", "--entry", EVIDENCE_ENTRY])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry describe --entry {EVIDENCE_ENTRY}: exit {code}")
    return {name: c["value"] for name, c in env["result"]["constants"].items()}


def call(ctx, steps, step, args, **keys):
    """One studio call, listed in steps.json with its step and keys (code, file or item)."""
    ctx.studio("release", "midigenesis_ws", args)
    steps["calls"].append({"call": ctx.calls, "unit": next(iter(keys.values()), step), "step": step, **keys})


def entry(ctx, steps, *extra):
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                              "--mode", ctx.mode, *extra])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]


def validate(ctx, steps, name):
    call(ctx, steps, "validate", ["mgl", "validate", "--mgl", str(ctx.out_dir / "items" / name), "--fixes"], file=name)


def analyze(ctx):
    if "release" not in ctx.bin_dirs:
        return {"outcome": "not_estimable", "reason": "no binaries for configuration release",
                "coverage": [{"arm": "release", "status": "no_binaries"}]}
    k = constants(ctx)
    ctx.out_dir.mkdir(parents=True, exist_ok=True)
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "calls": [],
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"}}
    call(ctx, steps, "catalog", ["--help"])
    cat = entry(ctx, steps, "--stage", "catalog")
    if cat["stop"]:
        ctx.check(*cat["check"])
        return cat["stop"]
    call(ctx, steps, "list", ["mgl", "diagnostics", "--list"])
    reachable = 0
    for code in entry(ctx, steps, "--stage", "codes")["codes"]:  # 3. seeding, in registry order
        if k["MAX_CODES"] is not None and reachable >= k["MAX_CODES"]:
            break
        call(ctx, steps, "explain", ["mgl", "diagnostics", "--explain", code], code=code)
        seed = entry(ctx, steps, "--stage", "seed", "--code", code)
        if not seed["seedable"]:
            continue
        validate(ctx, steps, seed["file"])
        reach = entry(ctx, steps, "--stage", "reachable", "--code", code)
        if not reach["reachable"]:
            continue
        reachable += 1
        for name in reach["files"]:
            validate(ctx, steps, name)
    items = entry(ctx, steps, "--stage", "items")  # 4. the frozen item set
    ctx.check(*items["check"])
    if items["stop"]:
        return items["stop"]
    for it in items["items"]:  # 5. one repair turn per item and arm
        for arm, info in k["ARMS"]:
            call(ctx, steps, "repair", ["mgl", "repair", "--mgl", str(ctx.out_dir / "items" / it["file"]),
                                        "--provider", "mock", "--info", info], item=f"{it['id']}|{arm}")
    return entry(ctx, steps)
