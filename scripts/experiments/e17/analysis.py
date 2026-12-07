"""E17 seam baseline (MG-785, R6-055): registered analysis, run by run_experiment.py.

The 24 R6-004 plans x seeds 20261203..20261207 x engine modes `default` and `boundary-aware`, realised through the
studio CLI. Every seam number is scored on the unhumanised realisation (humanize off, groove 0; deviation log M4a); the
default user realisation of the same plan and seed (no --humanize/--groove) is analysed only for the note-identity check
and as a scope diagnostic. The studio route (MG-891) is found by one adapter, `studio_route`.

Route (MG-891, research rulings 2026-12-06): `--input` and `--seed` are global studio options; every call passes
`--seed S`, so `seams` and `realisation` are the seed-S song. The .mgl route has no humanised path, so per call the
runner asserts `realisation` = seed S, humanize off and groove 0; analyze's `scored_notes.notes_sha256` must equal the
`realisation.notes_sha256` snapshot reports for the notes it realised (same rule; the SMF writer may shorten
same-pitch overlaps, so the SMF bytes are not the reference); the step-6 identity
check against the default user realisation is reported as `holds by construction` when that call's realisation shows
humanize off and groove 0, and is computed otherwise (never skipped silently).

Rulings applied here (docs/lab/paper/v2/deviation-log.md, E17 rows of 2026-12-05 and 2026-12-06; spec
specs/785-mg-785-e17-seam-baseline/spec.md):
- B3: a boundary counts 1 only when its `cadence_subtype` is PAC, IAC or HC; the registry song value is never read.
- B1: an undefined boundary counts 0 and stays in the denominator; the undefined share, its paired shift, the
  defined-only secondary and the worst/best-case bounds are reported; when definability moves with the arm, support
  also needs the defined-only shift > 0 with its CI above 0, else the outcome is null (definability confound).
- M4a: no number without humanize off, groove 0 and the scored-notes sha256 for every scored realisation; a song whose
  unhumanised and default realisations differ in notes (pitch sequence per track) is void.
- M6: secondaries in raw units (pitch jump semitones; density step signed and absolute in notes per beat; harmonic
  continuity), two-sided exact Wilcoxon, raw p only (the Holm family is applied in R6-090), no claim.
- MG-766 off: the boundary-aware SMF must equal a run with the transition engine off; a difference lists the song and
  makes its density step by_construction. The contrast is the effect of the R6-200 melody engine.
- sep/1 (MG-890): polyphonic songs and no voice separation reported -> not_estimable (`sep1_missing`), strata shown.
- Exploratory transition secondary (owner decision 2026-12-06): difference in differences on the variant plans, no p.

Outcome (spec FR-004): support when the one-sided exact Wilcoxon p < 0.05 and the HL shift > 0 (Holm runs once in
R6-090); contrary when the HL shift < 0 with its 95% CI below 0; null otherwise.
"""
import hashlib
import json

import smf
import stats

SEEDS = [20261203, 20261204, 20261205, 20261206, 20261207]
MODES = ("default", "boundary-aware")
HITS = ("PAC", "IAC", "HC")
PAIRS = (("main-02", "main-03"), ("main-13", "main-15"))  # related by construction (deviation log 2026-12-06)
VARIANT_DIR = "docs/lab/round6/e17-transition-variants"
VARIANT_SET_SHA256 = "aa7fac016fe0e09b1eac2cf5f9847139bfc8ceca3f81ba54dc7b604630db585c"
ALPHA, MARGIN, DEFINABILITY_SHIFT = 0.05, 0.05, 0.10
MDE = 0.55  # registered: d 0.55 at the family level (RP-175)
GLOBAL_OPTIONS = ("input", "seed")  # studio global options, not in any command's params_schema (MG-891)
SNAPSHOT_PARAMS = ("engine_mode", "out", "humanize", "groove")
ANALYZE_PARAMS = ("all", "engine_mode", "humanize", "groove")
SECONDARIES = ("pitch_jump_semitones", "density_step_signed", "density_step_abs", "harmonic_continuity")
BY_CONSTRUCTION = {"seam.closing_tonic": "boundary-aware arm (MG-760 places closing tones); not an E17 metric",
                   "seam.closing_long_note": "boundary-aware arm (MG-760 places long final notes); not an E17 metric"}


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def find(obj, key, default=None):
    """The first value stored under `key` anywhere in an envelope (depth first), or `default`."""
    if isinstance(obj, dict):
        if key in obj:
            return obj[key]
        items = list(obj.values())
    elif isinstance(obj, list):
        items = obj
    else:
        return default
    for v in items:
        got = find(v, key, None)
        if got is not None:
            return got
    return default


def metric_values(env):
    """{metric id: {"normalised": value}} from studio analyze: `report.metrics` is a list of {id, value, unknown}."""
    report = find(env, "report")
    m = report.get("metrics") if isinstance(report, dict) else find(env, "metrics")
    if isinstance(m, list):
        m = {e.get("id"): {"normalised": None if e.get("unknown") else e.get("value")} for e in m if isinstance(e, dict)}
    return m or {}


def fallback_warning(w):
    """A TRANSITION engine fallback: studio prints warnings as text ("input: mgl.compile.engine_fallback: ...")."""
    text = w if isinstance(w, str) else json.dumps(w)
    return "mgl.compile.engine_fallback" in text and "TRANSITION" in text


def overlap_block(records):
    by_song = {}
    for (s, _, _), r in records.items():
        if r and isinstance(r.get("overlap_rewrites"), int):
            by_song[s] = by_song.get(s, 0) + r["overlap_rewrites"]
    return {"by_song": {s: n for s, n in sorted(by_song.items()) if n},
            "total": sum(by_song.values()),
            "units_reported": sum(1 for r in records.values() if r and isinstance(r.get("overlap_rewrites"), int)),
            "note": "seams are scored on the realised (in-memory) notes; the kept .mid shortens these same-pitch "
                    "overlaps, so the file differs from the scored notes there"}


def defined_mean(values):
    v = [x for x in values if x is not None]
    return sum(v) / len(v) if v else None


# ----------------------------------------------------------------------------------------------- studio route (MG-891)
def studio_route(catalog):
    """The one adapter to the MG-891 route: `studio snapshot` (realise one plan, seed and engine mode, unhumanised, to
    SMF) and `studio analyze --all` (per-boundary `seams` block for the same realisation). Returns {missing: [...],
    melody_only: mode or None}; a non-empty `missing` refuses the run before anything is realised."""
    cmds = {c.get("id"): (c.get("params_schema") or {}).get("properties") or {}
            for c in (catalog or {}).get("result", {}).get("commands", [])}
    missing = []
    for cid, need in (("snapshot", SNAPSHOT_PARAMS), ("analyze", ANALYZE_PARAMS)):
        if cid not in cmds:
            missing.append(f"studio {cid}")
        else:
            missing += [f"studio {cid} --{p.replace('_', '-')}" for p in need if p not in cmds[cid]]
    modes = (cmds.get("snapshot", {}).get("engine_mode") or {}).get("enum") or []
    melody = [m for m in modes if m not in MODES and "melody" in m]
    return {"missing": missing, "melody_only": melody[0] if melody else None}


def snapshot_args(plan, seed, mode, out):
    return ["snapshot", "--input", plan, "--seed", seed, "--engine-mode", mode, "--humanize", "off", "--groove", "0",
            "--out", out]


def analyze_args(plan, seed, mode, unhumanised=True):
    """unhumanised: the scored call (asserts humanize off, groove 0); otherwise the default user realisation."""
    tail = ["--humanize", "off", "--groove", "0"] if unhumanised else []
    return ["analyze", "--all", "--input", plan, "--seed", seed, "--engine-mode", mode] + tail


def realisation_ok(env, seed, need_unhumanised=True):
    r = find(env, "realisation") or {}
    ok = str(r.get("seed")) == str(seed)
    if need_unhumanised:
        ok = ok and r.get("humanize") in (False, "off") and r.get("groove") in (0, 0.0)
    return ok


# ------------------------------------------------------------------------------------------------ one realisation
def bar_of(tick, ppq, metres):
    """(start, length) of the bar holding `tick` under the SMF metre map (4/4 when none)."""
    ms = sorted(metres) or [(0, 4, 4)]
    start, num, den, i = 0, 4, 4, 0
    while True:
        while i < len(ms) and ms[i][0] <= start:
            num, den, i = ms[i][1], ms[i][2], i + 1
        length = ppq * 4 * num // den
        if tick < start + length:
            return start, length
        start += length


def density(song, notes, boundary_tick):
    """(a, b): note onsets of all tracks (duration > 0) per quarter note in the bar holding B (a) and in the bar
    holding B - 1 (b), as the frozen seam contract defines them."""
    ppq, metres = song["ppq"], smf.metre_map(song)
    out = []
    for t in (boundary_tick, boundary_tick - 1):
        start, length = bar_of(max(t, 0), ppq, metres)
        n = sum(1 for nt in notes if nt[3] > 0 and start <= nt[1] < start + length)
        out.append(n / (length / ppq))
    return out[0], out[1]


def boundary_rows(seams, smf_bytes, problems):
    song = smf.read(smf_bytes) if smf_bytes else None
    notes = smf.notes(song) if song else []
    rows = []
    for b in seams.get("boundaries") or []:
        values = b.get("values") or {}
        sub = b.get("cadence_subtype")
        row = {"index": b.get("index"), "section_after": b.get("section_after"), "subtype": sub,
               "hit": 1 if sub in HITS else 0, "defined": sub is not None,
               "pitch_jump_semitones": values.get("seam.pitch_jump"),
               "harmonic_continuity": values.get("seam.harmonic_continuity"),
               "density_step_signed": None, "density_step_abs": None}
        if song is not None and isinstance(b.get("tick"), int):
            a, bb = density(song, notes, b["tick"])
            rel, reported = (abs(a - bb) / max(a, bb) if max(a, bb) > 0 else None), values.get("seam.density_step")
            if reported is not None and (rel is None or abs(rel - reported) > 1e-9):
                problems.append(f"boundary {b.get('index')}: density from the SMF {rel} != reported {reported}")
            else:
                row["density_step_signed"], row["density_step_abs"] = a - bb, abs(a - bb)
        rows.append(row)
    return rows


def realise(ctx, plan, song, seed, mode, plan_set, melody_only=None):
    """Snapshot plus the two analyses of one (plan, seed, mode); None on a technical failure (excluded, listed)."""
    unit = f"{plan_set}/{song}/s{seed}/{mode}"
    folder = ctx.out_dir / "realised" / plan_set
    folder.mkdir(parents=True, exist_ok=True)
    out = folder / f"{song}_{mode}_s{seed}.mid"
    calls = [snapshot_args(plan, seed, mode, str(out)), analyze_args(plan, seed, mode),
             analyze_args(plan, seed, mode, unhumanised=False)]
    envs = []
    for args in calls:
        code, env = ctx.studio("release", "midigenesis_ws", args)
        if code is None or code != 0 or env is None:
            ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
            return None
        envs.append(env)
    smf_bytes = out.read_bytes() if out.is_file() else b""
    seams, seams_default = find(envs[1], "seams") or {}, find(envs[2], "seams") or {}
    scored, scored_default = seams.get("scored_notes") or {}, seams_default.get("scored_notes") or {}
    snap_notes = (find(envs[0], "realisation") or {}).get("notes_sha256")
    default_real = find(envs[2], "realisation") or {}
    by_construction = realisation_ok(envs[2], seed) and default_real.get("source", "mgl_plan") == "mgl_plan"
    identity = ([t.get("identity_sha256") for t in scored.get("tracks") or []]
                == [t.get("identity_sha256") for t in scored_default.get("tracks") or []] and bool(scored.get("tracks")))
    problems = []
    rec = {
        "unit": unit, "smf_sha256": sha(smf_bytes) if smf_bytes else None,
        # per call: realisation = seed S, humanize off, groove 0 (snapshot and the scored analyze); default call: seed S
        "assert_ok": realisation_ok(envs[0], seed) and realisation_ok(envs[1], seed)
        and realisation_ok(envs[2], seed, need_unhumanised=False) and bool(scored.get("notes_sha256")),
        "notes_sha256": scored.get("notes_sha256"),
        "smf_notes_match": bool(scored.get("notes_sha256")) and scored.get("notes_sha256") == snap_notes,
        "identity_same": identity,
        "overlap_rewrites": (find(envs[0], "output") or {}).get("overlap_rewrites"),
        "identity_check": "holds by construction" if by_construction and identity else "computed",
        "scope": seams.get("cadence_scope"), "default_scope": seams_default.get("cadence_scope"),
        "sep1": seams.get("voice_separation") == "sep/1" or "sep/1" in (seams.get("cadence_scope_flags") or []),
        "boundaries": boundary_rows(seams, smf_bytes, problems),
        "metrics": {k: v.get("normalised") for k, v in metric_values(envs[1]).items()
                    if not k.startswith("seam.") and isinstance(v, dict)
                    and isinstance(v.get("normalised"), (int, float)) and not isinstance(v.get("normalised"), bool)},
        "transition_counts": find(envs[1], "transition_counts") or {},
        "transition_fallback": any(fallback_warning(w) for w in find(envs[1], "warnings") or []),
        "density_problems": problems, "mg766_differs": None,
    }
    if mode == "boundary-aware":
        if melody_only:
            off = folder / f"{song}_{melody_only}_s{seed}.mid"
            code, env = ctx.studio("release", "midigenesis_ws", snapshot_args(plan, seed, melody_only, str(off)))
            if code == 0 and off.is_file():
                rec["mg766_differs"] = sha(off.read_bytes()) != rec["smf_sha256"]
        else:  # adapter note: no transition-off mode; an MG-766 change shows as a non-zero transition rule count
            rec["mg766_differs"] = sum(v for v in rec["transition_counts"].values() if isinstance(v, (int, float))) > 0
    return rec


# ------------------------------------------------------------------------------------------------ song values
def seed_values(rec):
    """Per (song, seed, mode): the primary rate, the undefined share and the secondary means."""
    rows = rec["boundaries"]
    n = len(rows)
    out = {"rate": sum(r["hit"] for r in rows) / n if n else None,
           "undefined": sum(not r["defined"] for r in rows) / n if n else None,
           "hits": sum(r["hit"] for r in rows), "undefined_n": sum(not r["defined"] for r in rows), "n": n}
    for k in SECONDARIES:
        out[k] = defined_mean(r[k] for r in rows)
    return out


def raw_table(ctx, records, population):
    """C13: E39's raw table of the primary: per scored song (voids and out-of-scope songs are not in the population)
    and seed, the boundary-aware minus default rate (null when a mode has no boundary); a seed without both
    realisations is a technical failure (stats.raw_arm_rows over the paired seeds, as song_table)."""
    rows = []
    for s in population:
        paired = [sd for sd in SEEDS if all(records.get((s, sd, m)) for m in MODES)]
        a, b = ({sd: seed_values(records[(s, sd, m)])["rate"] for sd in paired} for m in ("boundary-aware", "default"))
        rows += stats.raw_arm_rows(s, "default", SEEDS, a, b)
    stats.write_raw_table(ctx.out_dir, rows, "default")


def hl(diffs):
    row = stats.hodges_lehmann(diffs)
    return {"estimate": row["estimate"], "interval": list(row["interval"]), "n_units": row["n_units"],
            "zeros": row["zeros"], "method": "hodges_lehmann + percentile_bootstrap_ci (10000, seed 20261203)"}


def no_p(block):
    return dict(block, note="descriptive: no p-value")


def song_table(records, songs):
    """{song: {mode: {quantity: seed mean over paired seeds}}} plus per-song seed lists."""
    table = {}
    for s in songs:
        paired = [sd for sd in SEEDS if all(records.get((s, sd, m)) for m in MODES)]
        if not paired:
            continue
        table[s] = {m: {} for m in MODES}
        table[s]["seeds"] = paired
        for m in MODES:
            vals = [seed_values(records[(s, sd, m)]) for sd in paired]
            for k in vals[0]:
                table[s][m][k] = defined_mean(v[k] for v in vals)
    return table


def diffs_of(table, songs, key):
    out = []
    for s in songs:
        a, b = table[s]["boundary-aware"].get(key), table[s]["default"].get(key)
        if a is not None and b is not None:
            out.append(a - b)
    return out


def primary_block(diffs):
    w = stats.wilcoxon_signed_rank(diffs)
    sign = stats.sign_test(diffs)
    row = hl(diffs)
    use_sign = not w.get("exact", False)
    return {"metric": "cadence-at-boundary rate (PAC/IAC/HC per boundary, undefined = 0, song = seed mean), "
                      "boundary-aware minus default",
            "estimate": row["estimate"], "interval": row["interval"],
            "p_raw": sign["p_greater"] if use_sign else w["p_greater"],
            "test": "sign_test (fallback: exact Wilcoxon not computable)" if use_sign
            else "wilcoxon_signed_rank_exact, one-sided (boundary-aware above default)",
            "mde": MDE, "mde_unit": "standardised effect d at the family level (RP-175)",
            "n_units": len(diffs), "nonzero": w["n"], "w_plus": w["w_plus"], "w_minus": w["w_minus"],
            "fallback_sign_counts": {"positive": sign["positive"], "negative": sign["negative"],
                                     "zeros": sign["zeros"]},
            "method": row["method"]}


def grade(pb):
    est, iv = pb["estimate"], pb["interval"]
    if pb["p_raw"] < ALPHA and est > 0:
        return "support"
    if est < 0 and iv[1] < 0:
        return "contrary"
    return "null"


def defined_only(records, table, songs):
    """Rate over boundaries defined in both arms of a song (paired by section index), seed mean; songs without one
    are dropped from this secondary only."""
    diffs, dropped = [], []
    for s in songs:
        per_seed = []
        for sd in table[s]["seeds"]:
            a = {r["index"]: r for r in records[(s, sd, "boundary-aware")]["boundaries"]}
            b = {r["index"]: r for r in records[(s, sd, "default")]["boundaries"]}
            both = [i for i in a if i in b and a[i]["defined"] and b[i]["defined"]]
            if both:
                per_seed.append((sum(a[i]["hit"] for i in both) - sum(b[i]["hit"] for i in both)) / len(both))
        if per_seed:
            diffs.append(sum(per_seed) / len(per_seed))
        else:
            dropped.append(s)
    return dict(no_p(hl(diffs)), dropped=dropped)


def bounds(table, songs):
    """Worst case: undefined -> 1 in the default arm, 0 in the boundary-aware arm; best case: the reverse."""
    worst, best = [], []
    for s in songs:
        a, b = table[s]["boundary-aware"], table[s]["default"]
        if not (a["n"] and b["n"]):
            continue
        worst.append(a["hits"] / a["n"] - (b["hits"] + b["undefined_n"]) / b["n"])
        best.append((a["hits"] + a["undefined_n"]) / a["n"] - b["hits"] / b["n"])
    return {"worst_case": no_p(hl(worst)), "best_case": no_p(hl(best))}


def secondaries(table, songs, records):
    rows = []
    for k in SECONDARIES:
        d = diffs_of(table, songs, k)
        w = stats.wilcoxon_signed_rank(d)
        rows.append(dict(hl(d), id=f"E17.secondary.{k}", p_raw=w["p_two_sided"],
                         test="wilcoxon_signed_rank_exact, two-sided", claim="none (M6)"))
    pj = [min(1.0, table[s][m]["pitch_jump_semitones"] / 12.0) for s in songs for m in MODES
          if table[s][m]["pitch_jump_semitones"] is not None]
    metrics = sorted({k for r in records.values() if r for k in r["metrics"]})
    for k in metrics:
        d = []
        for s in songs:
            vals = {m: defined_mean(records[(s, sd, m)]["metrics"].get(k) for sd in table[s]["seeds"]) for m in MODES}
            if None not in vals.values():
                d.append(vals["boundary-aware"] - vals["default"])
        if not d:
            continue
        t = stats.tost_paired(d, MARGIN)
        rows.append({"id": f"E17.secondary.noninferiority.{k}", "p_raw": t["p_tost"], "estimate": t["estimate"],
                     "interval_90": t["interval90"], "margin": MARGIN, "equivalent": t["equivalent"],
                     "different": t["different"], "equivalence": t["outcome"], "n_units": len(d),
                     "test": "tost (paired Wilcoxon, margin 0.05)", "claim": "none"})
    family = {"members": [f"E17.secondary.{k}" for k in SECONDARIES], "rule": "Holm within the entry (M6), applied in "
              "R6-090; the multiplicity registry lists these under E17:exploratory (BH): divergence reported"}
    info = {"pitch_jump_saturated_mean": defined_mean(pj), "note": "saturated min(1, mean/12), for information only"}
    return rows, family, info


# ------------------------------------------------------------------------------------------------ exploratory
def variant_set(root):
    """(status, detail, {song: plan path}) for the exploratory variant plans; never affects the primary."""
    folder = root / VARIANT_DIR
    man = folder / "manifest.sha256"
    if not man.is_file():
        return "not_run", f"variant folder {VARIANT_DIR} missing", {}
    data = man.read_bytes()
    if sha(data) != VARIANT_SET_SHA256:
        return "refused", f"set hash {sha(data)} != {VARIANT_SET_SHA256}", {}
    plans = {}
    for line in data.decode("utf-8").splitlines():
        if not line.strip():
            continue
        digest, name = line.split(None, 1)
        p = folder / name.lstrip("*").strip()
        if not p.is_file() or sha(p.read_bytes()) != digest:
            return "refused", f"plan {name.strip()} does not match manifest.sha256", {}
        plans[p.stem] = p
    return "run", "set hash and plan hashes match", plans


def exploratory(ctx, original, songs, route):
    status, detail, plans = variant_set(ctx.root)
    block = {"label": "exploratory, unregistered, claim-free (owner decision 2026-12-06); no p-value",
             "status": status, "detail": detail, "set_sha256": VARIANT_SET_SHA256}
    if status != "run":
        return block
    variant = {}
    for s in songs:
        if s not in plans:
            continue
        for sd in SEEDS:
            for m in MODES:
                variant[(s, sd, m)] = realise(ctx, str(plans[s]), s, sd, m, "variant")
    fallback = sorted({s for (s, _, _), r in variant.items() if r and r["transition_fallback"]})
    keep = [s for s in songs if s in plans and s not in fallback]
    vt, ot = song_table(variant, keep), song_table(original, keep)
    keep = [s for s in keep if s in vt and s in ot]
    rows = {}
    for name, key in (("seam.pitch_jump (semitones)", "pitch_jump_semitones"),
                      ("seam.harmonic_continuity", "harmonic_continuity"), ("seam.cadence_at_boundary", "rate")):
        d = []
        for s in keep:
            v = [vt[s][m][key] for m in ("boundary-aware", "default")] + [ot[s][m][key] for m in ("boundary-aware",
                                                                                                    "default")]
            if None not in v:
                d.append((v[0] - v[1]) - (v[2] - v[3]))
        rows[name] = no_p(hl(d))
    counts = {}
    for (s, _, m), r in variant.items():
        if r and m == "boundary-aware":
            for k, v in r["transition_counts"].items():
                counts[k] = counts.get(k, 0) + v
    block.update(did="(variant BA - variant default) - (original BA - original default), per song (seed mean)",
                 rows=rows, manipulation_check={"transition_rule_counts": counts}, excluded_fallback=fallback,
                 by_construction=["seam.closing_tonic", "seam.closing_long_note", "seam.density_step"])
    return block


# ------------------------------------------------------------------------------------------------ analyze
def refuse(reason, coverage, **extra):
    return dict({"outcome": "not_estimable", "reason": reason, "coverage": coverage}, **extra)


def strata_block(table, songs, poly):
    out = {}
    for name, members in (("monophonic", [s for s in songs if s not in poly]), ("polyphonic", sorted(poly))):
        d = diffs_of(table, [s for s in members if s in table], "rate")
        out[name] = dict(no_p(hl(d)), songs=len(d), label="diagnostic stratum, never pooled or graded")
    return out


def analyze(ctx):
    if not ctx.bin_dirs.get("release"):
        return refuse("no_binaries", [{"unit": "build", "status": "no_binaries"}])
    if list(ctx.seeds[:5]) != SEEDS:
        return refuse("seeds_differ", [{"unit": "seeds", "status": f"{ctx.seeds[:5]} != {SEEDS}"}])
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    route = studio_route(catalog if code == 0 else None)
    if route["missing"]:
        ctx.check("studio_route", "missing", "; ".join(route["missing"]))
        return refuse("studio_route_missing", [{"unit": m, "status": "missing"} for m in route["missing"]],
                      note="the E17 studio route arrives with MG-891; nothing was realised")
    plans = {p.stem: p for p in sorted((ctx.root / "tests/fixtures/r6/main/songs").glob("*.mgl"))}
    songs = sorted(plans)
    records = {}
    for s in songs:
        for sd in SEEDS:
            for m in MODES:
                records[(s, sd, m)] = realise(ctx, str(plans[s]), s, sd, m, "original", route["melody_only"])
    done = [r for r in records.values() if r]
    if not done or not all(r["assert_ok"] for r in done):
        bad = [r["unit"] for r in done if not r["assert_ok"]]
        return refuse("m4a_assertion_missing", [{"unit": u, "status": "humanize/groove/notes_sha256 not asserted"}
                                                for u in bad] or [{"unit": "all", "status": "nothing realised"}])
    mismatch = [r["unit"] for r in done if not r["smf_notes_match"]]
    if mismatch:  # research ruling 2026-12-06: the analysed notes must be the snapshot's notes
        return refuse("notes_sha256_mismatch", [{"unit": u, "status": "analyze scored_notes.notes_sha256 != snapshot realisation"}
                                                for u in mismatch])
    voids = sorted({s for (s, _, _), r in records.items() if r and not r["identity_same"]})
    live = [s for s in songs if s not in voids]
    table = song_table(records, live)
    excluded_technical = [s for s in live if s not in table]
    live = [s for s in live if s in table]
    out_of_scope = {s for (s, _, _), r in records.items() if r and s in live and str(r["scope"]).startswith("diagnostic")}
    sep1 = all(r["sep1"] for r in done)
    common = {
        "seeds": SEEDS, "voids": voids, "excluded_technical": excluded_technical,
        # research 603b92af9: seams are scored on the in-memory notes; the kept .mid can differ at same-pitch overlaps
        # the SMF writer shortened. Counted per song (summed over seeds and modes) and in total; never hidden.
        "smf_overlap_rewrites": overlap_block(records),
        "identity_check": ("holds by construction" if all(r["identity_check"] == "holds by construction" for r in done)
                           else "computed"),
        "adapter": {"route": "studio snapshot + studio analyze --all (MG-891)",
                    "mg766_off": f"engine mode {route['melody_only']}" if route["melody_only"]
                    else "transition rule counts (no transition-off mode catalogued)"},
        "default_realisation_scope": {m: sum(1 for s in songs if any(
            records.get((s, sd, m)) and str(records[(s, sd, m)]["default_scope"]).startswith("diagnostic")
            for sd in SEEDS)) for m in MODES},
        "density_problems": sorted({p for r in done for p in r["density_problems"]}),
    }
    if out_of_scope and not sep1:
        return refuse("sep1_missing", [{"unit": s, "status": "diagnostic scope, no sep/1"} for s in sorted(out_of_scope)],
                      strata=strata_block(table, live, out_of_scope), **common)
    scored = [s for s in live if s not in out_of_scope]
    raw_table(ctx, records, [s for s in songs if s not in voids and s not in out_of_scope])
    mg766 = sorted({s for (s, _, m), r in records.items() if r and m == "boundary-aware" and r["mg766_differs"]})
    pb = primary_block(diffs_of(table, scored, "rate"))
    outcome, reason = grade(pb), None
    und = hl(diffs_of(table, scored, "undefined"))
    moved = und["interval"][0] > 0 or und["interval"][1] < 0 or abs(und["estimate"]) > DEFINABILITY_SHIFT
    dob = defined_only(records, table, scored)
    if moved and outcome == "support" and not (dob["estimate"] > 0 and dob["interval"][0] > 0):
        outcome, reason = "null", "definability_confound"
    related = {x for p in PAIRS for x in p}
    rows, family, info = secondaries(table, scored, records)
    without = [s for s in scored if s not in related]
    res = dict(common, outcome=outcome, primary=pb, secondaries=rows, secondary_family=family,
               secondary_info=info,
               definability={"undefined_share_shift": no_p(und), "moved": moved, "rule": "CI excludes 0 or |shift| "
                             "> 0.10 -> support also needs the defined-only shift > 0 with CI above 0",
                             "by_song": {s: {m: table[s][m]["undefined"] for m in MODES} for s in scored}},
               defined_only=dob, bounds=bounds(table, scored),
               sensitivity={"without_related_pairs": [list(p) for p in PAIRS],
                            "result": dict(no_p(hl(diffs_of(table, without, "rate"))), n_units=len(without))},
               out_of_scope=sorted(out_of_scope),
               by_construction=dict(BY_CONSTRUCTION, **{"seam.density_step": f"songs changed by MG-766: {mg766}"}),
               mg766_changed=mg766,
               attribution=(f"effect of the R6-200 boundary-aware melody engine; R6-201 (MG-766) present, changing "
                            f"{len(mg766)} of {len(songs)} plans; E17 is not cited for R6-201"),
               exploratory=exploratory(ctx, records, scored, route))
    res["primary"]["by_song"] = {s: {m: table[s][m]["rate"] for m in MODES} for s in scored}
    if reason:
        res["reason"] = reason
    return res
