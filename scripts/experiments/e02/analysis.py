"""E02 plan ablation suite (MG-783, R6-053): registered analysis, run by run_experiment.py.

Each plan is rewritten into one-element ablations (flat single SECTION, THEME stripped, REGISTER off) and a looped
control; the files are written with a sha256 manifest before anything is realised. Every arm is compile-checked
(`studio reproduce`), realised (`studio snapshot`), read for its notes-only realised key (`studio adherence`) and its
registry metrics (`studio metrics`). The primary (S3, the R6-004 songs and briefs) is brief-level form adherence on a
notes-only segmentation of the realised notes (this file; the plan's SECTION statements and tags are never read),
full minus flat: exact one-sided Wilcoxon signed-rank raw p, Hodges-Lehmann shift with a percentile bootstrap 95%
interval. S1 (Claude) and S2 (Qwen) MG-286 plans, read through the R6-220 loader, carry the off-target secondaries.
Strata are never pooled. Raw p only: the family adjustment runs once in R6-090.
"""
import hashlib
import json
import math
import re
import shutil
import tempfile
from pathlib import Path

import corpus
import smf
import stats

SONGS, SIDECARS = "tests/fixtures/r6/main/songs", "tests/fixtures/r6/main/sidecars"
N_SEEDS = 5          # seeds per S3 plan: the first five of the runner's list
MAX_UNITS = None     # every S3 song (a dry run bounds this)
ABLATIONS = ("flat", "theme", "register")
MARGIN = 0.05
CONTROLS = {"flat": ("baseline.longform", "baseline.arrangement"), "theme": ("baseline.melody", "baseline.longform"),
            "register": ("baseline.arrangement", "baseline.melody")}
REPETITION = ("form.repeated_block_coverage", "form.self_similarity_mean", "form.motif_recurrence")
CHECKS = {"theme": ("form.motif_recurrence", -1), "register": ("arrangement.register_collisions", 1)}
# Segmentation parameters, fixed on the genre fixtures tests/fixtures/mgl/genres/*.mgl before the run (research R1).
HALF_KERNEL, THRESHOLD_SD, MIN_BARS, SAME_LABEL = 2, 0.0, 2, 0.95
STRATA = {"S1": ("claude-direct-mgl", "claude-tools"), "S2": ("local-llm", "local-llm-tools")}
DEVIATIONS = [
    "E02 method note: the entry names the segmentation script scripts/r6/e02/segment_notes.py; the folder is now "
    "scripts/experiments/ and the segmentation lives in scripts/experiments/e02/analysis.py (the round plan's file).",
    "E02 method note: the entry names `studio reproduce` for realisation; it prints the SMF hash but writes no file, so "
    "realisations come from `studio snapshot` with the same plan and seed; `studio reproduce` is the compile check.",
    "E02 method note: the entry names `studio analyze`; the registry metrics come from `studio metrics` (the same "
    "registry, mean over the arm's seeds).",
]


# ---- plan rewrites ----
def statements(text):
    out, cur, depth = [], "", 0
    for line in text.splitlines():
        line = line.split("//")[0].strip()
        if not line:
            continue
        cur = f"{cur} {line}" if cur else line
        depth += line.count("{") - line.count("}")
        if depth <= 0:
            out.append(cur)
            cur, depth = "", 0
    return out + ([cur] if cur else [])


def clauses(body):
    out, cur, depth = [], "", 0
    for ch in body:
        depth += (ch == "{") - (ch == "}")
        if ch == ";" and depth == 0:
            out.append(cur.strip())
            cur = ""
        else:
            cur += ch
    return [c for c in out + [cur.strip()] if c]


def track(stmt, keep):
    m = re.fullmatch(r"(TRACK\s+\S+\s*)\{(.*)\}", stmt)
    if not m:
        return stmt
    return m.group(1) + "{ " + "; ".join(c for c in (keep(c) for c in clauses(m.group(2))) if c) + " }"


SECTION = re.compile(r"SECTION\s+(\S+)\s+(\d+)\s+BARS?\b\s*(\{.*\})?")


def sections(stmts):
    out = []
    for s in stmts:
        m = SECTION.fullmatch(s)
        if m:
            body = m.group(3) or ""
            typ, en = re.search(r"TYPE\s+(\w+)", body), re.search(r"ENERGY\s+([\d.]+)", body)
            out.append({"name": m.group(1), "bars": int(m.group(2)), "type": typ.group(1) if typ else m.group(1),
                        "energy": float(en.group(1)) if en else 0.5, "body": body})
    return out


def no_section_refs(c):
    return None if c.startswith(("SECTIONS", "IN ")) else c


def replace_sections(stmts, new):
    out, done = [], False
    for s in stmts:
        if SECTION.fullmatch(s):
            if not done:
                out += new
                done = True
        else:
            out.append(track(s, no_section_refs) if s.startswith("TRACK") else s)
    return out


def flat(stmts):
    secs = sections(stmts)
    if not secs:
        return stmts
    total = sum(s["bars"] for s in secs)
    energy = sum(s["bars"] * s["energy"] for s in secs) / total
    return replace_sections(stmts, [f"SECTION FLAT {total} BARS {{ TYPE VERSE; ENERGY {energy:.2f} }}"])


def looped(stmts):
    secs = sections(stmts)
    if not secs:
        return stmts
    pick = next((s for s in secs if s["type"] == "VERSE"), secs[0])
    k = max(1, round(sum(s["bars"] for s in secs) / pick["bars"]))
    return replace_sections(stmts, [f"SECTION LOOP_{i + 1} {pick['bars']} BARS {pick['body']}".rstrip() for i in range(k)])


def no_theme(stmts):
    def keep(c):
        if c.startswith("THEME"):
            return None
        m = re.fullmatch(r"IN\s+(\S+)\s*\{(.*)\}", c)
        if m:
            inner = [x for x in clauses(m.group(2)) if not x.startswith("THEME")]
            return f"IN {m.group(1)} {{ {'; '.join(inner)} }}" if inner else None
        return c
    return [track(s, keep) if s.startswith("TRACK") else s for s in stmts if not s.startswith("THEME")]


def no_register(stmts):
    return [track(s, lambda c: None if c.startswith("REGISTER") else c) if s.startswith("TRACK") else s for s in stmts]


REWRITES = {"full": lambda s: s, "flat": flat, "theme": no_theme, "register": no_register, "looped": looped}


# ---- notes-only segmentation ----
def bar_ticks(song):
    mm = smf.metre_map(song)
    num, den = (mm[0][1], mm[0][2]) if mm else (4, 4)
    return song["ppq"] * 4 * num // den


def bar_vectors(song):
    """One vector per bar: per-channel onset counts (log1p), L2-normalised."""
    notes, bar = smf.notes(song), bar_ticks(song)
    if not notes or bar <= 0:
        return []
    rows = [[0.0] * 16 for _ in range(max(n[1] for n in notes) // bar + 1)]
    for _t, onset, _p, _d, _v, ch in notes:
        rows[onset // bar][ch] += 1
    out = []
    for r in rows:
        r = [math.log1p(x) for x in r]
        norm = math.sqrt(sum(x * x for x in r))
        out.append([x / norm for x in r] if norm else r)
    return out


def cosine(a, b):
    na, nb = math.sqrt(sum(x * x for x in a)), math.sqrt(sum(x * x for x in b))
    return sum(x * y for x, y in zip(a, b)) / (na * nb) if na and nb else 0.0


def segment(v):
    """(segment start bars, recurrence labels) of the bar vectors."""
    n = len(v)
    if n < 2 * MIN_BARS:
        return ([0], [0]) if n else ([], [])
    sim = [[cosine(v[i], v[j]) for j in range(n)] for i in range(n)]
    nov = [0.0] * (n + 1)
    for t in range(1, n):
        s = w = 0
        for i in range(-HALF_KERNEL, HALF_KERNEL):
            for j in range(-HALF_KERNEL, HALF_KERNEL):
                if 0 <= t + i < n and 0 <= t + j < n:
                    s += (1 if (i < 0) == (j < 0) else -1) * sim[t + i][t + j]
                    w += 1
        nov[t] = s / w if w else 0.0
    vals = nov[1:n]
    mu = sum(vals) / len(vals)
    cut = mu + THRESHOLD_SD * math.sqrt(sum((x - mu) ** 2 for x in vals) / len(vals))
    peaks = sorted((t for t in range(1, n) if nov[t] >= cut and nov[t] >= nov[t - 1] and nov[t] >= nov[t + 1]),
                   key=lambda t: (-nov[t], t))
    bounds = []
    for t in peaks:
        if MIN_BARS <= t <= n - MIN_BARS and all(abs(t - b) >= MIN_BARS for b in bounds):
            bounds.append(t)
    starts = [0] + sorted(bounds)
    spans = list(zip(starts, starts[1:] + [n]))
    means = [[sum(v[i][d] for i in range(a, z)) / (z - a) for d in range(len(v[0]))] for a, z in spans]
    labels = []
    for i, m in enumerate(means):
        best = max(range(i), key=lambda j: cosine(m, means[j]), default=None)
        same = best is not None and cosine(m, means[best]) >= SAME_LABEL
        labels.append(labels[best] if same else max(labels, default=-1) + 1)
    return starts, labels


def canon(seq):
    first = {}
    return [first.setdefault(x, len(first)) for x in seq]


def brief_order(side):
    return canon([re.sub(r"[\s\d]+$", "", s["name"]).lower() for s in ((side.get("sections") or {}).get("value") or [])])


def form_score(labels, target):
    count_ok, order_ok = len(labels) == len(target), canon(labels) == target
    return count_ok, order_ok, (count_ok + order_ok) / 2


def sidecar_attrs(side):
    """S3 sidecar key 'C major' as corpus.key_met attributes."""
    m = re.fullmatch(r"([A-G])([#b]?)\s+(\w+)", ((side.get("key") or {}).get("value") or "").strip())
    if not m:
        return {}
    pc = (corpus.PITCH_CLASS[m.group(1)] + {"#": 1, "b": -1, "": 0}[m.group(2)]) % 12
    return {"key_tonic": {"value": m.group(1) + m.group(2), "pc": pc}, "mode": {"value": m.group(3).lower()}}


# ---- studio steps ----
def crashed(code, env):
    return code is None or code == 1 or (code != 0 and env is None)


def call(ctx, unit, args):
    code, env = ctx.studio("release", "midigenesis_ws", args)
    if crashed(code, env):
        ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
        return "excluded", None
    return ("ok", env.get("result") or {}) if code == 0 else ("refused", None)


def run_unit(ctx, u, plans, work):
    """Realise every compilable arm of one unit; returns {arm: values} and realisation rows."""
    values, rows = {}, []
    for arm, rec in plans.items():
        if rec["status"] != "ablated":
            continue
        plan = ctx.out_dir / rec["file"]
        st, _ = call(ctx, f"{u['unit']}/{arm}/compile", ["reproduce", "--mgl", str(plan), "--seed", str(u["seeds"][0])])
        if st != "ok":
            rec["status"] = "uncompilable" if st == "refused" else "excluded"
            continue
        scores, keys = [], []
        for seed in u["seeds"]:
            mid = work / f"{u['stratum']}-{u['unit']}-{arm}-{seed}.mid"
            row = {"stratum": u["stratum"], "unit": u["unit"], "arm": arm, "seed": seed}
            st, _ = call(ctx, f"{u['unit']}/{arm}/{seed}", ["snapshot", "--input", str(plan), "--seed", str(seed),
                                                            "--out", str(mid), "--overwrite"])
            if st != "ok" or not mid.is_file():
                rows.append(dict(row, status=st if st == "excluded" else "refused"))
                continue
            row["status"] = "scored"
            if u["target"] is not None:
                starts, labels = segment(bar_vectors(smf.read(mid.read_bytes())))
                row.update(boundaries=starts, labels=labels)
                row["count_ok"], row["order_ok"], row["score"] = form_score(labels, u["target"])
                scores.append(row["score"])
            st, res = call(ctx, f"{u['unit']}/{arm}/{seed}/adherence",
                           ["adherence", "--plan", str(plan), "--brief", str(u["brief"]), "--score", str(mid)])
            if st == "ok":
                svp = res.get("score_vs_plan") or {}
                row["realised_key"] = (res.get("realised_key") or {}).get("key")
                met = corpus.key_met(row["realised_key"], u["attrs"])
                row["key_met"] = None if not u["attrs"].get("key_tonic") else bool(met)
                row["tempo_pass"], row["metre_pass"] = ((svp.get(f) or {}).get("pass") for f in ("tempo", "metre"))
                row["sections_pass"] = (svp.get("sections") or {}).get("pass")
                if row["key_met"] is not None:
                    keys.append(float(row["key_met"]))
            if arm == "full" and seed == u["seeds"][0]:
                u["full_mid"] = mid
            rows.append(row)
        st, res = call(ctx, f"{u['unit']}/{arm}/metrics", ["metrics", "--mgl", str(plan), "--seeds",
                                                         ",".join(str(s) for s in u["seeds"])])
        metrics = {k: v for k, v in ((res or {}).get("values") or {}).items() if isinstance(v, (int, float))}
        values[arm] = {"score": stats.mean(scores) if scores else None, "key": stats.mean(keys) if keys else None,
                       "metrics": metrics, "sections": len(sections(statements(plan.read_text(encoding="utf-8"))))}
    return values, rows


# ---- statistics ----
_MDE = {}


def clean(x):
    if isinstance(x, float) and not math.isfinite(x):
        return None
    if isinstance(x, (list, tuple)):
        return [clean(v) for v in x]
    if isinstance(x, dict):
        return {k: clean(v) for k, v in x.items()}
    return x


def paired(units, ablation, get):
    """(group ids, full values, ablated values) with prompt-level means for S1/S2 (group = prompt)."""
    by = {}
    for group, vals in units:
        a, b = get(vals.get("full")), get(vals.get(ablation))
        if a is not None and b is not None:
            by.setdefault(group, []).append((a, b))
    ids = sorted(by)
    return ids, [stats.mean([x for x, _ in by[g]]) for g in ids], [stats.mean([y for _, y in by[g]]) for g in ids]


def one_sided(ctx, d):
    if ctx.fallback_active:
        t = stats.sign_test(d)
        return t["p_greater"], t["p_less"], "sign_test"
    t = stats.wilcoxon_signed_rank(d)
    return t["p_greater"], t["p_less"], "wilcoxon_signed_rank_exact"


MDE_BOUND = 5.0  # largest standardised effect searched


def mde_at(n):
    """(MDE in d units at power 0.8, note); the search bound with a note when n is too small to reach the power."""
    if n not in _MDE:
        _MDE[n] = stats.mde(lambda e: stats.power_wilcoxon(n, e)["power"], hi=MDE_BOUND)
    return (_MDE[n], None) if _MDE[n] is not None else         (MDE_BOUND, f"power 0.8 not reached for d <= {MDE_BOUND:g} at n = {n}; the value is the search bound")


def shift(d):
    hl = stats.hodges_lehmann(d)
    return {"estimate": hl["estimate"], "interval": hl["interval"], "method": hl["method"], "zeros": hl["zeros"]}


def tost_row(field, family, d):
    t = stats.tost_paired(d, MARGIN)
    return {"field": field, "family": family, "n": len(d), "estimate": t["estimate"], "interval90": t["interval90"],
            "equivalent": t["equivalent"], "outcome": t["outcome"], "raw": t}


def offtarget(units, families):
    out = {}
    for ab in ABLATIONS:
        rows = []
        ids, a, b = paired(units, ab, lambda v: (v or {}).get("key"))
        if ids:
            rows.append(tost_row("realised_key_met", "key", [x - y for x, y in zip(a, b)]))
        metric_ids = sorted({m for _, v in units for m in ((v.get("full") or {}).get("metrics") or {})})
        for mid in metric_ids:
            fam = families.get(mid)
            if fam is None or fam in CONTROLS[ab]:
                continue
            ids, a, b = paired(units, ab, lambda v, mid=mid: ((v or {}).get("metrics") or {}).get(mid))
            if len(ids) >= 2:
                rows.append(tost_row(mid, fam, [x - y for x, y in zip(a, b)]))
        out[ab] = rows
    return out


def red_team_loop(units):
    rows = []
    for mid in REPETITION:
        ids, full, loop = paired(units, "looped", lambda v, mid=mid: ((v or {}).get("metrics") or {}).get(mid))
        if not ids:
            rows.append({"metric": mid, "n": 0, "separation": None})
            continue

        def sep(pairs):
            auc = stats.auc_mann_whitney([x for x, _ in pairs], [y for _, y in pairs])
            return max(auc, 1 - auc) if auc == auc else float("nan")
        boot = stats.percentile_bootstrap_ci(list(zip(full, loop)), sep, effect="separation_auc")
        rows.append({"metric": mid, "n": len(ids), "separation": boot["estimate"], "interval": boot["interval"]})
    seps = [r["separation"] for r in rows if r["separation"] is not None]
    return {"case": "RT-C15-1", "threshold": 0.6, "rows": rows,
            "upheld": bool(seps) and all(s <= 0.6 for s in seps)}


def swap_notes(data, a, b, bar):
    """The SMF with the notes of sections a and b (equal length) exchanged; every other event kept."""
    song = smf.read(data)
    (sa, ea), (sb, eb) = ((s["start"] * bar, (s["start"] + s["bars"]) * bar) for s in (a, b))

    def move(e):
        if e[1] not in ("on", "off"):
            return e
        t = e[0]
        for (s0, e0), (s1, _e1) in (((sa, ea), (sb, eb)), ((sb, eb), (sa, ea))):
            if (s0 <= t < e0) if e[1] == "on" else (s0 < t <= e0):
                return (t - s0 + s1,) + tuple(e[1:])
        return e
    for tr in song["tracks"]:
        tr["events"] = sorted((move(e) for e in tr["events"]), key=lambda e: (e[0], 0 if e[1] == "off" else 1))
    return smf.write(song)


def red_team_swap(ctx, units, work):
    passes, swapped, not_swappable = 0, 0, []
    for u in units:
        secs, start = sections(statements(u["text"])), 0
        for s in secs:
            s["start"], start = start, start + s["bars"]
        pair = next(((x, y) for i, x in enumerate(secs) for y in secs[i + 1:]
                     if x["bars"] == y["bars"] and x["type"] != y["type"]), None)
        mid = u.get("full_mid")
        if pair is None or mid is None:
            not_swappable.append(u["unit"])
            continue
        out = work / f"swap-{u['unit']}.mid"
        out.write_bytes(swap_notes(mid.read_bytes(), *pair, bar_ticks(smf.read(mid.read_bytes()))))
        st, res = call(ctx, f"{u['unit']}/swap", ["adherence", "--plan", str(ctx.out_dir / u["plans"]["full"]["file"]),
                                                  "--score", str(out)])
        if st != "ok":
            not_swappable.append(u["unit"])
            continue
        swapped += 1
        passes += ((res.get("score_vs_plan") or {}).get("sections") or {}).get("pass") is True
    rate = passes / swapped if swapped else None
    return {"case": "RT-C17-1", "threshold": 0.1, "swapped": swapped, "passed": passes, "rate": rate,
            "not_swappable": not_swappable, "upheld": rate is not None and rate > 0.1}


def tempo_metre(rows):
    """By-construction checks: share of scored realisations whose tempo and metre match the plan, per stratum and arm."""
    out = {}
    for r in rows:
        if r.get("status") == "scored" and r.get("tempo_pass") is not None:
            c = out.setdefault(f"{r['stratum']}.{r['arm']}", {"realisations": 0, "tempo_pass": 0, "metre_pass": 0})
            c["realisations"] += 1
            c["tempo_pass"] += r["tempo_pass"] is True
            c["metre_pass"] += r["metre_pass"] is True
    return out


# ---- units ----
def s3_units(ctx):
    songs = sorted((ctx.root / SONGS).glob("main-*.mgl"))[:MAX_UNITS]
    out = []
    for song in songs:
        side_path = ctx.root / SIDECARS / f"{song.stem}.targets.json"
        side = json.loads(side_path.read_text(encoding="utf-8"))
        out.append({"stratum": "S3", "unit": song.stem, "group": song.stem, "text": song.read_text(encoding="utf-8"),
                    "brief": side_path, "attrs": sidecar_attrs(side), "target": brief_order(side),
                    "seeds": ctx.seeds[:N_SEEDS]})
    return out


def recorded_units(ctx, work):
    """S1/S2 units from the R6-220 loader; (units, excluded, coverage per stratum or None when sources are absent)."""
    missing = corpus.missing_local_sources(ctx.root)
    if missing:
        return [], [], [{"source_path": p, "present": False} for p in missing]
    attrs = {a["id"]: a for a in json.loads((ctx.root / corpus.TUNING_SIDECAR).read_text(encoding="utf-8"))["prompts"]}
    units, excluded = [], []
    for r in corpus.load(ctx.root).iter_records("cell"):
        stratum = next((s for s, arms in STRATA.items() if r["arm"] in arms), None)
        if stratum is None:
            continue
        if r["reason"] == "mgl_sha256_mismatch":
            ctx.exclude(r["id"], "plan file sha256 differs from its cell")
            excluded.append({"id": r["id"], "reason": "mgl_sha256_mismatch", "plan_file": r["plan_file"]})
            continue
        if r["grade"] != "bindable":
            continue
        brief = work / f"brief-{r['prompt']}.json"
        brief.write_text(json.dumps(corpus.brief_targets(attrs[r["prompt"]])), encoding="utf-8")
        units.append({"stratum": stratum, "unit": re.sub(r"[^\w.-]", "_", r["id"]), "group": r["prompt"], "arm": r["arm"],
                      "text": (ctx.root / r["plan_file"]).read_text(encoding="utf-8"), "brief": brief,
                      "attrs": attrs[r["prompt"]], "target": None, "seeds": [r["seed"]]})
    return units, excluded, None


def write_plans(ctx, units, analysis_sha):
    """Every ablated file with its sha256, written before any realisation."""
    records = []
    for u in units:
        stmts = statements(u["text"])
        u["plans"] = {}
        for arm, rewrite in REWRITES.items():
            new = rewrite(stmts)
            rec = {"stratum": u["stratum"], "unit": u["unit"], "arm": arm}
            if arm != "full" and new == stmts:
                rec.update(status="not_ablatable", file=None, sha256=None)
            else:
                text = "\n".join(new) + "\n"
                rel = f"plans/{u['stratum']}/{u['unit']}.{arm}.mgl"
                (ctx.out_dir / rel).parent.mkdir(parents=True, exist_ok=True)
                (ctx.out_dir / rel).write_bytes(text.encode("utf-8"))
                rec.update(status="ablated", file=rel, sha256=hashlib.sha256(text.encode("utf-8")).hexdigest())
            u["plans"][arm] = rec
            records.append(rec)
    write(ctx, "ablations.json", {"analysis_sha256": analysis_sha, "plans": records})
    return records


def write(ctx, name, obj):
    (ctx.out_dir / name).write_text(json.dumps(clean(obj), indent=1, sort_keys=True), encoding="utf-8")


def raw_table(ctx, s3, rows):
    """C13: E39's raw table of the primary: per S3 song and seed, full minus flat form score (null when the brief has no
    section order); a seed where either arm was not scored is a technical failure."""
    at = {(r["unit"], r["arm"], r["seed"]): r for r in rows if r["stratum"] == "S3"}
    out = []
    for u in s3:
        for seed in u["seeds"]:
            a, b = at.get((u["unit"], "full", seed)), at.get((u["unit"], "flat", seed))
            ok = bool(a and b and a["status"] == b["status"] == "scored")
            value = a["score"] - b["score"] if ok and "score" in a and "score" in b else None
            out.append(stats.raw_row(u["unit"], "flat", value, seed, ok))
    stats.write_raw_table(ctx.out_dir, out, "flat")


def counts(records):
    out = {}
    for r in records:
        c = out.setdefault(f"{r['stratum']}.{r['arm']}", {})
        c[r["status"]] = c.get(r["status"], 0) + 1
    return out


def analyze(ctx):
    ctx.out_dir.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="e02-"))
    try:
        s3 = s3_units(ctx)
        recorded, excluded, absent = recorded_units(ctx, work)
        analysis_sha = hashlib.sha256(Path(__file__).read_bytes()).hexdigest()
        records = write_plans(ctx, s3 + recorded, analysis_sha)
        code, env = ctx.studio("release", "midigenesis_ws", ["metrics", "card", "--all"])
        cards = ((env or {}).get("result") or {}).get("cards") or []
        families = {c["id"]: c["family"] for c in cards if str(c.get("family", "")).startswith("baseline.")
                    and str((c.get("definition") or {}).get("units", "")).startswith("ratio 0..1")}
        rows, done = [], {}
        for u in s3 + recorded:
            vals, r = run_unit(ctx, u, u["plans"], work)
            done.setdefault(u["stratum"], []).append((u["group"], vals))
            rows += r
        write(ctx, "ablations.json", {"analysis_sha256": analysis_sha, "plans": records})
        write(ctx, "realisations.json", rows)
        raw_table(ctx, s3, rows)
        s3_vals = done.get("S3", [])
        red = {"RT-C15-1": red_team_loop(s3_vals), "RT-C17-1": red_team_swap(ctx, s3, work)}
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return summarise(ctx, done, families, records, excluded, absent, red, rows)


def summarise(ctx, done, families, records, excluded, absent, red, rows):
    s3 = done.get("S3", [])
    pairs, secondaries, results = {}, [], {}
    for ab in ABLATIONS:
        ids, full, abl = paired(s3, ab, lambda v: (v or {}).get("score"))
        d = [x - y for x, y in zip(full, abl)]
        results[ab] = (ids, d)
        pairs[f"S3.{ab}"] = {"units": ids, "full": full, "ablated": abl, "diffs": d}
    off = {"S3": offtarget(s3, families)}
    strata = {}
    for s in ("S1", "S2"):
        if absent is not None:
            strata[s] = {"status": "not_estimable", "reason": "recorded MG-286 sources absent", "coverage": absent}
        elif not done.get(s):
            strata[s] = {"status": "not_estimable", "reason": "no accepted plan", "coverage": []}
        else:
            off[s] = offtarget(done[s], families)
            strata[s] = {"status": "estimated", "units": len({g for g, _ in done[s]})}
    checks = {"flat_declared_sections": sorted({v["flat"]["sections"] for _, v in s3 if "flat" in v}),
              "tempo_metre": tempo_metre(rows)}
    for ab, (mid, sign) in CHECKS.items():
        ids, a, b = paired(s3, ab, lambda v, mid=mid: ((v or {}).get("metrics") or {}).get(mid))
        moved = sum(1 for x, y in zip(a, b) if (y - x) * sign > 0)
        checks[ab] = {"metric": mid, "units": len(ids), "moved_as_expected": moved}
    seam = {}
    for ab in ABLATIONS:
        for mid in sorted({m for _, v in s3 for m in ((v.get("full") or {}).get("metrics") or {}) if m.startswith("seam.")}):
            ids, a, b = paired(s3, ab, lambda v, mid=mid: ((v or {}).get("metrics") or {}).get(mid))
            if ids:
                seam.setdefault(ab, {})[mid] = {"n": len(ids), "mean_difference": stats.mean([x - y for x, y in zip(a, b)])}
    effects = [f"{s}.{ab}: {r['field']}" for s, by in off.items() for ab, rs in by.items() for r in rs
               if not r["equivalent"]]
    write(ctx, "pairs.json", pairs)
    write(ctx, "offtarget.json", off)
    write(ctx, "redteam.json", red)

    for ab in ("theme", "register"):
        ids, d = results[ab]
        if d:
            p, _, method = one_sided(ctx, d)
            sh = shift(d)
            secondaries.append({"id": f"E02.{ab}", "n_units": len(d), "method": method, "p_raw": p,
                                "estimate": sh["estimate"], "interval": sh["interval"], "interval_method": sh["method"],
                                "zeros": sh["zeros"]})
    if secondaries:
        flags = stats.holm([(s["id"], s["p_raw"]) for s in secondaries])
        for s, f in zip(secondaries, flags):
            s["step_down_rejected"] = f["rejected"]
    secondary = {"offtarget": {s: {ab: [{k: v for k, v in r.items() if k != "raw"} for r in rs] for ab, rs in by.items()}
                               for s, by in off.items()},
                 "offtarget_effects": effects, "checks": checks, "seam": seam, "strata": strata, "redteam": red,
                 "ablation_counts": counts(records), "excluded": excluded,
                 "uncompilable": [f"{r['stratum']}.{r['unit']}.{r['arm']}" for r in records if r["status"] == "uncompilable"]}
    ids, d = results["flat"]
    coverage = [{"stratum": "S3", "units": len(s3), "paired": len(d)}] + [{"stratum": s, **v} for s, v in strata.items()]
    if not d:
        return clean({"outcome": "not_estimable", "reason": "no S3 full/flat pair left", "coverage": coverage,
                      "secondary": secondary})
    p, p_less, method = one_sided(ctx, d)
    sh = shift(d)
    primary = {"metric": "S3 brief-level form adherence (notes-only segmentation), full minus flat",
               "stratum": "S3", "estimate": sh["estimate"], "interval": sh["interval"], "p_raw": p,
               "method": method, "interval_method": sh["method"], "mean_difference": stats.mean(d),
               "n_units": len(d), "zeros": sh["zeros"], "mde": mde_at(len(d))[0], "mde_note": mde_at(len(d))[1],
               "mde_preregistered": {"family": 0.55, "round": 0.83}, "mde_unit": "standardised paired effect d"}
    if p < 0.05 and sh["estimate"] > 0:
        outcome, reason = "support", None
    elif p_less < 0.05 and sh["estimate"] < 0:
        outcome, reason = "contrary", f"flat above full: one-sided p (flat above full) = {p_less:.4g}"
    else:
        outcome, reason = "null", None
    res = {"outcome": outcome, "primary": primary, "secondaries": secondaries, "secondary": secondary,
           "coverage": coverage}
    if reason:
        res["reason"] = reason
    return clean(res)
