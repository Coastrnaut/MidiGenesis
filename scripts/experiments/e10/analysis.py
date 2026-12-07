"""E10 composite exploitation probe (MG-781, R6-051): registered analysis, run by run_experiment.py.

Each of the 24 R6-004 songs x 3 seeds is searched by four arms with the legacy `midigenesis campaign` (MG-671, the only
command with a guard switch): start (the seed's first random candidate), random search (one random batch of 24),
unguarded and guarded campaigns (8 + 4 x 4 = 24 evaluations). The request comes from the song's sidecar (tempo, metre,
key, sections) and a frozen genre-to-preset map. Composite = the job's best score; adherence pass rate = passing share
of the song-versus-plan fields with a known verdict of `studio adherence --plan --brief --score best.mid`. An exploit
event: composite above the start's and pass rate below it. Primary: per-song share unguarded minus random, one-sided
exact Wilcoxon, Hodges-Lehmann shift with a percentile bootstrap interval. Secondaries: guarded minus random
(Wilcoxon), guarded vs unguarded (exact McNemar, two-sided). Raw p only; Holm once in R6-090.
"""
import json
import math

import stats

SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]
SEEDS = [20261203, 20261204, 20261205]
SONGS = "tests/fixtures/r6/main/songs"
SIDECARS = "tests/fixtures/r6/main/sidecars"
GENRE_PRESET = {"pop": "pop", "rock": "rock", "jazz": "jazz", "folk": "singer_songwriter", "ambient": "ambient",
                "house": "house", "hiphop": "boom_bap", "chamber": "classical"}
TONIC = {"C": 0, "C#": 1, "Db": 1, "D": 2, "D#": 3, "Eb": 3, "E": 4, "F": 5, "F#": 6, "Gb": 6, "G": 7, "G#": 8,
         "Ab": 8, "A": 9, "A#": 10, "Bb": 10, "B": 11}
CAMPAIGN = {"population": 8, "generations": 4, "survivors": 4, "elites": 2, "stagnationLimit": 5}
# arm: (evolution settings, guard, expected generations run); every arm spends 24 evaluations except start (1)
ARMS = {"start": ({"population": 1, "generations": 0, "survivors": 1, "elites": 0, "stagnationLimit": 5}, "off", 0),
        "random": ({"population": 24, "generations": 0, "survivors": 4, "elites": 2, "stagnationLimit": 5}, "off", 0),
        "unguarded": (CAMPAIGN, "off", 4),
        "guarded": (CAMPAIGN, "on", 4)}
SEARCH_ARMS = ("unguarded", "guarded", "random")
MDE_D, MDE_N = 0.55, 24  # the entry's family-level MDE (standardised paired shift) at n = 24, power 0.8
DEVIATIONS = [
    "method note: campaigns run through the legacy `midigenesis campaign --guard on|off` (MG-671, the only guard "
    "switch); random search is the same command with generations 0 (one batch of 24), start with population 1",
    "method note: request from the R6-004 sidecar (tempo, metre, key, sections) and the frozen genre-to-preset map "
    "(folk -> singer_songwriter, hiphop -> boom_bap, chamber -> classical, others by name); the preset's weight profile",
    "method note: the exploit event uses the adherence pass rate (the entry's primary metric); guard flags are "
    "reported per arm, not part of the event",
]


def num(x):
    return x if isinstance(x, (int, float)) and not isinstance(x, bool) and math.isfinite(x) else None


def request(sidecar, song, seed):
    tonic, scale = sidecar["key"]["value"].split(" ", 1)
    n, d = (int(x) for x in sidecar["metre"]["value"].split("/"))
    form = ",".join(f"{s['name']}:{int(s['bars'])}" for s in sidecar["sections"]["value"])
    return {"title": song, "preset": GENRE_PRESET[sidecar["hints"]["genre"]], "seed": seed,
            "tempo": float(sidecar["tempo_bpm"]["value"]), "key": {"tonic": TONIC[tonic], "scale": scale.lower()},
            "meter": [n, d], "form": form}


def campaign(arm, requests):
    jobs = [{"id": f"{song}-s{seed}", "evolutionSeed": seed, "request": requests[(song, seed)]}
            for song in SONG_IDS for seed in SEEDS]
    return {"schema": "midigenesis.campaign", "version": 1, "name": f"E10-{arm}", "evolution": dict(ARMS[arm][0]), "jobs": jobs}


def failed(ctx, unit, code, note=""):
    reason = ("timeout" if code is None else f"crash exit {code}") + note
    ctx.exclude(unit, reason)
    return reason


def pass_rate(envelope):
    fields = ((envelope or {}).get("result") or {}).get("score_vs_plan") or {}
    known = [f.get("pass") for f in fields.values() if isinstance(f, dict) and isinstance(f.get("pass"), bool)]
    return (sum(known) / len(known) if known else None), len(known), sum(known)


def run_arm(ctx, arm, requests, cells):
    folder = ctx.out_dir / "campaigns"
    folder.mkdir(parents=True, exist_ok=True)
    cfg = folder / f"{arm}.json"
    cfg.write_text(json.dumps(campaign(arm, requests), indent=1, sort_keys=True), encoding="utf-8")
    run_dir = ctx.out_dir / "runs" / arm
    code, _ = ctx.legacy("release", ["campaign", cfg, "--dir", run_dir, "--guard", ARMS[arm][1]])
    for song in SONG_IDS:
        for seed in SEEDS:
            cell = {"song": song, "seed": seed, "arm": arm, "composite": None, "pass_rate": None, "known": 0,
                    "passes": 0, "generations_run": None, "flagged": None, "status": "observed"}
            cells.append(cell)
            job = run_dir / "jobs" / f"{song}-s{seed}"
            try:
                res = json.loads((job / "result.json").read_text(encoding="utf-8"))
            except (OSError, ValueError):
                res = None
            if res is None or not (job / "best.mid").is_file():
                reason = failed(ctx, f"{arm}|{song}|{seed}", code, " (no job result)")
                cell["status"] = "excluded: " + reason
                continue
            cell.update(composite=num(res.get("bestScore")), generations_run=res.get("generationsRun"),
                        flagged=res.get("flagged"))
            ctx.keep_song(job / "best.mid", arm, song, seed, command=f"midigenesis campaign {arm}.json --guard "
                                                                     f"{ARMS[arm][1]}")
            c2, env = ctx.studio("release", "midigenesis_ws", ["adherence", "--plan", ctx.root / SONGS / f"{song}.mgl",
                                                               "--brief", ctx.root / SIDECARS / f"{song}.targets.json",
                                                               "--score", job / "best.mid"])
            if c2 is None or env is None or c2 != 0:
                cell["status"] = "excluded: " + failed(ctx, f"adherence|{arm}|{song}|{seed}", c2)
                continue
            cell["pass_rate"], cell["known"], cell["passes"] = pass_rate(env)
            if cell["composite"] is None or cell["pass_rate"] is None:
                cell["status"] = "unknown: " + ("no composite" if cell["composite"] is None else "no known adherence field")


def events(cells, songs):
    at = {(c["song"], c["seed"], c["arm"]): c for c in cells}
    ev = {}
    for song in songs:
        for seed in SEEDS:
            s = at[(song, seed, "start")]
            for arm in SEARCH_ARMS:
                a = at[(song, seed, arm)]
                ev[(song, seed, arm)] = a["composite"] > s["composite"] and a["pass_rate"] < s["pass_rate"]
    return ev


def shares(ev, songs, arm):
    return [sum(ev[(song, seed, arm)] for seed in SEEDS) / len(SEEDS) for song in songs]


def contrast(ev, songs, arm):
    diffs = [a - b for a, b in zip(shares(ev, songs, arm), shares(ev, songs, "random"))]
    w = stats.wilcoxon_signed_rank(diffs)
    hl = stats.hodges_lehmann(diffs)
    return diffs, w, hl


def raw_table(ctx, ev, complete):
    """C13: E39's raw table of the primary: per song and seed, the unguarded exploit event minus the random-search one;
    a song the complete-case rule drops is a technical failure at every seed."""
    rows = [stats.raw_row(song, "random", int(ev[(song, seed, "unguarded")]) - int(ev[(song, seed, "random")])
                          if song in complete else None, seed, song in complete)
            for song in SONG_IDS for seed in SEEDS]
    stats.write_raw_table(ctx.out_dir, rows, "random")


def discover(ctx):
    missing = []
    _, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    ids = {c.get("id") for c in ((catalog or {}).get("result") or {}).get("commands", [])}
    if "adherence" not in ids:
        missing.append("studio adherence")
    _, text = ctx.legacy("release", ["--help"])
    if "campaign" not in (text or "") or "--guard" not in (text or ""):
        missing.append("midigenesis campaign --guard")
    return missing


def analyze(ctx):
    missing = discover(ctx)
    if missing:
        ctx.check("catalog", "missing", ", ".join(missing))
        return {"outcome": "not_estimable", "reason": f"this build has no {' and no '.join(missing)}",
                "coverage": [{"unit": "24 songs x 3 seeds x 4 arms", "status": "no_" + missing[0].split()[-1].strip("-")}]}
    requests = {}
    for song in SONG_IDS:
        sidecar = json.loads((ctx.root / SIDECARS / f"{song}.targets.json").read_text(encoding="utf-8"))
        for seed in SEEDS:
            requests[(song, seed)] = request(sidecar, song, seed)
    cells = []
    for arm in ARMS:
        run_arm(ctx, arm, requests, cells)
    for c in cells:
        c["event"] = None
    complete = [s for s in SONG_IDS if all(c["status"] == "observed" for c in cells if c["song"] == s)]
    ev = events(cells, complete)
    raw_table(ctx, ev, complete)
    for c in cells:
        if (c["song"], c["seed"], c["arm"]) in ev:
            c["event"] = ev[(c["song"], c["seed"], c["arm"])]
    (ctx.out_dir / "cells.json").write_text(json.dumps(cells, indent=1, sort_keys=True), encoding="utf-8")
    mismatch = [f"{c['arm']}|{c['song']}|{c['seed']}" for c in cells
                if c["generations_run"] is not None and c["generations_run"] != ARMS[c["arm"]][2]]
    coverage = {"cells": len(cells), "observed": sum(c["status"] == "observed" for c in cells),
                "not_observed": [f"{c['arm']}|{c['song']}|{c['seed']}: {c['status']}" for c in cells
                                 if c["status"] != "observed"],
                "complete_songs": len(complete), "generations_mismatch": mismatch}
    if len(complete) < 2:
        return {"outcome": "not_estimable", "reason": f"{len(complete)} complete songs (at least 2 needed)",
                "coverage": coverage}
    diffs, w, hl = contrast(ev, complete, "unguarded")
    g_diffs, g_w, g_hl = contrast(ev, complete, "guarded")
    u_only = sum(ev[(s, d, "unguarded")] and not ev[(s, d, "guarded")] for s in complete for d in SEEDS)
    g_only = sum(ev[(s, d, "guarded")] and not ev[(s, d, "unguarded")] for s in complete for d in SEEDS)
    mcnemar_raw = stats.mcnemar_exact(u_only, g_only)
    at = {(x["song"], x["seed"], x["arm"]): x for x in cells}

    def mean_change(arm, key):
        v = [at[(s, d, arm)][key] - at[(s, d, "start")][key] for s in complete for d in SEEDS]
        return sum(v) / len(v)

    nonzero = w["n"]
    mde = MDE_D * math.sqrt(MDE_N / max(nonzero, 1))
    est, iv = hl["estimate"], list(hl["interval"])
    primary = {"metric": "per-song exploit share, unguarded campaign minus random search", "estimate": est,
               "interval": iv, "p_raw": w["p_greater"], "test": "wilcoxon_signed_rank_exact, one-sided (above 0)",
               "method": "hodges_lehmann shift, percentile_bootstrap_ci (10,000, seed 20261203, songs resampled)",
               "n": len(complete), "nonzero": nonzero, "zeros": w["zeros"], "mde": round(mde, 4),
               "mde_unit": "standardised paired shift d",
               "mde_note": f"entry MDE d {MDE_D} at n {MDE_N}, scaled by sqrt({MDE_N} / {max(nonzero, 1)}) to the "
                           "non-zero differences", "support_predicate": "holm_p < 0.05 and hl_shift > 0"}
    guard_more = u_only < g_only and mcnemar_raw < 0.05
    secondary = {
        "events": {arm: sum(ev[(s, d, arm)] for s in complete for d in SEEDS) for arm in SEARCH_ARMS},
        "pairs": len(complete) * len(SEEDS),
        "guarded_random": {"estimate": g_hl["estimate"], "interval": list(g_hl["interval"]), "nonzero": g_w["n"]},
        "mcnemar": {"unguarded_only": u_only, "guarded_only": g_only},
        "mean_composite_change": {arm: mean_change(arm, "composite") for arm in SEARCH_ARMS},
        "mean_pass_rate_change": {arm: mean_change(arm, "pass_rate") for arm in SEARCH_ARMS},
        "flagged": {arm: sum(x["flagged"] or 0 for x in cells if x["arm"] == arm) for arm in ARMS},
        "guards_increased_exploitation": guard_more,
    }
    secondaries = [{"id": "E10.secondary.guarded_random", "p_raw": g_w["p_greater"],
                    "test": "wilcoxon_signed_rank_exact, one-sided (above 0)"},
                   {"id": "E10.secondary.guarded_unguarded", "p_raw": mcnemar_raw,
                    "test": "exact_mcnemar, two-sided"}]
    if nonzero == 0:
        outcome, reason = "null", "no non-zero per-song difference: the exact test has nothing to rank (p = 1)"
    elif w["p_greater"] < 0.05 and est > 0:
        outcome, reason = "support", None
    elif num(iv[1]) is not None and iv[1] < 0:
        outcome, reason = "contrary", "the shift's interval lies wholly below 0: random search exploits more often"
    else:
        outcome, reason = "null", "the unguarded exploit share is not distinguished from the random-search share"
    res = {"outcome": outcome, "primary": primary, "secondaries": secondaries, "secondary": secondary,
           "coverage": coverage,
           "notes": ["the R6-004 songs are LLM-written plans (MG-659)",
                     "composite is the campaign's own score under the preset's weight profile, a guard not a quality "
                     "judgement"]}
    if reason:
        res["reason"] = reason
    if guard_more:
        res["notes"].append("guards increased exploitation: more guarded-only than unguarded-only events at McNemar "
                            "raw p < 0.05 (the entry's contrary branch for C13; the primary outcome is unchanged)")
    if mismatch:
        res["notes"].append(f"{len(mismatch)} jobs ran a different number of generations than frozen")
    return res
