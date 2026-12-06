"""E07 X5b MIDI export roundtrip (MG-774, R6-028): registered analysis, run by run_experiment.py.

A check on a frozen set. Every census unit (the engine fixtures and the 24 R6-004 songs, seed 20261203) is exported as
a package with `studio export --format package` (SMF, MusicXML and the export drop report); the SMF is re-imported
and written again with `studio snapshot --input FILE.mid --out FILE.mid`. The two SMF files are compared by two
in-house methods: method 1, an exact event diff (notes as multisets of (track, onset, pitch, duration, velocity,
channel), tempo map, metre map); method 2, onset/pitch F1 over all tracks. Primary: the fraction of notes round-tripped
exactly (method 1). A difference is reported when an export drop-report item for the SMF covers it, else unreported.
Secondary paths (the former E66): the R6-004 songs and the accepted recorded plans (R6-220 loader, mgl_sha256 checked,
X8 overlap plans first) on the export path; the decompile path needs a studio command that decompiles (none on main:
not_estimable). Counts and proportions only: no test, no interval, no p.

Outcome (spec FR-006): not_estimable when a census unit is not observed; contrary on any unreported difference
(support predicate unreported_differences == 0); support otherwise. The secondary paths never decide the outcome.
"""
import json
import shutil
import tempfile
from collections import Counter
from fractions import Fraction
from pathlib import Path

import corpus
import smf

ENGINE_DIRS = ("tests/fixtures/mgl/corpus/songs", "tests/fixtures/mgl/corpus/exercises", "tests/fixtures/mgl/genres")
SONGS = "tests/fixtures/r6/main/songs"
SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]
SEED = 20261203
COMMANDS = ("export", "snapshot")
X8 = (("local-llm-tools", "P012", 2026), ("local-llm-tools", "P025", 7))  # the plans X8 lost 8 notes in, listed first
DEVIATIONS = [
    "E07 pre-freeze deviation RP-169 U1: the MusicXML note F1 secondary is not measured. No MusicXML reader exists on "
    "main and Round 6 adds none; the MusicXML file is still exported in every package. Logged before the freeze.",
    "E07 method note: the entry names `studio reproduce` for compile, decompile, compile, but no studio command "
    "decompiles on this build; the decompile path is reported not_estimable and never decides the outcome.",
]
RT_C19_2_REASON = ("not_estimable: no reference or licence label exists in the package manifest or the SMF on this "
                   "build, so none can be lost on the export path; the MCP path is not a studio CLI path")


def units(ctx):
    out = []
    for d in ENGINE_DIRS:
        for f in sorted((ctx.root / d).glob("*.mgl")):
            out.append({"unit": f.stem, "kind": "engine_fixture", "file": f, "seed": SEED})
    for s in SONG_IDS:
        out.append({"unit": s, "kind": "r6_song", "file": ctx.root / SONGS / f"{s}.mgl", "seed": SEED})
    return out


def crashed(ctx, key, code, env):
    """A pre-declared technical failure (timeout, crash): excluded and listed; returns the status or None."""
    if code is None or code == 1 or (code != 0 and env is None):
        ctx.exclude(key, "timeout" if code is None else f"crash exit {code}")
        return "excluded:timeout" if code is None else f"excluded:exit {code}"
    return None


def roundtrip(ctx, tmp, u):
    """Export as a package, re-import the SMF, compare: a row with status and (when observed) both methods."""
    key = f"{u['kind']}|{u['unit']}|{u['seed']}"
    row = {"unit": u["unit"], "kind": u["kind"], "seed": u["seed"], "label": u.get("label")}
    folder = tmp / f"{len(list(tmp.iterdir())):04d}"
    pkg = folder / "pkg"
    pkg.mkdir(parents=True)
    code, env = ctx.studio("release", "midigenesis_ws", ["export", "--input", str(u["file"]), "--seed", str(u["seed"]),
                                                         "--format", "package", "--out", str(pkg)])
    a_path, report = pkg / "song" / "full_composition.mid", pkg / "song" / "export_report.json"
    status = crashed(ctx, key + "|export", code, env)
    if status or code != 0 or not a_path.is_file():
        return dict(row, status=status or f"refused:export exit {code}")
    items = json.loads(report.read_text(encoding="utf-8")).get("items", []) if report.is_file() else []
    b_path = folder / "reimport.mid"
    code, env = ctx.studio("release", "midigenesis_ws", ["snapshot", "--input", str(a_path), "--out", str(b_path),
                                                         "--overwrite"])
    status = crashed(ctx, key + "|reimport", code, env)
    if status or code != 0 or not b_path.is_file():
        return dict(row, status=status or f"refused:snapshot exit {code}")
    return dict(row, status="observed", **compare(a_path.read_bytes(), b_path.read_bytes(), items))


def named_notes(song, scale):
    names = [t["name"] for t in song["tracks"]]
    return Counter((names[t], scale * on, p, scale * d, v, ch) for t, on, p, d, v, ch in smf.notes(song))


def compare(a, b, items):
    sa, sb = smf.read(a), smf.read(b)
    scale = Fraction(sa["ppq"], sb["ppq"]) if sb["ppq"] else Fraction(1)
    na, nb = named_notes(sa, 1), named_notes(sb, scale)
    lost, added = na - nb, nb - na
    diffs = {}
    for n, k in (lost + added).items():
        diffs[("notes", n[0])] = diffs.get(("notes", n[0]), 0) + k
    ta, tb = set(smf.tempo_map(sa)), {(scale * t, u) for t, u in smf.tempo_map(sb)}
    ma, mb = set(smf.metre_map(sa)), {(scale * t, n, d) for t, n, d in smf.metre_map(sb)}
    if ta != tb:
        diffs[("tempo", None)] = len(ta ^ tb)
    if ma != mb:
        diffs[("metre", None)] = len(ma ^ mb)
    pa = Counter((n[1], n[2]) for n in na.elements())
    pb = Counter((n[1], n[2]) for n in nb.elements())
    tp = sum((pa & pb).values())
    fp, fn = sum(pb.values()) - tp, sum(pa.values()) - tp
    prec, rec = (tp / (tp + fp) if tp + fp else 1.0), (tp / (tp + fn) if tp + fn else 1.0)
    rows = [{"kind": k, "track": t, "count": c} for (k, t), c in sorted(diffs.items(), key=lambda x: (x[0][0], str(x[0][1])))]
    reported = [d for d in rows if covered(d, items)]
    return {"notes_a": sum(na.values()), "notes_b": sum(nb.values()), "exact": sum((na & nb).values()),
            "lost": sum(lost.values()), "added": sum(added.values()), "diffs": rows,
            "f1": {"tp": tp, "fp": fp, "fn": fn, "precision": round(prec, 6), "recall": round(rec, 6),
                   "f1": round(2 * prec * rec / (prec + rec), 6) if prec + rec else 0.0, "unmatched": fp + fn},
            "tempo_identical": ta == tb, "metre_identical": ma == mb,
            "reported": reported, "unreported": [d for d in rows if d not in reported], "drop_items": len(items)}


def covered(diff, items):
    """FR-005: an SMF drop-report item covers a difference of its track (or of any track when it names none)."""
    for it in items:
        if not str(it.get("target") or "").lower().endswith((".mid", ".midi")):
            continue
        kind, track = str(it.get("kind") or "").lower(), it.get("trackName")
        if diff["kind"] == "notes" and track in (None, diff["track"]):
            return True
        if diff["kind"] in ("tempo", "metre") and (diff["kind"] in kind or "time_signature" in kind or
                                                    (track is None and it.get("track") is None)):
            return True
    return False


def rt_c08_2(rows):
    """Upheld when the two methods disagree on a unit's difference count by more than 2x."""
    out = []
    for r in rows:
        if r["status"] != "observed":
            continue
        d1, d2 = r["lost"] + r["added"], r["f1"]["unmatched"]
        if max(d1, d2) > 2 * min(d1, d2):
            out.append({"unit": r["unit"], "seed": r["seed"], "exact_diff": d1, "onset_pitch_unmatched": d2})
    return {"upheld": bool(out), "counterexamples": out}


def path_counts(rows):
    seen = [r for r in rows if r["status"] == "observed"]
    return {"items": len(rows), "observed": len(seen),
            "with_lost_or_added_note": sum(1 for r in seen if r["lost"] + r["added"]),
            "with_tempo_or_metre_difference": sum(1 for r in seen if not (r["tempo_identical"] and r["metre_identical"])),
            "onset_pitch_unmatched": sum(r["f1"]["unmatched"] for r in seen),
            "duration_or_velocity_only": sum(max(r["lost"] + r["added"] - r["f1"]["unmatched"], 0) for r in seen),
            "not_observed": [{"unit": r["unit"], "status": r["status"]} for r in rows if r["status"] != "observed"]}


def recorded_units(ctx):
    """Accepted recorded plans through the R6-220 loader, X8 plans first; (units, summary) or (None, not_estimable)."""
    missing = corpus.missing_local_sources(ctx.root)
    if missing:
        ctx.check("recorded_sources", "missing", f"{len(missing)} listed source(s) absent from this checkout")
        return None, {"status": "not_estimable", "missing_sources": missing,
                      "reason": f"recorded sources absent from this checkout ({len(missing)}); no cell is synthesised"}
    cells = [r for r in corpus.load(ctx.root).iter_records("cell") if r["arm"] in corpus.LLM_ARMS]
    accepted = [r for r in cells if r["grade"] == "bindable"]
    order = {x: i for i, x in enumerate(X8)}
    accepted.sort(key=lambda r: (order.get((r["arm"], r["prompt"], r["seed"]), len(X8)), r["id"]))
    failed, excluded = {}, []
    for r in cells:
        if r["grade"] != "bindable":
            if r["reason"] == "mgl_sha256_mismatch" or r["reason"] == "plan_missing":
                excluded.append({"id": r["id"], "reason": r["reason"], "plan_file": r["plan_file"]})
            else:
                failed[r["arm"]] = failed.get(r["arm"], 0) + 1
    us = [{"unit": f"{r['arm']}_{r['prompt']}_{r['seed']}", "kind": "recorded_plan", "seed": r["seed"],
           "file": ctx.root / r["plan_file"], "label": r["label"], "provider": r["provider"],
           "x8": (r["arm"], r["prompt"], r["seed"]) in order} for r in accepted]
    return us, {"status": "observed", "accepted": len(accepted), "failed_by_arm": dict(sorted(failed.items())),
                "excluded": excluded}


def decompile_path(cmds):
    hit = [c.get("id") for c in cmds if "decompile" in f"{c.get('id', '')} {c.get('summary', '')}".lower()]
    reason = (f"a decompile command ({', '.join(hit)}) exists but this frozen analysis has no registered interface for "
              "it" if hit else "no studio command decompiles on this build (the entry's `studio reproduce` re-realises "
                                  "a plan only)")
    return {"status": "not_estimable", "reason": reason}


def analyze(ctx):
    if "release" not in ctx.bin_dirs:
        return {"outcome": "not_estimable", "reason": "no binaries for configuration release",
                "coverage": [{"arm": "release", "status": "no_binaries"}]}
    code, cat = ctx.studio("release", "midigenesis_ws", ["--help"])
    cmds = ((cat or {}).get("result") or {}).get("commands", [])
    miss = [c for c in COMMANDS if c not in {x.get("id") for x in cmds}]
    if miss:
        ctx.check("catalog", "missing", f"midigenesis_ws lacks {', '.join(miss)}")
        return {"outcome": "not_estimable", "reason": f"midigenesis_ws (release) has no studio {', '.join(miss)}",
                "coverage": [{"arm": "release", "status": f"missing {c}"} for c in miss]}
    tmp = Path(tempfile.mkdtemp(prefix="e07-"))
    try:
        census = [roundtrip(ctx, tmp, u) for u in units(ctx)]
        rec_units, recorded = recorded_units(ctx)
        rec_rows = [dict(roundtrip(ctx, tmp, u), provider=u["provider"], x8=u["x8"]) for u in rec_units or []]
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    seen = [r for r in census if r["status"] == "observed"]
    unreported = [dict(d, unit=r["unit"]) for r in seen for d in r["unreported"]]
    export_path = {"r6_songs": path_counts([r for r in census if r["kind"] == "r6_song"])}
    for prov in sorted({r["provider"] for r in rec_rows}):  # Claude and local cells never pooled
        export_path[f"recorded:{prov}"] = path_counts([r for r in rec_rows if r["provider"] == prov])
    export_path["x8"] = [{k: r.get(k) for k in ("unit", "label", "status", "lost", "added", "tempo_identical",
                                                 "metre_identical")} for r in rec_rows if r["x8"]]
    paths = {"export": export_path, "decompile": decompile_path(cmds), "recorded": recorded,
             "recorded_items": [{k: v for k, v in r.items() if k not in ("reported", "unreported")} for r in rec_rows]}
    (ctx.out_dir / "units.json").write_text(json.dumps(census, indent=1, sort_keys=True, default=str), encoding="utf-8")
    (ctx.out_dir / "roundtrip-paths.json").write_text(json.dumps(paths, indent=1, sort_keys=True, default=str),
                                                      encoding="utf-8")
    secondary = {
        "tempo_metre": {"units": len(seen), "tempo_identical": sum(r["tempo_identical"] for r in seen),
                        "metre_identical": sum(r["metre_identical"] for r in seen)},
        "drop_report": {"reported": sum(len(r["reported"]) for r in seen), "unreported": len(unreported),
                        "unreported_list": unreported},
        "paths": {"export": {k: v for k, v in export_path.items() if k != "x8"}, "x8": export_path["x8"],
                  "decompile": paths["decompile"]},
        "recorded": recorded, "rt_c08_2": rt_c08_2(census + rec_rows),
        "rt_c19_2": {"status": "not_estimable", "reason": RT_C19_2_REASON},
        "musicxml_f1": {"status": "not_measured", "reason": "pre-freeze deviation RP-169 U1 (no MusicXML reader)"},
        "authorship": "the R6-004 songs are LLM-written plans (Claude Code agent session, MG-659)",
    }
    coverage = [{"unit": r["unit"], "kind": r["kind"], "seed": r["seed"], "status": r["status"]} for r in census]
    bad = [c for c in coverage if c["status"] != "observed"]
    if bad:
        return {"outcome": "not_estimable", "reason": f"incomplete census: {len(bad)} unit(s) not observed",
                "coverage": coverage, "secondary": secondary}
    notes, exact = sum(r["notes_a"] for r in seen), sum(r["exact"] for r in seen)
    res = {"outcome": "contrary" if unreported else "support",
           "primary": {"metric": "fraction of notes round-tripped exactly (SMF, method 1)",
                       "estimate": round(exact / notes, 6) if notes else None, "notes": notes, "exact": exact,
                       "n_units": len(seen), "mde": "not_applicable: census of a frozen set (no interval, no p)"},
           "secondary": secondary, "coverage": coverage}
    if unreported:
        res["reason"] = f"{len(unreported)} unreported difference(s): " + ", ".join(
            f"{d['unit']} {d['kind']}{':' + d['track'] if d['track'] else ''} ({d['count']})" for d in unreported[:10])
    return res
