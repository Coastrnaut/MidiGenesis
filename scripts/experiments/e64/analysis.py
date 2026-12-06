"""E64 X6b metric null control and graded perturbations on varied material (MG-818, R6-228): registered analysis, run by
run_experiment.py.

A check on a frozen set: the 24 R6-004 main songs, every registered metric from `studio analyze --all` (R6-069, the
R6-005 registry report). Null control per song: the project round trip (`studio export --format mgproj`, re-imported by
`analyze`) must equal the song, and the SMF round trip (export as SMF, re-import and export again) must equal the first
SMF. Format loss (research ruling 2026-12-06, docs/lab/paper/v2/deviation-log.md, frozen before any arm runs): a
metric counts as format loss only on the one crossing from plan text to SMF, and only when its value becomes unknown
there or its R6-006 card (`studio metrics card --all`) names the chord map or the section plan as an input; the card
list is written to perturbations.json before any arm runs and every format-loss metric is named with its count. Any
other move on that crossing is a violation, and so is any move in the SMF-to-SMF or the project round trip. Primary:
distinct metrics with a violation on any song (invariant 0). Perturbations: three kinds x three strengths written as SMF from the first SMF's notes (smf.write);
a writer identity (the notes re-written unchanged) must move no metric first. Secondaries, descriptive: per kind and
expected metric the share of songs with a monotone response and Spearman(strength level, |change|); unexpected movers.
Counts, proportions and Spearman values only: no test, no interval, no p.

Outcome (spec FR-007): contrary on any null-control violation (metric named, invalid until fixed);
otherwise not_estimable when a cell is not observed (coverage table); support otherwise. E64 has no null rule.
"""
import json
import hashlib
import math
import random
import re

import smf
import stats

SONGS = [f"main-{n:02d}" for n in range(1, 25)]
SEED = 20261203
SONG_DIR = "tests/fixtures/r6/main/songs"
DRUM_CHANNEL = 9
# The card text that names the chord map or the section plan as an input (definition formula, scope, unknown_when).
CARD_INPUT = re.compile(r"chord[ -]map|chord span|chord event|chord sounding|chords? start|last chord|\bsections?\b|"
                        r"section ENERGY|planned energy", re.I)
# Frozen before the run (E64: "the metrics expected to move listed per perturbation before the run").
KINDS = {
    "displace": {"strengths": [0.05, 0.15, 0.30],
                 "what": "share of pitched non-drum notes moved by -2, -1, +1 or +2 semitones",
                 "expected": ["harmony.scale_alignment", "harmony.chromaticism", "harmony.dissonance_rate",
                              "pitch.class_entropy_weighted", "melody.pitch_entropy", "interval.mean_abs",
                              "song.melody_in_scale_time"]},
    "transpose": {"strengths": [1, 3, 6],
                  "what": "semitones up for every note of the highest pitched non-drum track",
                  "expected": ["harmony.scale_alignment", "harmony.chromaticism", "harmony.dissonance_rate",
                               "song.melody_in_scale_time", "tension.key_distance"]},
    "jitter": {"strengths": [1 / 24, 1 / 12, 1 / 6],
               "what": "largest onset shift in quarter notes (uniform, durations kept, never before 0)",
               "expected": ["expression.microtiming", "rhythm.meter_coherence", "rhythm.onset_entropy",
                            "rhythm.syncopation", "groove.timing_deviation"]},
}


def discover(catalog):
    ids = {c.get("id") for c in (catalog or {}).get("result", {}).get("commands", [])}
    return {"analyze", "export"} <= ids


def card_inputs(ctx):
    """{metric: the card fields that name the chord map or section plan} from `studio metrics card --all`, or None."""
    code, env = ctx.studio("release", "midigenesis_ws", ["metrics", "card", "--all"])
    cards = (((env or {}).get("result") or {}).get("cards")) if code == 0 else None
    if not isinstance(cards, list):
        return None
    named = {}
    for c in cards:
        d = c.get("definition") or {}
        hits = [k for k in ("formula", "scope", "unknown_when") if CARD_INPUT.search(str(d.get(k, "")))]
        if hits and c.get("id"):
            named[c["id"]] = hits
    return dict(sorted(named.items()))


def studio(ctx, unit, args):
    """(status, envelope result); a crash or timeout is excluded and listed, any other failure is not observed."""
    code, env = ctx.studio("release", "midigenesis_ws", args)
    if code is None or env is None:
        reason = "timeout" if code is None else f"crash exit {code}"
        ctx.exclude(unit, reason)
        return f"excluded:{reason}", None
    if code != 0:
        return f"failed:exit {code}", None
    return "observed", env.get("result") or {}


def analyze_file(ctx, unit, path):
    status, res = studio(ctx, unit, ["analyze", "--all", "--input", str(path)])
    if res is None:
        return status, None
    return status, {m["id"]: (None if m.get("unknown") else m.get("value")) for m in res["report"]["metrics"]}


def export(ctx, unit, src, fmt, folder):
    folder.mkdir(parents=True, exist_ok=True)
    status, res = studio(ctx, unit, ["export", "--input", str(src), "--format", fmt, "--out", str(folder)])
    if res is None:
        return status, None
    path = folder / res["files"][0]["name"]
    ctx.keep_song(path, "null", unit, SEED)
    return status, path


def moved(a, b):
    """Metric ids whose value, or known/unknown state, differs (a missing id counts as moved)."""
    return sorted(k for k in set(a) | set(b) if k not in a or k not in b or a[k] != b[k])


def rebuild(song, notes):
    """The song with its note events replaced by `notes` (track, onset, pitch, duration, velocity, channel)."""
    tracks = [{"name": t["name"], "events": [e for e in t["events"] if e[1] not in ("on", "off")]} for t in song["tracks"]]
    for tr, on, pitch, dur, vel, ch in notes:
        tracks[tr]["events"] += [(on, "on", ch, pitch, vel), (on + dur, "off", ch, pitch)]
    for t in tracks:
        t["events"].sort(key=lambda e: (e[0], {"off": 1, "on": 2}.get(e[1], 0)))
    return dict(song, tracks=tracks)


def perturb(song, kind, strength, rng):
    """(perturbed notes, notes changed) or (None, 0) when the song has no pitched voice."""
    notes = [list(n) for n in smf.notes(song)]
    pitched = [i for i, n in enumerate(notes) if n[5] != DRUM_CHANNEL]
    if kind != "jitter" and not pitched:
        return None, 0
    changed = set()
    if kind == "displace":
        for i in rng.sample(pitched, round(strength * len(pitched))):
            notes[i][2] = min(127, max(0, notes[i][2] + rng.choice([-2, -1, 1, 2])))
            changed.add(i)
    elif kind == "transpose":
        tracks = {notes[i][0] for i in pitched}
        top = max(sorted(tracks), key=lambda t: sum(notes[i][2] for i in pitched if notes[i][0] == t) /
                  sum(1 for i in pitched if notes[i][0] == t))
        for i in pitched:
            if notes[i][0] == top:
                notes[i][2] = min(127, notes[i][2] + strength)
                changed.add(i)
    else:
        limit = max(1, round(song["ppq"] * strength))
        for i, n in enumerate(notes):
            new = max(0, n[1] + rng.randint(-limit, limit))
            if new != n[1]:
                n[1] = new
                changed.add(i)
    return [tuple(n) for n in notes], len(changed)


def change(a, b, metric):
    x, y = a.get(metric), b.get(metric)
    return abs(y - x) if isinstance(x, (int, float)) and isinstance(y, (int, float)) else None


def song_cells(ctx, number, song_id, named):
    """Null cell and nine perturbation cells of one song."""
    src = ctx.root / SONG_DIR / f"{song_id}.mgl"
    work = ctx.out_dir / "songs-e64" / song_id
    null = {"song": song_id, "arm": "null", "status": "observed"}
    cells = [null]
    st, base = analyze_file(ctx, song_id, src)
    st_p, proj = export(ctx, f"{song_id}-project", src, "mgproj", work / "project") if base else (st, None)
    st_m1, m1 = export(ctx, f"{song_id}-smf1", src, "mid", work / "smf1") if proj else (st_p, None)
    st_m2, m2 = export(ctx, f"{song_id}-smf2", m1, "mid", work / "smf2") if m1 else (st_m1, None)
    st_vp, vp = analyze_file(ctx, f"{song_id}-project", proj) if m2 else (st_m2, None)
    st_v1, v1 = analyze_file(ctx, f"{song_id}-smf1", m1) if vp else (st_vp, None)
    st_v2, v2 = analyze_file(ctx, f"{song_id}-smf2", m2) if v1 else (st_v1, None)
    if v2 is None:
        null["status"] = st_v2
        return cells + [{"song": song_id, "arm": f"{k}-{s}", "status": "not_reached"} for k in KINDS for s in (1, 2, 3)]
    crossing = moved(base, v1)
    loss = [k for k in crossing if v1.get(k) is None or k in named]
    null.update(moved_project=moved(base, vp), moved_smf=moved(v1, v2), format_loss=loss,
                moved_crossing=[k for k in crossing if k not in loss])
    song = smf.read(m1.read_bytes())
    ident = work / "writer-identity.mid"
    ident.write_bytes(smf.write(rebuild(song, smf.notes(song))))
    ctx.keep_song(ident, "identity", song_id, SEED)
    st_w, w0 = analyze_file(ctx, f"{song_id}-identity", ident)
    writer = "observed" if w0 is not None and not moved(v1, w0) else ("writer_moved" if w0 is not None else st_w)
    null["writer_moved"] = moved(v1, w0) if w0 is not None else None
    for kind, spec in KINDS.items():
        for level, strength in enumerate(spec["strengths"], 1):
            cell = {"song": song_id, "arm": f"{kind}-{level}", "kind": kind, "level": level, "strength": strength,
                    "status": writer}
            cells.append(cell)
            if writer != "observed":
                continue
            notes, n_changed = perturb(song, kind, strength, random.Random(SEED + number))
            if notes is None:
                cell["status"] = "not_applicable"
                continue
            path = work / f"{kind}-{level}.mid"
            path.write_bytes(smf.write(rebuild(song, notes)))
            ctx.keep_song(path, kind, f"{song_id}-l{level}", SEED + number)
            cell["status"], vals = analyze_file(ctx, f"{song_id}-{kind}-{level}", path)
            if vals is not None:
                cell.update(notes_changed=n_changed, moved=moved(w0, vals),
                            change={m: change(w0, vals, m) for m in spec["expected"]})
    return cells


def graded(cells):
    rows, unexpected = [], {}
    for kind, spec in KINDS.items():
        mine = [c for c in cells if c.get("kind") == kind and c["status"] == "observed"]
        for metric in spec["expected"]:
            per_song, xs, ys = {}, [], []
            for c in mine:
                per_song.setdefault(c["song"], {})[c["level"]] = c["change"][metric]
            full = {s: v for s, v in per_song.items() if len(v) == 3 and None not in v.values()}
            mono = sum(1 for v in full.values() if v[1] <= v[2] <= v[3] and v[3] > 0)
            for v in full.values():
                xs += [1, 2, 3]
                ys += [v[1], v[2], v[3]]
            rho = stats.spearman(xs, ys)
            rows.append({"kind": kind, "metric": metric, "n_songs": len(full), "monotone": mono,
                         "monotone_share": round(mono / len(full), 6) if full else None,
                         "spearman": None if math.isnan(rho) else round(rho, 6)})
        extra = {}
        for c in mine:
            for m in c["moved"]:
                if m not in spec["expected"]:
                    extra.setdefault(m, set()).add(c["song"])
        unexpected[kind] = [{"metric": m, "songs": len(s)} for m, s in sorted(extra.items())]
    return rows, unexpected


def analyze(ctx):
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    plan = [(s, "null") for s in SONGS] + [(s, f"{k}-{lv}") for s in SONGS for k in KINDS for lv in (1, 2, 3)]
    if not discover(catalog):
        ctx.check("analyze_export", "missing", "no studio analyze or export in this build (R6-069)")
        return {"outcome": "not_estimable", "reason": "no `studio analyze` or `studio export` (R6-069) in this build",
                "coverage": [{"song": s, "arm": a, "status": "no_command"} for s, a in plan]}
    named = card_inputs(ctx)
    rule = {"text": "format loss only on the plan-text -> SMF crossing: the value becomes unknown there, or the R6-006 "
                    "card names the chord map or the section plan as an input; any other move on that crossing, and "
                    "any move in the SMF -> SMF or the project round trip, is a violation (research ruling 2026-12-06)",
            "card_input_pattern": CARD_INPUT.pattern, "card_fields": ["formula", "scope", "unknown_when"],
            "card_inputs": named,
            "card_inputs_status": "listed" if named is not None else "no `studio metrics card --all`: unknown only"}
    frozen = {"seed_base": SEED, "rng": "random.Random(seed_base + song number) per cell", "kinds": KINDS,
              "format_loss_rule": rule}
    text = json.dumps(frozen, indent=1, sort_keys=True)
    (ctx.out_dir / "perturbations.json").write_text(text, encoding="utf-8")  # before any arm runs
    rule = dict(rule, perturbations_sha256=hashlib.sha256(text.encode("utf-8")).hexdigest())
    cells = []
    for number, song_id in enumerate(SONGS, 1):
        cells += song_cells(ctx, number, song_id, named or {})
    nulls = [c for c in cells if c["arm"] == "null" and c["status"] == "observed"]
    movers, where = {}, {}
    for c in nulls:
        for crossing, ms in (("project", c["moved_project"]), ("smf_to_smf", c["moved_smf"]),
                             ("plan_to_smf", c["moved_crossing"])):
            for m in ms:
                if c["song"] not in movers.setdefault(m, []):
                    movers[m].append(c["song"])
                where.setdefault(m, set()).add(crossing)
    loss = {}
    for c in nulls:
        for m in c["format_loss"]:
            loss[m] = loss.get(m, 0) + 1
    rows, unexpected = graded(cells)
    record = {"perturbations_sha256": rule["perturbations_sha256"],
              "cells": [{k: c[k] for k in c if k != "change"} for c in cells]}
    (ctx.out_dir / "cells.json").write_text(json.dumps(record, indent=1, sort_keys=True), encoding="utf-8")
    coverage = [{"song": c["song"], "arm": c["arm"], "status": c["status"]} for c in cells]
    secondary = {"graded": rows, "unexpected": unexpected, "format_loss": dict(sorted(loss.items())),
                 "format_loss_rule": rule,
                 "writer_moved": sorted({c["song"] for c in nulls if c.get("writer_moved")}),
                 "notes": "Spearman between strength level (1, 2, 3) and |change| over songs x levels; monotone = "
                          "|change| non-decreasing over the levels and above 0 at level 3 (descriptions, no test)"}
    primary = {"metric": "registry metrics with a null-control violation on any song (a move in the project or SMF -> "
                         "SMF round trip, or a move on the plan -> SMF crossing that is not format loss)",
               "estimate": len(movers),
               "moved_metrics": [{"metric": m, "songs": s, "crossings": sorted(where[m])} for m, s in sorted(movers.items())],
               "invalid_until_fixed": sorted(movers), "n_songs": len(nulls),
               "mde": "not_applicable: check on a frozen set (no interval, no p)"}
    res = {"primary": primary, "secondary": secondary, "coverage": coverage}
    if movers:
        return dict(res, outcome="contrary", reason=f"{len(movers)} metric(s) violate the null control: " +
                    ", ".join(sorted(movers)))
    unobserved = [c for c in coverage if c["status"] != "observed"]
    if unobserved:
        return dict(res, outcome="not_estimable", reason=f"{len(unobserved)} of {len(coverage)} cells not observed")
    return dict(res, outcome="support")
