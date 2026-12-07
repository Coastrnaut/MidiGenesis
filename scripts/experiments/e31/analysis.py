"""E31 album coherence: album loop vs shared bible vs independent songs (MG-788, R6-104).

24 album briefs derived from the R6-004 songs (album i = songs main-i..main-(i+5), wrapping at 24, in that order;
keys and tempos from the songs' KEY and TEMPO lines, tempo band 60-180, default relation plan) x the runner's first 3
seeds. Arm A: `studio auto album` (the MG-768 album loop). Arm B: the album with its shared bible created in a fresh
workspace (`studio album create --file`) and every song added with `studio album add-track --mgl` (independent offline
realisation). Arm C: the same with the widest valid bible (the key set only, band 20-300 BPM). B and C are measured with `album arc
--order-profile classic-v1`, `album relations` and `album duplicates`; A with the checks its `auto album` run records
(relations and duplicate items) and the sequence percentile of its last album check (`auto log`).

Primary (registered): held-out cross-track motif link rate minus its chance baseline (R6-019 finder with the R6-099
chance procedure), A minus B, seed mean per album brief; exact one-sided Wilcoxon signed-rank (sign test under the
runner's fallback), Hodges-Lehmann shift with bootstrap 95% interval, MDE. Albums holding a related-by-construction
pair (main-02 with main-03, main-13 with main-15; research ruling 2026-12-06) are left out of the primary and kept in a
sensitivity analysis. The link rate is read from `studio album links`; a build without that command gives the primary
`not_estimable` with the blocker reason, and every secondary that can be measured is still reported. Outcome: support
(p < 0.05 and shift > 0, raw; Holm runs once in R6-090), contrary (shift < 0 and the 95% interval below 0), null
otherwise. Limitation: the link detector is held out from the loop's objective but shares its detector library.
"""
import json
import re
import shutil
import tempfile
from pathlib import Path

import stats

SONGS = "tests/fixtures/r6/main/songs"
SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]
ALBUMS, TRACKS, SEEDS_USED = 24, 6, 3
RELATED = [("main-02", "main-03"), ("main-13", "main-15")]
RELATED_SOURCE = "research ruling 2026-12-06 (research/paper 2f4ad7b85, docs/lab/paper/v2/deviation-log.md)"
ARMS = ("A", "B", "C")
DIVERSITY_MARGIN = 0.05
BLOCKER = ("the build has no cross-track link command (`studio album links`: R6-019 all-voice links between album "
           "tracks with the R6-099 chance baseline); proposed as a new product feature, see the MG-788 plan")
LIMITATION = ("the primary detector is held out from the loop's objective (declared bible-motif coverage) but shares "
              "its detector library; it is not an independent detector")
DEVIATIONS = [
    "E31 deviation: R6-004 has no album-brief fixtures; the 24 album briefs are derived from the 24 R6-004 songs "
    "(album i = songs i..i+5, wrapping, in that order); the R6-104 prompt's 12 briefs are superseded by the entry's 24.",
    "E31 method note: B and C realise the songs with `studio album add-track` (independent offline realisation); A's "
    "songs live on `auto album` track branches without an album record, so A is measured from its own album checks.",
    "E31 limitation: the R6-004 songs declare no shared motif, palette or harmonic signature, so B's bible holds "
    "only the key set and tempo band and C's bible is the widest valid one; `album add-track` realises the same songs "
    "in both, so B vs C is reported with `b_c_by_construction` (a fixture limitation for research, not an effect).",
    "E31 method note: each realised song is exported with `studio export --format mid` only to keep it for listening.",
]


# ---------------------------------------------------------------------------------------------------- albums
def song_fields(text):
    key = re.search(r"^KEY\s+([A-G][#b]?)_(MAJOR|MINOR)\s*$", text, re.M)
    tempo = re.search(r"^TEMPO\s+(\d+)", text, re.M)
    return (f"{key.group(1)} {key.group(2).lower()}" if key else "C major"), int(tempo.group(1)) if tempo else 120


def album_briefs(root):
    """The 24 derived album briefs: id, songs, related flag, the mg.album/1 album and the MGL plan per track."""
    out = []
    for i in range(ALBUMS):
        songs = [SONG_IDS[(i + k) % len(SONG_IDS)] for k in range(TRACKS)]
        texts = {s: (root / SONGS / f"{s}.mgl").read_text(encoding="utf-8") for s in songs}
        tracks, keys = [], []
        for k, s in enumerate(songs):
            key, tempo = song_fields(texts[s])
            tracks.append({"id": f"t{k + 1}", "title": s, "key": key, "tempo": tempo, "energy": 0.5})
            keys.append(key)
        album = {"schema": "mg.album/1", "title": f"E31 album {i + 1:02d}", "concept": "E31 derived album brief",
                 "bible": {"motifs": [], "harmonic_signature": "", "palette": [], "tempo_band": {"min": 60, "max": 180},
                           "keys": sorted(set(keys))},
                 "arc_template": "classic-v1", "margin": 0.05, "tracks": tracks}
        related = [p for p in RELATED if p[0] in songs and p[1] in songs]
        out.append({"id": f"album-{i + 1:02d}", "songs": songs, "related": related, "album": album,
                    "plans": {f"t{k + 1}": texts[s] for k, s in enumerate(songs)}})
    return out


def without_bible(album):
    a = json.loads(json.dumps(album))
    # the widest bible the album schema accepts: the key set must hold the tracks' keys (1..6), band 20..300 BPM
    a["bible"] = {"motifs": [], "harmonic_signature": "", "palette": [], "tempo_band": {"min": 20, "max": 300},
                  "keys": album["bible"]["keys"]}
    return a


# ---------------------------------------------------------------------------------------------------- arms
def call(ctx, args):
    code, env = ctx.studio("release", "midigenesis_ws", args)
    return code, env, ((env or {}).get("error") or {}).get("code")


def failed(ctx, key, code):
    ctx.exclude(key, "timeout" if code is None else f"crash exit {code}")
    return {"status": "excluded"}


def keep_songs(ctx, ws, branches, arm, brief, seed, tmp):
    for k, branch in enumerate(branches):
        out = tmp / f"export-{brief['id']}-{seed}-{arm}-{k}"
        out.mkdir(parents=True, exist_ok=True)
        code, _, _ = call(ctx, ["export", "--project", str(ws), "--branch", branch, "--format", "mid", "--out",
                                str(out), "--overwrite"])
        mids = sorted(out.glob("*.mid")) if code == 0 else []
        if mids:
            ctx.keep_song(mids[0], arm, f"{brief['id']}-{brief['songs'][k]}", seed,
                          command=f"studio export --branch {branch}")


def arm_a(ctx, brief, seed, tmp):
    key = f"{brief['id']}|{seed}|A"
    ws = tmp / f"ws-{brief['id']}-{seed}-A"
    code, _ = ctx.workspace_import("release", ctx.root / SONGS / f"{brief['songs'][0]}.mgl", ws, seed)
    if code != 0:
        return failed(ctx, key + "|import", code)
    bf = tmp / f"{brief['id']}-A.json"
    bf.write_text(json.dumps({"schema": "mg.auto.album_brief/1", "album": brief["album"], "plans": brief["plans"]}),
                  encoding="utf-8")
    code, env, err = call(ctx, ["auto", "album", "--project", str(ws), "--album-brief", str(bf), "--provider",
                                "offline", "--seed", str(seed)])
    if code is None or code == 1 or (code != 0 and env is None):
        return failed(ctx, key, code)
    if code != 0:
        return {"status": f"refused: {err}"}
    r = env["result"]
    items = (r.get("checks") or [{}])[-1].get("items") or {}
    pct = None
    code, log, _ = call(ctx, ["auto", "log", "--project", str(ws), "--run", str(r.get("log_run"))])
    if code == 0:
        for rec in (log.get("result") or {}).get("records") or []:
            step = rec.get("step") or {}
            if step.get("kind") == "album_check":
                pct = (step.get("evaluation") or {}).get("sequence_percentile", pct)
    keep_songs(ctx, ws, r.get("track_branches") or [], "A", brief, seed, tmp)
    return {"status": "ok", "outcome": r.get("outcome"), "evaluations": r.get("evaluations"),
            "relations_pass": share([v for k, v in items.items() if k.startswith("relation.")]),
            "duplicate_flags": sum(1 for k, v in items.items() if k.startswith("duplicate:") and not v),
            "order_percentile": pct, "links": links(ctx, ws)}


def arm_bc(ctx, brief, seed, tmp, arm):
    key = f"{brief['id']}|{seed}|{arm}"
    ws = tmp / f"ws-{brief['id']}-{seed}-{arm}"
    base = tmp / "base.mgl"  # a neutral main so that every track is a change of its own
    base.write_text('MGL 1\nCOMPOSITION "E31 base"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\n'
                    'SECTION A 1 BARS { TYPE VERSE; ENERGY 0.5 }\n', encoding="utf-8")
    code, _ = ctx.workspace_import("release", base, ws, seed)
    if code != 0:
        return failed(ctx, key + "|import", code)
    af = tmp / f"{brief['id']}-{arm}.json"
    af.write_text(json.dumps(brief["album"] if arm == "B" else without_bible(brief["album"])), encoding="utf-8")
    code, env, err = call(ctx, ["album", "create", "--project", str(ws), "--file", str(af)])
    if code != 0:
        return failed(ctx, key + "|create", code) if code in (None, 1) or env is None else {"status": f"refused: {err}"}
    for k, s in enumerate(brief["songs"]):
        code, env, err = call(ctx, ["album", "add-track", "--project", str(ws), "--mgl",
                                    str(ctx.root / SONGS / f"{s}.mgl"), "--id", f"t{k + 1}"])
        if code != 0:
            return failed(ctx, f"{key}|add {s}", code) if code in (None, 1) or env is None else {"status": f"refused: {err}"}
    res = {"status": "ok"}
    code, env, _ = call(ctx, ["album", "arc", "--project", str(ws), "--order-profile", "classic-v1"])
    res["order_percentile"] = ((env or {}).get("result") or {}).get("arc", {}).get("percentile") if code == 0 else None
    code, env, _ = call(ctx, ["album", "relations", "--project", str(ws)])
    pairs = ((env or {}).get("result") or {}).get("pairs") or [] if code == 0 else []
    res["relations_pass"] = share([p[f]["outcome"] == "pass" for p in pairs for f in ("key", "tempo")
                                   if p.get(f, {}).get("outcome") in ("pass", "fail")])
    code, env, _ = call(ctx, ["album", "duplicates", "--project", str(ws)])
    rep = ((env or {}).get("result") or {}).get("report") or {} if code == 0 else {}
    res["duplicate_flags"] = sum(1 for p in rep.get("pairs") or [] if p.get("verdict") == "flagged")
    res["links"] = links(ctx, ws)
    keep_songs(ctx, ws, [f"album-{t['id']}" for t in brief["album"]["tracks"]], arm, brief, seed, tmp)
    return res


def links(ctx, ws):
    """Held-out link rate minus chance from `studio album links`; None when the build has no such command."""
    code, env, err = call(ctx, ["album", "links", "--project", str(ws)])
    if code != 0:
        return {"status": err or f"exit {code}"}
    r = env.get("result") or {}
    return {"status": "ok", "over_chance": r.get("rate_over_chance"), "contour_over_chance": r.get("contour_over_chance")}


def share(vals):
    vals = [bool(v) for v in vals]
    return sum(vals) / len(vals) if vals else None


# ---------------------------------------------------------------------------------------------------- analysis
def album_means(cells, arm, value, keep):
    out = {}
    for c in cells:
        t = c["arms"].get(arm) or {}
        if t.get("status") == "ok" and keep(c):
            v = value(t)
            if v is not None:
                out.setdefault(c["album"], []).append(v)
    return {a: stats.mean(v) for a, v in out.items()}


def paired(ctx, cells, a, b, value, keep=lambda c: True):
    ma, mb = album_means(cells, a, value, keep), album_means(cells, b, value, keep)
    ids = sorted(set(ma) & set(mb))
    d = [ma[i] - mb[i] for i in ids]
    if not d:
        return None
    t = stats.sign_test(d) if ctx.fallback_active else stats.wilcoxon_signed_rank(d)
    hl = stats.hodges_lehmann(d)
    return {"estimate": hl["estimate"], "interval": hl["interval"], "p_raw": t["p_greater"], "n_units": len(d),
            "method": "sign_test" if ctx.fallback_active else "wilcoxon_signed_rank_exact",
            "interval_method": "percentile_bootstrap_ci"}


def raw_table(ctx, cells):
    """C13: E39's raw table of the primary: per album brief without a related pair and seed, link rate over chance of
    A minus B; a seed where an arm did not run is a technical failure, a missing link value null (stats.raw_arm_rows,
    as album_means)."""
    rows = []
    for album in dict.fromkeys(c["album"] for c in cells):
        mine = [c for c in cells if c["album"] == album]
        a, b = ({c["seed"]: link_value(c["arms"][x]) for c in mine if (c["arms"].get(x) or {}).get("status") == "ok"}
                for x in ("A", "B"))
        rows += stats.raw_arm_rows(album, "B", [c["seed"] for c in mine], a, b)
    stats.write_raw_table(ctx.out_dir, rows, "B")


def link_value(t):
    lk = t.get("links") or {}
    return lk.get("over_chance") if lk.get("status") == "ok" else None


def analyze(ctx):
    if "release" not in ctx.bin_dirs:
        return {"outcome": "not_estimable", "reason": "no binaries for configuration release",
                "coverage": [{"arm": "release", "status": "no_binaries"}]}
    briefs = album_briefs(ctx.root)
    tmp = Path(tempfile.mkdtemp(prefix="e31-"))
    cells = []
    try:
        for b in briefs:
            for s in ctx.seeds[:SEEDS_USED]:
                c = {"album": b["id"], "seed": int(s), "related": bool(b["related"]), "arms": {}}
                c["arms"]["A"] = arm_a(ctx, b, int(s), tmp)
                if c["arms"]["A"]["status"] == "refused: studio.usage.unknown_command":
                    return {"outcome": "not_estimable", "reason": "the build has no `studio auto album`",
                            "coverage": [{"album": b["id"], "seed": s, "status": "no_command"}],
                            "limitation": LIMITATION}
                for arm in ("B", "C"):
                    c["arms"][arm] = arm_bc(ctx, b, int(s), tmp, arm)
                cells.append(c)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return finish(ctx, briefs, cells)


def finish(ctx, briefs, cells):
    (ctx.out_dir / "albums.json").write_text(json.dumps(
        {"related_by_construction": {"pairs": RELATED, "source": RELATED_SOURCE},
         "albums": [{"id": b["id"], "songs": b["songs"], "related": b["related"]} for b in briefs]},
        indent=1), encoding="utf-8")
    coverage = [{"album": c["album"], "seed": c["seed"], "arm": a, "status": t["status"]}
                for c in cells for a, t in c["arms"].items()]
    conformance = {a: {"relations_pass": stats.mean([v for v in album_means(cells, a, lambda t: t.get("relations_pass"),
                                                                            lambda c: True).values()] or [0.0]),
                       "duplicate_flags_per_album": stats.mean(list(album_means(
                           cells, a, lambda t: float(t.get("duplicate_flags") or 0), lambda c: True).values()) or [0.0])}
                   for a in ARMS}
    (ctx.out_dir / "conformance.json").write_text(json.dumps(conformance, indent=1, sort_keys=True), encoding="utf-8")
    orders = [{"album": c["album"], "seed": c["seed"], "arm": a, "percentile": t.get("order_percentile")}
              for c in cells for a, t in c["arms"].items() if t.get("status") == "ok"]
    (ctx.out_dir / "orders.json").write_text(json.dumps(orders, indent=1), encoding="utf-8")
    pct = {a: stats.mean([o["percentile"] for o in orders if o["arm"] == a and o["percentile"] is not None] or [0.0])
           for a in ARMS}
    secondary = {"order_percentile": {"B_classic_v1": pct["B"], "C_classic_v1": pct["C"], "A_chosen": pct["A"]},
                 "conformance": conformance,
                 "evaluations_used": {"A": stats.mean([float(c["arms"]["A"].get("evaluations") or 0) for c in cells
                                                       if c["arms"]["A"]["status"] == "ok"] or [0.0])},
                 "b_c_by_construction": True,
                 "related_by_construction": {"pairs": RELATED, "albums": [b["id"] for b in briefs if b["related"]]}}
    # diversity A vs C (per-track pitch-class and onset profiles) needs A's songs as album tracks; until the product
    # writes the album record of an `auto album` run it is reported, not computed (plan Known issues)
    secondary["diversity"] = {"status": "not_estimable", "margin": DIVERSITY_MARGIN,
                              "reason": "A's songs have no album record readable by the album commands"}
    measured = any(link_value(t) is not None for c in cells for t in c["arms"].values())
    if not measured:
        return {"outcome": "not_estimable", "reason": BLOCKER, "secondary": secondary, "secondaries": [],
                "coverage": coverage, "limitation": LIMITATION}
    unrelated = lambda c: not c["related"]  # noqa: E731
    raw_table(ctx, [c for c in cells if unrelated(c)])
    p = paired(ctx, cells, "A", "B", link_value, unrelated)
    secondary["sensitivity_with_related"] = paired(ctx, cells, "A", "B", link_value)
    secondaries = []
    for sid, a, b, value in (("B-C", "B", "C", link_value), ("A-C", "A", "C", link_value),
                             ("A-B.contour", "A", "B", lambda t: (t.get("links") or {}).get("contour_over_chance"))):
        r = paired(ctx, cells, a, b, value, unrelated)
        secondaries.append({"id": sid, **(r or {"p_raw": None, "n_units": 0})})
    if p is None or p["n_units"] < sum(1 for b in briefs if not b["related"]):
        return {"outcome": "not_estimable", "reason": f"incomplete: {p['n_units'] if p else 0} album briefs observed "
                "in both A and B", "secondary": secondary, "secondaries": secondaries, "coverage": coverage,
                "limitation": LIMITATION}
    mde = stats.mde(lambda e: stats.power_wilcoxon(p["n_units"], e)["power"], hi=5.0)
    primary = dict(p, metric="held-out cross-track link rate minus chance, A minus B (album seed mean; albums with a "
                             "related-by-construction pair left out)", mde=mde,
                   mde_note=None if mde is not None else f"power 0.8 not reached for d <= 5 at n = {p['n_units']}",
                   excluded_related=secondary["related_by_construction"]["albums"])
    if p["p_raw"] < 0.05 and p["estimate"] > 0:
        outcome = "support"
    elif p["estimate"] < 0 and p["interval"] and p["interval"][1] < 0:
        outcome = "contrary"
    else:
        outcome = "null"
    return {"outcome": outcome, "primary": primary, "secondary": secondary, "secondaries": secondaries,
            "coverage": coverage, "limitation": LIMITATION}
