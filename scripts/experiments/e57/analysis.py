"""E57 LLM plan plus engines vs the parser-only route (MG-812, R6-221): registered analysis, run by run_experiment.py.

A descriptive re-measurement on the 30 tuning prompts. The accepted recorded plans of each LLM arm (R6-220 loader,
sha256-checked) are realised with their cell seeds (`studio snapshot`); the parser-only stand-ins P-text and P-hint and
the current-build engines A0-A3 (`studio lab arm`) run at every (prompt, seed) that has an LLM cell. One `studio
adherence` call per realisation reads its notes-only realised key, tempo and metre; they are judged against any prompt's
stated attributes (R6-220 sidecar) with the R6-007 tolerances, so a realisation is also judged against a deranged
prompt (shuffled-brief control) and random valid plans against every prompt (chance level). Counts and Wilson 95%
intervals only: no test, no p. Claude and local rows are never pooled or compared.

Outcome (spec FR-007): contrary when P-hint's parsed key differs from P-text's on a prompt (the X8 statement the hint
never changes the key); support otherwise; not_estimable when the recorded sources are absent, a unit is excluded for a
crash or timeout, or no plan is accepted at seed 2026.
"""
import json
import random
import shutil
import tempfile
from pathlib import Path

import corpus
import stats

PRIMARY_SEED = 2026
STAND_INS = ("P-text", "P-hint", "A0", "A1", "A2", "A3")
RANDOM_SEEDS = (2026, 7)
RANDOM_PLANS = 30
MAX_ATTEMPTS = 10
DERANGEMENT_SEED = 20261203
GRAMMAR = "docs/mgl/grammar/mgl-1.grammar.json"
NEUTRAL = "MGL 1\nTEMPO 120\nMETER 4/4\nSECTION A 8 BARS\n"
TONICS = ("C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B")
X8 = {"text_stand_in_key_met": 20, "hint_stand_in_key_met": 20, "b_vs_p_text": 10, "c_vs_p_text": 2}
CAUSE = ("evidence-build prompt grammar (never PromptKeyGrammar::Round1) and the notes-only realised key (X8 judged "
         "the declared or parsed key); X8 values are stated for comparison only, never reused")
DEVIATIONS = [
    "E57 method note: the entry cites the loader at scripts/r6/corpus/loader.py; the same R6-220 loader now lives at "
    "scripts/experiments/corpus.py (folder renamed 2026-12-05).",
    "E57 method note: the entry names `studio reproduce` for re-realisation; it writes no file, so the scored "
    "realisation comes from `studio snapshot` (equal SMF sha256); reproduce is the compile check of the random plans.",
    "E57 method note: the realised key, tempo and metre are read once per realisation with `studio adherence` and "
    "judged against the sidecar with the R6-007 tolerances outside the call, so one realisation is judged against its "
    "own, a deranged and every prompt's attributes.",
    "E57 method note: the R6-166 grammar export holds productions and example sentences, not a generator; random plans "
    "are drawn statement by statement (TEMPO, KEY, METER, SECTION values and the export's example harmony sentences).",
]


def realised(ctx, smf, plan):
    code, env = ctx.studio("release", "midigenesis_ws", ["adherence", "--plan", str(plan), "--score", str(smf)])
    if code is None or code == 1 or (code != 0 and env is None):
        return "excluded", None
    res = (env or {}).get("result") or {}
    if code != 0:
        return "refused", None
    svp = res.get("score_vs_plan") or {}
    try:
        tempo = float((svp.get("tempo") or {}).get("actual"))
    except (TypeError, ValueError):
        tempo = None
    return "ok", {"key": (res.get("realised_key") or {}).get("key"), "tempo": tempo,
                  "metre": (svp.get("metre") or {}).get("actual")}


def judge(real, attrs):
    """Per stated attribute: True / False; None when the prompt does not state it."""
    out = {"tempo": None, "metre": None, "key": None}
    if attrs.get("tempo"):
        out["tempo"] = real["tempo"] is not None and abs(real["tempo"] - float(attrs["tempo"]["value"])) <= 0.5
    if attrs.get("metre"):
        out["metre"] = real["metre"] == attrs["metre"]["value"]
    if attrs.get("key_tonic"):
        out["key"] = corpus.key_met(real["key"], attrs) is True
    return out


def share(v):
    stated = [x for x in v.values() if x is not None]
    return sum(stated) / len(stated) if stated else None


def snapshot(ctx, plan, seed, out):
    code, env = ctx.studio("release", "midigenesis_ws", ["snapshot", "--input", str(plan), "--seed", str(seed),
                                                         "--out", str(out), "--overwrite"])
    if code is None or code == 1 or (code != 0 and env is None):
        return "excluded"
    return "ok" if code == 0 and out.is_file() else "refused"


def interval(k, n):
    lo, hi = stats.wilson(k, n)
    return [round(lo, 6), round(hi, 6)] if n else None


def compare(llm, other, prompts):
    """llm / other: {prompt: row}; ITT over `prompts` (missing or not accepted = not met), PP over accepted plans."""
    def met(row):
        return bool(row and row.get("verdicts") and row["verdicts"]["key"])

    out = {}
    for name, units in (("itt", prompts), ("per_protocol", [p for p in prompts if (llm.get(p) or {}).get("status") in ("accepted", "refused")])):
        n = len(units)
        a, s = [met(llm.get(p)) for p in units], [met(other.get(p)) for p in units]
        b, c = sum(x and not y for x, y in zip(a, s)), sum(y and not x for x, y in zip(a, s))
        out[name] = {"n": n, "arm_met": sum(a), "against_met": sum(s), "arm_interval": interval(sum(a), n),
                     "against_interval": interval(sum(s), n), "b": b, "c": c, "b_interval": interval(b, n),
                     "c_interval": interval(c, n)}
    return out


def derangement(prompts):
    order, rng = list(prompts), random.Random(DERANGEMENT_SEED)
    for i in range(len(order) - 1, 0, -1):  # Sattolo: one cycle, so no prompt maps to itself
        j = rng.randrange(i)
        order[i], order[j] = order[j], order[i]
    return dict(zip(prompts, order))


def random_plan(rng, harmony):
    tonic, mode = rng.choice(TONICS), rng.choice(sorted(corpus.MODE_STEPS))
    lines = ["MGL 1", f"TEMPO {rng.randint(40, 200)}", f"KEY {tonic}_{mode.upper()}",
             f"METER {rng.randint(2, 7)}/{rng.choice((4, 8))}"]
    lines += [f"SECTION {name} {rng.choice((2, 4, 8))} BARS" for name in "ABCD"[:rng.randint(1, 4)]]
    if harmony and rng.random() < 0.5:
        lines.append(rng.choice(harmony))
    return "\n".join(lines) + "\n"


def random_baseline(ctx, tmp, neutral, attrs):
    prods = json.loads((ctx.root / GRAMMAR).read_text(encoding="utf-8"))["productions"]
    harmony = [s for p in prods if p["name"] == "harmony" for s in p.get("sentences", [])]
    out = {}
    for seed in RANDOM_SEEDS:
        rng, kept, attempts = random.Random(f"E57-random-{seed}"), [], 0
        tally = {f: {"met": 0, "judged": 0} for f in ("tempo", "metre", "key")}
        while len(kept) < RANDOM_PLANS and attempts < RANDOM_PLANS * MAX_ATTEMPTS:
            attempts += 1
            plan = tmp / f"random-{seed}-{attempts:04d}.mgl"
            plan.write_text(random_plan(rng, harmony), encoding="utf-8")
            code, _ = ctx.studio("release", "midigenesis_ws", ["reproduce", "--mgl", str(plan), "--seed", str(seed)])
            if code != 0:
                continue
            smf = plan.with_suffix(".mid")
            if snapshot(ctx, plan, seed, smf) != "ok":
                continue
            st, real = realised(ctx, smf, neutral)
            if st != "ok":
                continue
            kept.append(plan.name)
            for a in attrs.values():
                for f, v in judge(real, a).items():
                    if v is not None:
                        tally[f]["judged"] += 1
                        tally[f]["met"] += v
        for t in tally.values():
            t["rate"] = round(t["met"] / t["judged"], 6) if t["judged"] else None
        out[str(seed)] = {"kept": len(kept), "attempts": attempts, "attributes": tally}
    return out


def key_miss(attrs, real):
    t = attrs["key_tonic"]
    if "#" in t["value"] or "b" in t["value"][1:]:
        return "hyphenated_accidental"
    if not attrs.get("mode"):
        return "bare_tonic"
    if corpus.key_met(real and real["key"], {"key_tonic": t, "mode": None}):
        return "mode"
    return "other"


def analyze(ctx):
    missing = corpus.missing_local_sources(ctx.root)
    if missing:
        ctx.check("recorded_sources", "missing", f"{len(missing)} listed source(s) absent from this checkout")
        return {"outcome": "not_estimable",
                "reason": f"recorded sources absent from this checkout ({len(missing)}); no cell is synthesised",
                "coverage": [{"source_path": p, "present": False} for p in missing]}
    cells = [r for r in corpus.load(ctx.root).iter_records("cell") if r["arm"] in corpus.LLM_ARMS]
    attrs = {a["id"]: a for a in json.loads((ctx.root / corpus.TUNING_SIDECAR).read_text(encoding="utf-8"))["prompts"]}
    prompts = {p["id"]: p for p in json.loads((ctx.root / corpus.TUNING_PROMPTS).read_text(encoding="utf-8"))["prompts"]}
    rows, excluded = [], []
    tmp = Path(tempfile.mkdtemp(prefix="e57-"))
    try:
        neutral = tmp / "neutral.mgl"
        neutral.write_text(NEUTRAL, encoding="utf-8")
        for r in cells:  # LLM arms
            row = {k: r[k] for k in ("id", "arm", "provider", "label", "prompt", "seed")}
            row.update(kind="llm", status="not_accepted", realised=None, verdicts=None)
            if r["reason"] == "mgl_sha256_mismatch":
                ctx.exclude(r["id"], "plan file sha256 differs from its cell")
                excluded.append({"id": r["id"], "reason": "mgl_sha256_mismatch"})
                row["status"] = "excluded"
            elif r["grade"] == "bindable":
                plan, smf = ctx.root / r["plan_file"], tmp / f"{len(rows):05d}.mid"
                st = snapshot(ctx, plan, r["seed"], smf)
                st, real = realised(ctx, smf, plan) if st == "ok" else (st, None)
                if st == "excluded":
                    ctx.exclude(r["id"], "crash or timeout")
                    excluded.append({"id": r["id"], "reason": "crash or timeout"})
                row.update(status={"ok": "accepted"}.get(st, st), realised=real,
                           verdicts=judge(real, attrs[r["prompt"]]) if real else None)
            elif r["status"] != "ok":
                row["status"] = "failed"
            rows.append(row)
        units = sorted({(r["prompt"], r["seed"]) for r in cells})
        for prompt, seed in units:  # stand-ins at every (prompt, seed) with an LLM cell
            p = prompts[prompt]
            hints = p.get("hints") or {}
            for arm in STAND_INS:
                uid = f"standin:{arm}:{prompt}:{seed}"
                args = ["lab", "arm", "--arm", arm, "--prompt", p["text"], "--prompt-id", prompt, "--seed", str(seed),
                        "--out", str(tmp / f"{arm}-{prompt}-{seed}.mid"), "--overwrite"]
                if arm != "P-text":
                    args += ["--tempo-hint", str(hints["tempo"])] * ("tempo" in hints) + \
                            ["--genre-hint", str(hints["genre"])] * ("genre" in hints)
                code, env = ctx.studio("release", "midigenesis_ws", args)
                row = {"id": uid, "arm": arm, "kind": "stand_in", "provider": None, "prompt": prompt, "seed": seed,
                       "status": "ran", "realised": None, "verdicts": None, "parsed": None}
                res = ((env or {}).get("result") or {})
                if code is None or code == 1 or (code != 0 and env is None):
                    ctx.exclude(uid, "timeout" if code is None else f"crash exit {code}")
                    excluded.append({"id": uid, "reason": "crash or timeout"})
                    row["status"] = "excluded"
                elif code != 0:
                    row["status"] = "refused"
                else:
                    cs = res.get("constraint_set") or {}
                    row["parsed"] = {"key": cs.get("key"), "genre": cs.get("genre"),
                                     "grammar": (res.get("manifest") or {}).get("grammar")}
                    st, real = realised(ctx, tmp / f"{arm}-{prompt}-{seed}.mid", neutral)
                    if st == "excluded":
                        ctx.exclude(uid, "crash or timeout")
                        excluded.append({"id": uid, "reason": "crash or timeout"})
                    row["status"] = "ran" if st == "ok" else st
                    if real:
                        a = attrs[prompt]
                        row.update(realised=real, verdicts=judge(real, a))
                        if a.get("genre"):
                            row["verdicts"]["genre"] = str(cs.get("genre") or "").lower() == str(a["genre"]["value"]).lower()
                        if not row["verdicts"]["key"]:
                            row["key_miss"] = key_miss(a, real)
                rows.append(row)
        rand = random_baseline(ctx, tmp, neutral, attrs)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    def table(arm, seed, kind):
        return {r["prompt"]: r for r in rows if r["arm"] == arm and r["seed"] == seed and r["kind"] == kind}

    comparisons = []
    for arm in corpus.LLM_ARMS:
        for seed in sorted({r["seed"] for r in rows if r["arm"] == arm}):
            llm = table(arm, seed, "llm")
            provider = next(iter(llm.values()))["provider"]
            for other in STAND_INS:
                sti = table(other, seed, "stand_in")
                mine = {r["prompt"] for r in rows if r["kind"] == "llm" and r["provider"] == provider and r["seed"] == seed}
                ps = sorted(p for p, r in sti.items() if r["status"] == "ran" and p in mine)  # the provider's own units
                comparisons.append(dict(provider=provider, arm=arm, against=other, seed=seed, **compare(llm, sti, ps)))
    plans = [r for r in rows if r["kind"] == "llm" and r["status"] == "accepted"]
    der = derangement(sorted(attrs))
    shuffled = {}
    for r in plans:
        m, d = share(r["verdicts"]), share(judge(r["realised"], attrs[der[r["prompt"]]]))
        if m is None or d is None:
            continue
        s = shuffled.setdefault(r["arm"], {"provider": r["provider"], "diffs": []})
        s["diffs"].append(m - d)
    for s in shuffled.values():
        d = s.pop("diffs")
        s.update(plans=len(d), mean_difference=round(stats.mean(d), 6), positive=sum(x > 0 for x in d),
                 zero=sum(x == 0 for x in d), negative=sum(x < 0 for x in d))
    standin = [r for r in rows if r["kind"] == "stand_in"]
    misses = {}
    for r in standin:
        if r.get("key_miss"):
            k = misses.setdefault(f"{r['arm']}|{r['seed']}", {})
            k[r["key_miss"]] = k.get(r["key_miss"], 0) + 1
    genre = {}
    for r in standin:
        g = (r["verdicts"] or {}).get("genre")
        if g is not None:
            t = genre.setdefault(f"{r['arm']}|{r['seed']}", {"met": 0, "stated": 0})
            t["met"] += g
            t["stated"] += 1
    construction = {}
    for r in plans:
        t = construction.setdefault(r["arm"], {f: {"met": 0, "stated": 0} for f in ("tempo", "metre")})
        for f in ("tempo", "metre"):
            if r["verdicts"][f] is not None:
                t[f]["stated"] += 1
                t[f]["met"] += r["verdicts"][f]
    differ = []
    for prompt, seed in units:
        a = table("P-text", seed, "stand_in").get(prompt) or {}
        b = table("P-hint", seed, "stand_in").get(prompt) or {}
        if a.get("parsed") and b.get("parsed") and a["parsed"]["key"] != b["parsed"]["key"]:
            differ.append(f"{prompt}@{seed}: P-text {a['parsed']['key']}, P-hint {b['parsed']['key']}")

    def find(arm, against):
        return next((c for c in comparisons if c["arm"] == arm and c["against"] == against and c["seed"] == PRIMARY_SEED), None)

    prim, vs_text = find("claude-direct-mgl", "P-hint"), find("claude-direct-mgl", "P-text")
    x8 = [{"statement": "P-hint parsed key equals P-text's on every prompt and seed", "x8": 0, "observed": len(differ),
           "decisive": True, "detail": differ}]
    if vs_text:
        x8 += [{"statement": "P-text met the stated key at seed 2026", "x8": X8["text_stand_in_key_met"],
                "observed": vs_text["itt"]["against_met"], "decisive": False, "cause": CAUSE},
               {"statement": "claude-direct-mgl vs P-text key discordants b at seed 2026", "x8": X8["b_vs_p_text"],
                "observed": vs_text["itt"]["b"], "decisive": False, "cause": CAUSE},
               {"statement": "claude-direct-mgl vs P-text key discordants c at seed 2026", "x8": X8["c_vs_p_text"],
                "observed": vs_text["itt"]["c"], "decisive": False, "cause": CAUSE}]
    if prim:
        x8.append({"statement": "P-hint met the stated key at seed 2026", "x8": X8["hint_stand_in_key_met"],
                   "observed": prim["itt"]["against_met"], "decisive": False, "cause": CAUSE})
    for x in x8:
        x["agrees"] = x["observed"] == x["x8"]
    controls = {"shuffled": {"derangement": der, "arms": shuffled}, "random": rand}
    for name, obj in (("realisations.json", rows), ("comparisons.json", comparisons), ("controls.json", controls),
                      ("x8.json", x8)):
        (ctx.out_dir / name).write_text(json.dumps(obj, indent=1, sort_keys=True), encoding="utf-8")
    grammars = {arm: sorted({str(r["parsed"]["grammar"]) for r in standin if r["arm"] == arm and r.get("parsed")})
                for arm in STAND_INS}  # the prompt grammar each stand-in ran under (named, FR-006)
    coverage = [{"id": r["id"], "status": r["status"]} for r in rows]
    secondary = {"comparisons": len(comparisons), "shuffled": shuffled, "random": rand, "key_misses": misses,
                 "genre": genre, "by_construction": construction, "x8": x8, "excluded": excluded, "grammar": grammars,
                 "genre_llm": "not_estimable: MGL has no genre field",
                 "note": "Claude and local rows side by side, never pooled or compared"}
    crashed = [x for x in excluded if x["reason"] == "crash or timeout"]
    if crashed or not prim or not any(r["seed"] == PRIMARY_SEED and r["arm"] == "claude-direct-mgl" for r in plans):
        return {"outcome": "not_estimable", "coverage": coverage, "secondary": secondary,
                "reason": f"incomplete census: {len(crashed)} unit(s) excluded for a crash or timeout" if crashed
                else "no accepted claude-direct-mgl plan at seed 2026"}
    itt = prim["itt"]
    res = {"outcome": "contrary" if differ else "support",
           "primary": {"metric": "prompt-level realised-key satisfaction (notes-only key) of claude-direct-mgl and "
                                 "P-hint at seed 2026, ITT, with discordant counts",
                       "estimate": round(itt["arm_met"] / itt["n"], 6), "interval": itt["arm_interval"],
                       "hint_stand_in": {"estimate": round(itt["against_met"] / itt["n"], 6), "interval": itt["against_interval"]},
                       "b": itt["b"], "c": itt["c"], "b_interval": itt["b_interval"], "c_interval": itt["c_interval"],
                       "n_units": itt["n"], "per_protocol": prim["per_protocol"],
                       "x8": {"b_vs_p_text": X8["b_vs_p_text"], "c_vs_p_text": X8["c_vs_p_text"],
                              "hint_stand_in_key_met": X8["hint_stand_in_key_met"]}, "grammar": {a: grammars[a] for a in ("P-text", "P-hint")},
                       "mde": "not_applicable: descriptive reanalysis of X8 units (no test, no p)"},
           "secondary": secondary, "coverage": coverage}
    if differ:
        res["reason"] = "P-hint parsed key differs from P-text: " + "; ".join(differ[:10])
    return res
