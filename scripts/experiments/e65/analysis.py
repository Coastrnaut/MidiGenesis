"""E65 X2c adherence over the non-default genre presets (MG-819, R6-229): registered analysis, run by run_experiment.py.

A check on a frozen set: every R6-004 brief re-targeted to each non-default genre preset of the build (the sidecar's
`hints.genre` replaced, all other targets kept) is realised offline with `studio song create --until generate` (one seed
of the 20261203 family) and scored with `studio adherence` (R6-007). The preset used is read from the realisation
result's genre block. Primary: realisations that used another preset without announcing it (silent fallbacks, invariant
0). Secondaries: pass rate per preset, announced fallbacks per preset, presets below the default preset's pass rate.
Counts and proportions only: no test, no interval, no p.

Outcome (spec FR-004): not_estimable when a cell is not observed (no realisation command, no genre block, an excluded
technical failure), with a coverage table; contrary on any silent fallback; support otherwise. E65 has no null rule.
The command and its result fields are an adapter checked on the frozen build (a difference there is a deviation).
"""
import json

BRIEFS = [f"main-{n:02d}" for n in range(1, 25)]
SEED = 20261203
PRESETS_EXPECTED = 23
SONGS, SIDECARS = "tests/fixtures/r6/main/songs", "tests/fixtures/r6/main/sidecars"


def discover(catalog):
    for cmd in (catalog or {}).get("result", {}).get("commands", []):
        if cmd.get("id") == "song create":
            return cmd
    return None


def retarget(ctx, brief, preset):
    """Write the brief's sidecar with hints.genre = preset into the output folder; returns its path."""
    data = json.loads((ctx.root / SIDECARS / f"{brief}.targets.json").read_text(encoding="utf-8"))
    hints = data.setdefault("hints", {})
    if preset:
        hints["genre"] = preset
    else:
        hints.pop("genre", None)  # the probe: a brief that names no genre
    p = ctx.out_dir / "briefs" / f"{brief}-{preset or 'none'}.json"
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(json.dumps(data, indent=1), encoding="utf-8")
    return p


def realise(ctx, brief, preset):
    """One cell: (status, genre block or None, pass or None)."""
    unit = f"{preset}|{brief}"
    f = retarget(ctx, brief, preset)
    cell = ctx.out_dir / "cells" / f"{brief}-{preset or 'none'}"
    cell.parent.mkdir(parents=True, exist_ok=True)
    code, env = ctx.studio("release", "midigenesis_ws", [
        "song", "create", "--brief", str(f), "--until", "generate", "--input", str(ctx.root / SONGS / f"{brief}.mgl"),
        "--seed", str(SEED), "--out", f"{cell}.mid", "--plan-out", f"{cell}.mgl"])
    if code is None or env is None:
        ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
        return ("excluded:timeout" if code is None else f"excluded:exit {code}"), None, None
    genre = (env.get("result") or {}).get("genre")
    if not isinstance(genre, dict) or "used" not in genre:
        return "no_genre_block", None, None
    if code != 0:  # a refused realisation is observed and counts against the preset's pass rate
        return "observed", genre, False
    code, adh = ctx.studio("release", "midigenesis_ws",
                           ["adherence", "--plan", f"{cell}.mgl", "--brief", str(f), "--score", f"{cell}.mid"])
    if code is None or adh is None:
        ctx.exclude(unit + "|adherence", "timeout" if code is None else f"crash exit {code}")
        return ("excluded:timeout" if code is None else f"excluded:exit {code}"), genre, None
    return "observed", genre, (adh.get("result") or {}).get("outcome") == "pass"


def rate(n, d):
    return round(n / d, 6) if d else None


def analyze(ctx):
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    if discover(catalog) is None:
        ctx.check("song_create", "missing", "no studio song create in this build (MG-696)")
        return {"outcome": "not_estimable", "reason": "no offline realisation command (`studio song create`, MG-696) "
                "in this build", "coverage": [{"unit": "all presets x 24 briefs", "status": "no_realisation_command"}]}
    status, probe, _ = realise(ctx, BRIEFS[0], "")  # the brief with no genre: the build's default and preset list
    if status != "observed" or not probe.get("default") or not isinstance(probe.get("available"), list):
        return {"outcome": "not_estimable", "reason": "the realisation result names no default or available presets",
                "coverage": [{"unit": f"probe {BRIEFS[0]}", "status": status if status != "observed" else "no_preset_list"}]}
    default = probe["default"]
    presets = [p for p in probe["available"] if p != default]
    coverage, cells = [], []
    for preset in [default] + presets:
        for brief in BRIEFS:
            status, genre, passed = realise(ctx, brief, preset)
            row = {"preset": preset, "brief": brief, "seed": SEED, "status": status}
            if genre is not None:
                used = genre.get("used")
                announced = bool(genre.get("fallback_announced"))
                row.update(used=used, announced=announced and used != preset,
                           silent=used != preset and not announced, passed=passed)
            coverage.append({k: row[k] for k in ("preset", "brief", "status")})
            cells.append(row)
    table = []
    for preset in [default] + presets:
        rows = [c for c in cells if c["preset"] == preset and c["status"] == "observed"]
        npass = sum(1 for c in rows if c.get("passed"))
        table.append({"preset": preset, "default": preset == default, "cells": len(BRIEFS), "observed": len(rows),
                      "pass": npass, "pass_rate": rate(npass, len(rows)),
                      "announced": sum(1 for c in rows if c.get("announced")),
                      "silent": sum(1 for c in rows if c.get("silent"))})
    base = table[0]["pass_rate"]
    for t in table[1:]:
        t["below_default"] = base is not None and t["pass_rate"] is not None and t["pass_rate"] < base
    per_preset = {"default": default, "default_pass_rate": base, "presets_expected": PRESETS_EXPECTED,
                  "presets_found": len(presets), "presets": table}
    (ctx.out_dir / "per-preset.json").write_text(json.dumps(per_preset, indent=1, sort_keys=True), encoding="utf-8")
    silent = [{"preset": c["preset"], "brief": c["brief"], "used": c["used"]} for c in cells if c.get("silent")]
    secondary = {"per_preset": table[1:], "default_preset": table[0],
                 "below_default": [t["preset"] for t in table[1:] if t["below_default"]],
                 "announced_total": sum(t["announced"] for t in table[1:])}
    if len(presets) != PRESETS_EXPECTED:
        secondary["deviation"] = f"{len(presets)} non-default presets in this build (E65 states {PRESETS_EXPECTED})"
    unobserved = [c for c in coverage if c["status"] != "observed"]
    if unobserved:
        return {"outcome": "not_estimable", "reason": f"{len(unobserved)} of {len(coverage)} cells not observed",
                "coverage": coverage, "secondary": secondary}
    res = {"outcome": "contrary" if silent else "support",
           "primary": {"metric": "silent fallbacks (realisations that used another preset without announcing it)",
                       "estimate": len(silent), "silent_cells": silent,
                       "n_cells": sum(t["cells"] for t in table[1:]),
                       "mde": "not_applicable: check on a frozen set (no interval, no p)"},
           "secondary": secondary, "coverage": coverage}
    if silent:
        res["reason"] = f"{len(silent)} silent fallback(s): " + ", ".join(f"{s['preset']}/{s['brief']}" for s in silent)
    return res
