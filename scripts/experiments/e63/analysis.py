"""E63 parser-only route on held-out phrasings (MG-817, R6-226): registered analysis, run by run_experiment.py.

The parser-only stand-in P-text (`studio lab arm --arm P-text`, prompt text only, no hints) realises every prompt of
three sets at three seeds: the committed held-out prompts P031..P040, the 30 sealed briefs of the verified holdout
(unsealed by MG-776 after the evidence build; the folder is a parameter, the default used only when `corpus.py holdout
verify` reports `verified`) and the tuning prompts P001..P030. One `studio adherence` call per realisation (the E57
helper) reads the notes-only key, the tempo and the metre; they are judged against the attributes the prompt's own
text states (hint-only attributes are never scored). Unit = prompt, value = met over stated attributes, mean over seeds.

Primary (spec FR-004): held-out minus tuning mean, percentile bootstrap within each set (10,000, seed 20261203), the
one-sided 95% lower bound and the bootstrap p of a difference at or below the margin -0.15. Outcome (FR-005): support
when p < 0.05 and the lower bound is above -0.15; contrary when the two-sided 95% upper bound is below -0.15; null
otherwise; not_estimable when a held-out source cannot be used, a set has fewer than 2 prompts or the arm ran the
Round 1 grammar.
"""
import importlib.util
import json
import re
import shutil
import tempfile
from pathlib import Path
from statistics import NormalDist

import corpus
import stats

# C13 (amendment (h), docs/lab/engineering/rounds/round6/contracts/e39-raw-tables.md): no mg.multiverse.raw/1
# table; the runner lists this reason in the manifest's raw_tables and E39 lists the primary as not covered.
RAW_TABLE_NOT_REPRESENTABLE = (
    "difference of the means of two independent prompt sets (held-out minus tuning) against the margin -0.15 "
    "(two-sample bootstrap); no paired units"
)

SEEDS = (20261203, 20261204, 20261205)
CHECK_SEED = 2026  # the E57 equality check (R6-221 primary seed)
MARGIN = -0.15
RESAMPLES = stats.BOOTSTRAP_RESAMPLES
BOOT_SEED = stats.BOOTSTRAP_SEED
MAX_PROMPTS = None  # None in the registered run; dry runs bound every source to this many prompts
E57_CHECK = True
ATTRS = ("key_tonic", "mode", "tempo", "metre")
E57_FILE = Path(__file__).resolve().parents[1] / "e57" / "analysis.py"
E57_RESULT = "docs/lab/engineering/rounds/round6/results/E-57/result.json"
E57_STATEMENT = "P-text met the stated key at seed 2026"
KEY_VALUE = re.compile(r"([A-G])(#|b|-sharp|-flat)?(?:\s+([A-Za-z]+))?")
DEVIATIONS = [
    "E63 method note: the entry names scripts/r6/corpus/holdout_attributes.json; the same R6-220 sidecar lives at "
    "scripts/experiments/holdout_attributes.json (folder renamed 2026-12-05).",
    "E63 method note: the lower side is the percentile bootstrap of the two-set mean difference (prompts resampled "
    "within each set); its one-sided p is (count of resampled differences <= -0.15 + 1) / (resamples + 1). The entry's "
    "fallback is the same bootstrap, so the fallback changes only the method label.",
    "E63 method note: the outcome uses the raw p; Holm within family C01-R3 runs once in the evidence pack.",
    "E63 method note: the E57 equality check runs P-text at seed 2026 on the tuning prompts in addition to the three "
    "primary seeds; it never enters the primary.",
    "E63 method note: the derangement is a fixed function of seed 20261203 and the held-out id order (P031..P040, then "
    "the sealed brief file names of the committed sealed.sha256); derangement.json records it.",
]


def _e57():
    spec = importlib.util.spec_from_file_location("e57_analysis_for_e63", E57_FILE)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


E57 = _e57()  # one scoring rule for E57 and E63: realised, derangement, key_miss, NEUTRAL


def brief_attrs(doc, bid):
    """A sealed brief_targets.v1 sidecar in the R6-220 attribute shape; stated_in_text true -> source text."""
    out = {"id": bid, "tempo": None, "key_tonic": None, "mode": None, "metre": None}

    def src(f):
        return "text" if f.get("stated_in_text") is True else "hint"
    for field, name in (("tempo_bpm", "tempo"), ("metre", "metre")):
        f = doc.get(field)
        if isinstance(f, dict) and f.get("value") is not None:
            out[name] = {"value": f["value"], "source": src(f)}
    k = doc.get("key")
    m = KEY_VALUE.fullmatch(str(k.get("value") or "").strip()) if isinstance(k, dict) else None
    if m:
        shift = {"#": 1, "-sharp": 1, "b": -1, "-flat": -1}.get(m.group(2) or "", 0)
        sign = {1: "#", -1: "b", 0: ""}[shift]
        out["key_tonic"] = {"value": m.group(1) + sign, "pc": (corpus.PITCH_CLASS[m.group(1)] + shift) % 12,
                            "source": src(k)}
        if m.group(3) and m.group(3).lower() in corpus.MODES:
            out["mode"] = {"value": m.group(3).lower(), "source": src(k)}
    return out


def text_attrs(a):
    """Only the attributes the prompt text states; a mode is judged with its tonic, so a mode without one is dropped."""
    out = {k: a[k] for k in ATTRS if a.get(k) and a[k].get("source") == "text"}
    if "mode" in out and "key_tonic" not in out:
        out.pop("mode")
    return out


def verdicts(real, ta):
    """Per attribute True / False; None when the text does not state it (R6-007 tolerances)."""
    out = {k: None for k in ATTRS}
    if "tempo" in ta:
        out["tempo"] = real["tempo"] is not None and abs(real["tempo"] - float(ta["tempo"]["value"])) <= 0.5
    if "metre" in ta:
        out["metre"] = real["metre"] == ta["metre"]["value"]
    if "key_tonic" in ta:
        mode = (ta.get("mode") or {}).get("value")
        church = mode if mode and mode not in ("major", "minor", "ionian", "aeolian") else None
        out["key_tonic"] = corpus.key_met(real["key"], {"key_tonic": ta["key_tonic"],
                                                        "mode": {"value": church} if church else None}) is True
    if "mode" in ta:
        out["mode"] = corpus.key_met(real["key"], ta) is True
    return out


def score(v):
    stated = [x for x in v.values() if x is not None]
    return sum(stated) / len(stated) if stated else None


def units_from(root, prompts_rel, sidecar_rel, set_name, source):
    attrs = {a["id"]: a for a in json.loads((root / sidecar_rel).read_text(encoding="utf-8"))["prompts"]}
    prompts = json.loads((root / prompts_rel).read_text(encoding="utf-8"))["prompts"]
    return [{"set": set_name, "source": source, "id": p["id"], "text": p["text"],
             "attrs": text_attrs(attrs.get(p["id"]) or {})} for p in prompts]


def sealed_units(ctx, holdout):
    """(units, problem): the briefs of the given folder, or of the verified repository holdout."""
    skip = set()
    if holdout is None:
        try:
            doc = corpus.holdout_verify(ctx.root)
        except corpus.HoldoutExit as e:
            return [], f"holdout not verified: {e}"
        if doc.get("outcome") != "verified":
            return [], f"holdout not verified: {doc.get('outcome')}"
        record = json.loads((ctx.root / corpus.UNSEAL_RECORD).read_text(encoding="utf-8"))
        skip = {x.get("file") for x in record.get("excluded") or []}
        folder = ctx.root / corpus.HOLDOUT_DIR
    else:
        folder = Path(holdout)
    out = []
    for b in sorted((folder / "briefs").glob("*.md")):
        side = folder / "sidecars" / f"{b.stem}.targets.json"
        if f"briefs/{b.name}" in skip or f"sidecars/{side.name}" in skip:
            continue
        doc = json.loads(side.read_text(encoding="utf-8")) if side.is_file() else {}
        out.append({"set": "heldout", "source": "sealed", "id": b.stem,
                    "text": b.read_text(encoding="utf-8").strip(), "attrs": text_attrs(brief_attrs(doc, b.stem))})
    return out, None


def prompt_sets(ctx, holdout):
    """(held-out units, tuning units, problem)."""
    if not corpus.holdout_hash_ok(ctx.root):
        return [], [], "committed held-out prompts: holdout.json hash differs from the preregistration"
    sealed, problem = sealed_units(ctx, holdout)
    if problem:
        return [], [], problem
    committed = units_from(ctx.root, corpus.HOLDOUT_PROMPTS, corpus.HOLDOUT_SIDECAR, "heldout", "committed")
    tuning = units_from(ctx.root, corpus.TUNING_PROMPTS, corpus.TUNING_SIDECAR, "tuning", "tuning")
    cut = (lambda u: u[:MAX_PROMPTS]) if MAX_PROMPTS else (lambda u: u)
    return cut(committed) + cut(sealed), cut(tuning), None


def realise(ctx, u, seed, smf, neutral):
    """One seed row of a unit: P-text from the text alone, then the realised key, tempo and metre."""
    uid = f"{u['set']}:{u['id']}:{seed}"
    row = {"seed": seed, "status": "ok", "grammar": None, "defaulted": None, "verdicts": None, "value": None}
    zeros = {k: (False if k in u["attrs"] else None) for k in ATTRS}
    code, env = ctx.studio("release", "midigenesis_ws", ["lab", "arm", "--arm", "P-text", "--prompt", u["text"],
                                                         "--prompt-id", u["id"], "--seed", str(seed),
                                                         "--out", str(smf), "--overwrite"])
    if code is None or code == 1 or (code != 0 and env is None):
        ctx.exclude(uid, "timeout" if code is None else f"crash exit {code}")
        row["status"] = "excluded"
        return row
    if code != 0:  # a refusal is not a technical failure: intention to treat, every stated attribute missed
        row.update(status="refused", exit=code, verdicts=zeros, value=score(zeros))
        return row
    res = (env or {}).get("result") or {}
    row.update(grammar=(res.get("manifest") or {}).get("grammar"), defaulted=list(res.get("defaulted") or []))
    st, real = E57.realised(ctx, smf, neutral)
    if st == "excluded":
        ctx.exclude(uid, "crash or timeout")
        row["status"] = "excluded"
        return row
    if st != "ok":
        row.update(status="refused", verdicts=zeros, value=score(zeros))
        return row
    v = verdicts(real, u["attrs"])
    row.update(realised=real, verdicts=v, value=score(v))
    if v["key_tonic"] is False or v["mode"] is False:
        row["key_miss"] = E57.key_miss(u["attrs"], real)
    if v["tempo"] is False:
        row["tempo_miss"] = "announced_default" if "tempo" in row["defaulted"] else "other"
    return row


def prompt_row(u, seeds):
    vals = [s["value"] for s in seeds if s["value"] is not None]
    status = "no_text_attribute" if not u["attrs"] else ("ok" if vals else "no_seed")
    return {"set": u["set"], "source": u["source"], "id": u["id"], "attrs": u["attrs"], "seeds": seeds,
            "status": status, "value": stats.mean(vals) if status == "ok" else None}


def two_set_bootstrap(held, tune):
    """Held-out minus tuning mean; each draw resamples both sets within themselves (one RandomStream)."""
    rng, diffs = stats.RandomStream(BOOT_SEED), []
    for _ in range(RESAMPLES):
        h = [held[rng.range(0, len(held) - 1)] for _ in held]
        t = [tune[rng.range(0, len(tune) - 1)] for _ in tune]
        diffs.append(stats.mean(h) - stats.mean(t))
    return diffs


def noninferiority(held, tune):
    diffs = two_set_bootstrap(held, tune)
    below = sum(d <= MARGIN for d in diffs)
    at_most, at_least = sum(d <= 0 for d in diffs), sum(d >= 0 for d in diffs)
    return {"estimate": stats.mean(held) - stats.mean(tune),
            "interval": [stats.quantile7(diffs, 0.025), stats.quantile7(diffs, 0.975)],
            "lower_one_sided_95": stats.quantile7(diffs, 0.05),
            "p_raw": (below + 1) / (RESAMPLES + 1),
            "p_two_sided_zero": min(1.0, 2 * (min(at_most, at_least) + 1) / (RESAMPLES + 1))}


def sd(v):
    m = stats.mean(v)
    return (sum((x - m) ** 2 for x in v) / (len(v) - 1)) ** 0.5 if len(v) > 1 else 0.0


def mde_for(held, tune):
    """Normal theory: the true difference must exceed the margin by this much for power 0.8 at one-sided alpha 0.05."""
    z = NormalDist().inv_cdf(0.95) + NormalDist().inv_cdf(0.80)
    return z * (sd(held) ** 2 / len(held) + sd(tune) ** 2 / len(tune)) ** 0.5


def coverage_table(rows):
    """Per attribute on held-out prompts: a prompt meets it when at least 2 of 3 seeds (a majority of its seeds) do."""
    out = {}
    for k in ATTRS:
        judged = [[s["verdicts"][k] for s in r["seeds"] if s["verdicts"] and s["verdicts"][k] is not None]
                  for r in rows if k in r["attrs"]]
        judged = [j for j in judged if j]
        met = sum(sum(j) * 2 > len(j) for j in judged)
        lo, hi = stats.wilson(met, len(judged)) if judged else (None, None)
        out[k] = {"k": met, "n": len(judged), "interval": [lo, hi] if judged else None}
    return out


def misses(rows, field):
    out = {}
    for r in rows:
        for s in r["seeds"]:
            if s.get(field):
                out[s[field]] = out.get(s[field], 0) + 1
    return out


def e57_check(ctx, tuning, tmp, neutral):
    """P-text's key-met count at seed 2026 on the tuning prompts against E57's recorded count."""
    recorded = None
    try:
        doc = json.loads((ctx.root / E57_RESULT).read_text(encoding="utf-8"))
        if doc.get("of_record") is True:
            recorded = next((x.get("observed") for x in (doc.get("secondary") or {}).get("x8") or []
                             if x.get("statement") == E57_STATEMENT), None)
    except (OSError, ValueError, AttributeError, TypeError):
        recorded = None
    if not E57_CHECK or not isinstance(recorded, int):
        return {"status": "not_estimable", "reason": "E57 has no recorded result with the seed-2026 P-text key count"}
    full = {a["id"]: a for a in json.loads((ctx.root / corpus.TUNING_SIDECAR).read_text(encoding="utf-8"))["prompts"]}
    met = 0
    for i, u in enumerate(tuning):
        row = realise(ctx, dict(u, set="check"), CHECK_SEED, tmp / f"check-{i:03d}.mid", neutral)
        met += bool(row.get("realised") and corpus.key_met(row["realised"]["key"], full[u["id"]]) is True)
    return {"status": "equal" if met == recorded else "differs", "ours": met, "recorded": recorded,
            "note": "E57 counts the prompts with a claude cell at seed 2026; E63 counts every tuning prompt"}


def write(ctx, name, obj):
    (ctx.out_dir / name).write_text(json.dumps(obj, indent=1, sort_keys=True), encoding="utf-8")


def public(r):
    """A prompt row for the evidence: sealed briefs by id only (their text never leaves the holdout)."""
    return {k: v for k, v in r.items() if k != "text"}


def analyze(ctx, holdout=None):
    held_units, tune_units, problem = prompt_sets(ctx, holdout)
    if problem:
        ctx.check("heldout_sources", "missing", problem)
        return {"outcome": "not_estimable", "reason": problem,
                "coverage": [{"id": "sealed_briefs", "set": "heldout", "status": problem}]}
    ctx.check("heldout_sources", "ok", f"{len(held_units)} held-out and {len(tune_units)} tuning prompts")
    tmp = Path(tempfile.mkdtemp(prefix="e63-"))
    rows = []
    try:
        neutral = tmp / "neutral.mgl"
        neutral.write_text(E57.NEUTRAL, encoding="utf-8")
        for u in held_units + tune_units:
            seeds = [realise(ctx, u, s, tmp / f"{len(rows):03d}-{s}.mid", neutral) if u["attrs"] else None
                     for s in SEEDS]
            rows.append(prompt_row(u, [s for s in seeds if s]))
        check = e57_check(ctx, tune_units, tmp, neutral)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    held = [r for r in rows if r["set"] == "heldout"]
    tune = [r for r in rows if r["set"] == "tuning"]
    order = [r["id"] for r in held]
    der = E57.derangement(order) if len(order) > 1 else {}
    by_id = {r["id"]: r for r in held}
    for r in held:  # matched minus deranged: the same realisations judged against the partner's stated attributes
        p = by_id.get(der.get(r["id"]))
        vals = [score(verdicts(s["realised"], p["attrs"])) for s in r["seeds"] if s.get("realised")] if p else []
        vals = [v for v in vals if v is not None]
        r["partner"], r["deranged_value"] = der.get(r["id"]), stats.mean(vals) if vals and p["attrs"] else None
    write(ctx, "prompts.json", [public(r) for r in rows])
    write(ctx, "derangement.json", {"seed": E57.DERANGEMENT_SEED, "order": order, "map": der})
    grammars = sorted({str(s["grammar"]) for r in rows for s in r["seeds"] if s.get("grammar")})
    hv = [r["value"] for r in held if r["status"] == "ok"]
    tv = [r["value"] for r in tune if r["status"] == "ok"]
    excluded = [{"id": f"{r['set']}:{r['id']}:{s['seed']}", "reason": "crash or timeout"}
                for r in rows for s in r["seeds"] if s["status"] == "excluded"]
    refused = [{"id": f"{r['set']}:{r['id']}:{s['seed']}", "exit": s.get("exit")}
               for r in rows for s in r["seeds"] if s["status"] == "refused"]
    coverage = [{"id": r["id"], "set": r["set"], "source": r["source"], "status": r["status"]} for r in rows]
    # exploratory secondaries (FR-006): raw p per id; Holm step-down within the entry gives rejected flags only (the
    # runner records no adjusted value, MG-709)
    sources, secondaries = {}, []
    pairs = [r["value"] - r["deranged_value"] for r in held if r["status"] == "ok" and r["deranged_value"] is not None]
    derange = {"id": "E63.derangement", "n_units": len(pairs), "method": "wilcoxon_signed_rank_exact",
               "alternative": "matched above deranged", "p_raw": None}
    if len(pairs) >= 2:
        hl = stats.hodges_lehmann(pairs, resamples=RESAMPLES)
        derange.update(p_raw=stats.wilcoxon_signed_rank(pairs)["p_greater"], estimate=hl["estimate"],
                       interval=hl["interval"], interval_method="hodges_lehmann percentile bootstrap")
    secondaries.append(derange)
    for src in ("committed", "sealed"):
        sv = [r["value"] for r in held if r["source"] == src and r["status"] == "ok"]
        row = {"id": f"E63.source_{src}", "n_units": len(sv), "method": "percentile_bootstrap_ci",
               "alternative": "two-sided, difference to the tuning rate", "p_raw": None}
        if len(sv) >= 2 and len(tv) >= 2:
            b = noninferiority(sv, tv)
            row.update(p_raw=b["p_two_sided_zero"], estimate=b["estimate"], interval=b["interval"])
            sources[src] = {"status": "ok", "n": len(sv), "rate": stats.mean(sv), "difference": b["estimate"]}
        else:
            sources[src] = {"status": "not_estimable", "n": len(sv), "reason": "fewer than 2 prompts with a value"}
        secondaries.append(row)
    for row, cell in zip(secondaries, stats.holm([(x["id"], x["p_raw"]) for x in secondaries])):
        row["step_down_rejected"] = cell["rejected"]
    secondary = {"per_attribute": coverage_table(held), "sources": sources,
                 "misses": {"key": misses(held, "key_miss"), "tempo": misses(held, "tempo_miss")},
                 "e57_check": check, "grammar": grammars, "excluded": excluded, "refused": refused,
                 "no_text_attribute": [f"{r['set']}:{r['id']}" for r in rows if r["status"] == "no_text_attribute"],
                 "deviations": DEVIATIONS}
    if "round1" in grammars:
        return {"outcome": "not_estimable", "reason": "round1_grammar: P-text ran the Round 1 prompt grammar",
                "coverage": coverage, "secondary": secondary, "secondaries": secondaries}
    if len(hv) < 2 or len(tv) < 2:
        return {"outcome": "not_estimable", "coverage": coverage, "secondary": secondary, "secondaries": secondaries,
                "reason": f"fewer than 2 prompts with a value (held-out {len(hv)}, tuning {len(tv)})"}
    b = noninferiority(hv, tv)
    primary = {"metric": "prompt-level text-stated attribute satisfaction of P-text, held-out minus tuning",
               "estimate": round(b["estimate"], 6), "interval": [round(x, 6) for x in b["interval"]],
               "lower_one_sided_95": round(b["lower_one_sided_95"], 6), "margin": MARGIN,
               "p_raw": b["p_raw"], "method": "percentile_bootstrap_ci" if not ctx.fallback_active
               else "percentile_bootstrap_ci (fallback)", "n_units": len(hv), "n_tuning": len(tv),
               "rates": {"heldout": round(stats.mean(hv), 6), "tuning": round(stats.mean(tv), 6)},
               "mde": round(mde_for(hv, tv), 6),
               "mde_unit": "difference above the margin needed for power 0.8 (normal theory, observed prompt SDs)",
               "resamples": RESAMPLES, "seed": BOOT_SEED, "grammar": grammars}
    if b["p_raw"] < 0.05 and b["lower_one_sided_95"] > MARGIN:
        outcome, reason = "support", None
    elif b["interval"][1] < MARGIN:
        outcome, reason = "contrary", "held-out coverage clearly below the tuning rate (upper bound below -0.15)"
    else:
        outcome, reason = "null", "non-inferiority at margin 0.15 not shown with this n"
    res = {"outcome": outcome, "primary": primary, "secondaries": secondaries, "secondary": secondary,
           "coverage": coverage}
    if reason:
        res["reason"] = reason
    return res
