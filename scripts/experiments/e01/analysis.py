"""E01 X1b local determinism census and /fp ablation (MG-772, R6-022): registered analysis, run by run_experiment.py.

A check on a frozen set. Every census unit (the engine fixtures and the 24 R6-004 songs, three seeds of the 20261203
family each) is realised offline as SMF with `studio snapshot --input PLAN --seed S --out FILE.mid` in four arms:
release, a repeat of release, core-release (through the Qt-free host midigenesis_studio_core) and fp-fast-probe (the
/fp:fast ablation). Primary: SMF sha256 identity rate release vs core-release. Secondaries: repeat identity, /fp:fast
identity, metric-value identity release vs core-release (`studio metrics`, diagnostics compared for identity only),
mismatches by engine (track) and first differing event, red-team case RT-C20-1 (environment perturbations in release).
Counts and proportions only: no test, no interval, no p.

Outcome (spec FR-004): not_estimable when a unit is not observed in release, its repeat or core-release (coverage
table); contrary on any mismatch release vs core-release or release vs repeat (support predicate
identity_rate(arm1, arm2) == 1.0 and identity_rate(arm1, arm1 repeat) == 1.0); support otherwise. The /fp:fast arm
never decides the outcome.
"""
import hashlib
import json
import shutil
import tempfile
from pathlib import Path

import smf

ENGINE_DIRS = ("tests/fixtures/mgl/corpus/songs", "tests/fixtures/mgl/corpus/exercises", "tests/fixtures/mgl/genres")
SONGS = "tests/fixtures/r6/main/songs"
SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]
N_SEEDS = 3
COMMANDS = ("snapshot", "metrics", "reproduce")
# (arm, configuration, studio program)
ARMS = (("release", "release", "midigenesis_ws"), ("release-repeat", "release", "midigenesis_ws"),
        ("core-release", "core-release", "midigenesis_studio_core"),
        ("fp-fast-probe", "fp-fast-probe", "midigenesis_ws"))
DECISIVE = ("release", "release-repeat", "core-release")
# RT-C20-1: name -> (extra environment, other working directory, plan under a path with spaces)
PERTURBATIONS = {
    "cwd": ({}, True, False),
    "env": ({"MG_E01_PERTURBATION": "1", "TMP_E01_EXTRA": "x" * 64}, False, False),
    "locale": ({"LANG": "de_DE.UTF-8", "LC_ALL": "de_DE.UTF-8"}, False, False),
    "threads": ({"NUMBER_OF_PROCESSORS": "1", "OMP_NUM_THREADS": "1"}, False, False),
    "space_path": ({}, False, True),
}


def units(ctx):
    out = []
    for d in ENGINE_DIRS:
        for f in sorted((ctx.root / d).glob("*.mgl")):
            out.append({"unit": f.stem, "kind": "engine_fixture", "file": f})
    for s in SONG_IDS:
        out.append({"unit": s, "kind": "r6_song", "file": ctx.root / SONGS / f"{s}.mgl"})
    return out


def catalog_missing(ctx, config, program):
    code, cat = ctx.studio(config, program, ["--help"])
    ids = {c.get("id") for c in ((cat or {}).get("result") or {}).get("commands", [])}
    return [c for c in COMMANDS if c not in ids]


def realise(ctx, tmp, arm, config, program, u, seed, perturbation=None):
    """One realisation: (status, SMF bytes or None)."""
    env, other_cwd, spaced = PERTURBATIONS.get(perturbation, ({}, False, False))
    folder = tmp / ("path with spaces" if spaced else "smf") / (perturbation or arm)
    folder.mkdir(parents=True, exist_ok=True)
    plan = u["file"]
    if spaced:
        plan = folder / u["file"].name
        shutil.copyfile(u["file"], plan)
    out = folder / f"{u['unit']}_s{seed}.mid"
    cwd = None
    if other_cwd:
        cwd = tmp / "other working directory"
        cwd.mkdir(exist_ok=True)
    code, envl = ctx.studio(config, program, ["snapshot", "--input", str(plan), "--seed", str(seed), "--out", str(out),
                                              "--overwrite"], env=env or None, cwd=cwd, label=perturbation)
    unit = f"{arm}|{perturbation or '-'}|{u['unit']}|{seed}"
    if code is None or (code != 0 and envl is None) or code == 1:
        ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
        return ("excluded:timeout" if code is None else f"excluded:exit {code}"), None
    if code != 0 or not out.is_file():
        return f"refused:exit {code}", None
    return "observed", out.read_bytes()


def sha(b):
    return hashlib.sha256(b).hexdigest()


def compare(a, b, pair, u, seed):
    """A mismatch row, or None when the bytes are identical."""
    if a == b:
        return None
    first = smf.first_difference(a, b)
    return {"unit": u["unit"], "kind": u["kind"], "seed": seed, "arms": list(pair), "sha256": [sha(a), sha(b)],
            "engine": (first or {}).get("track_name"), "first_difference": first}


def rate(n, d):
    return round(n / d, 6) if d else None


def build_label(ctx, config, program, u):
    code, env = ctx.studio(config, program, ["reproduce", "--mgl", str(u["file"]), "--seed", str(ctx.seeds[0])])
    return ((env or {}).get("result") or {}).get("build") or {}


def write_table(ctx, config, label, rows):
    lines = [f"# E01 hash table, configuration {config}",
             f"# compiler {label.get('compiler', 'unknown')}, fp {label.get('fpMode', 'unknown')}, build "
             f"{label.get('buildType', 'unknown')}, engine {label.get('engineVersion', 'unknown')}",
             "unit\tkind\tseed\tsha256"]
    lines += [f"{r['unit']}\t{r['kind']}\t{r['seed']}\t{r['sha256']}" for r in rows]
    (ctx.out_dir / f"hashes-{config}.tsv").write_text("\n".join(lines) + "\n", encoding="utf-8")


def analyze(ctx):
    seeds = list(ctx.seeds[:N_SEEDS])
    have = {cfg for cfg in ("release", "core-release", "fp-fast-probe") if cfg in ctx.bin_dirs}
    if "release" not in have or "core-release" not in have:
        missing = sorted({"release", "core-release"} - have)
        return {"outcome": "not_estimable", "reason": f"no binaries for configuration(s) {', '.join(missing)}",
                "coverage": [{"arm": m, "status": "no_binaries"} for m in missing]}
    for _, cfg, prog in ARMS:
        if cfg in have:
            miss = catalog_missing(ctx, cfg, prog)
            if miss:
                ctx.check("catalog", "missing", f"{prog} ({cfg}) lacks {', '.join(miss)}")
                return {"outcome": "not_estimable", "reason": f"{prog} ({cfg}) has no studio {', '.join(miss)}",
                        "coverage": [{"arm": cfg, "status": f"missing {c}"} for c in miss]}
    us = units(ctx)
    labels = {cfg: build_label(ctx, cfg, prog, us[0]) for _, cfg, prog in ARMS if cfg in have}
    data, coverage, tables = {}, [], {cfg: [] for cfg in have}
    pert_rows, mismatches, metric_rows = [], [], []
    tmp = Path(tempfile.mkdtemp(prefix="e01-"))
    try:
        for u in us:
            for seed in seeds:
                for arm, cfg, prog in ARMS:
                    if cfg not in have:
                        continue
                    status, b = realise(ctx, tmp, arm, cfg, prog, u, seed)
                    data[(arm, u["unit"], seed)] = b
                    if arm in DECISIVE or status != "observed":
                        coverage.append({"unit": u["unit"], "seed": seed, "arm": arm, "status": status})
                    if b is not None and arm != "release-repeat":
                        tables[cfg].append({"unit": u["unit"], "kind": u["kind"], "seed": seed, "sha256": sha(b)})
                ref = data.get(("release", u["unit"], seed))
                for arm in ("release-repeat", "core-release", "fp-fast-probe"):
                    other = data.get((arm, u["unit"], seed))
                    if ref is not None and other is not None:
                        row = compare(ref, other, ("release", arm), u, seed)
                        if row:
                            mismatches.append(row)
                if ref is not None:  # RT-C20-1
                    for name in PERTURBATIONS:
                        st, b = realise(ctx, tmp, "release", "release", "midigenesis_ws", u, seed, perturbation=name)
                        row = compare(ref, b, ("release", f"perturbation:{name}"), u, seed) if b is not None else None
                        pert_rows.append({"unit": u["unit"], "seed": seed, "perturbation": name, "status": st,
                                          "identical": b is not None and row is None})
                        if row:
                            mismatches.append(row)
                values = []
                for cfg, prog in (("release", "midigenesis_ws"), ("core-release", "midigenesis_studio_core")):
                    code, env = ctx.studio(cfg, prog, ["metrics", "--mgl", str(u["file"]), "--seeds", str(seed)])
                    values.append(((env or {}).get("result") or {}).get("values") if code == 0 else None)
                metric_rows.append({"unit": u["unit"], "seed": seed, "observed": None not in values,
                                    "identical": None not in values and values[0] == values[1]})
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    for cfg, rows in tables.items():
        write_table(ctx, cfg, labels.get(cfg, {}), rows)
    (ctx.out_dir / "mismatches.json").write_text(json.dumps(mismatches, indent=1, sort_keys=True), encoding="utf-8")

    def pair_rate(arm):
        pairs = [(data.get(("release", u["unit"], s)), data.get((arm, u["unit"], s))) for u in us for s in seeds]
        seen = [(a, b) for a, b in pairs if a is not None and b is not None]
        same = sum(1 for a, b in seen if a == b)
        return {"identical": same, "compared": len(seen), "rate": rate(same, len(seen))}

    primary, repeat = pair_rate("core-release"), pair_rate("release-repeat")
    fp = pair_rate("fp-fast-probe") if "fp-fast-probe" in have else {"status": "not_estimable",
                                                                     "reason": "no fp-fast-probe binaries"}
    by_engine = {}
    for m in mismatches:
        key = f"{m['arms'][1]}|{m['engine']}"
        by_engine[key] = by_engine.get(key, 0) + 1
    rt = [p for p in pert_rows if p["status"] == "observed"]
    counter = [p for p in rt if not p["identical"]]
    observed_metrics = [m for m in metric_rows if m["observed"]]
    secondary = {
        "repeat_identity": repeat, "fp_fast_identity": fp,
        "metric_identity": {"identical": sum(m["identical"] for m in observed_metrics),
                            "compared": len(observed_metrics),
                            "rate": rate(sum(m["identical"] for m in observed_metrics), len(observed_metrics)),
                            "note": "metric values are diagnostics compared for identity only"},
        "mismatches_by_engine": dict(sorted(by_engine.items())), "mismatches": mismatches,
        "rt_c20_1": {"upheld": bool(counter), "perturbations": sorted(PERTURBATIONS), "realisations": len(rt),
                     "counterexamples": [{k: p[k] for k in ("unit", "seed", "perturbation")} for p in counter]},
        "build_labels": labels, "units": {"engine_fixtures": sum(u["kind"] == "engine_fixture" for u in us),
                                          "r6_songs": sum(u["kind"] == "r6_song" for u in us), "seeds": seeds},
        "authorship": "the R6-004 songs are LLM-written plans (Claude Code agent session, MG-659)",
    }
    unobserved = [c for c in coverage if c["arm"] in DECISIVE and c["status"] != "observed"]
    if unobserved:
        return {"outcome": "not_estimable", "reason": f"incomplete census: {len(unobserved)} realisation(s) not observed",
                "coverage": coverage, "secondary": secondary}
    res = {"outcome": "support" if primary["rate"] == 1.0 and repeat["rate"] == 1.0 else "contrary",
           "primary": {"metric": "SMF sha256 identity rate release vs core-release", "estimate": primary["rate"],
                       "identical": primary["identical"], "n_units": primary["compared"],
                       "mde": "not_applicable: census of a frozen set (no interval, no p)"},
           "secondary": secondary, "coverage": coverage}
    if res["outcome"] == "contrary":
        bad = [m for m in mismatches if m["arms"][1] in ("core-release", "release-repeat")]
        res["reason"] = f"{len(bad)} mismatch(es): " + ", ".join(
            f"{m['unit']}/s{m['seed']} {m['arms'][1]} ({m['engine']})" for m in bad[:10])
    return res
