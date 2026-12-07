"""E50 diagnostic information and fix effectiveness (MG-806, R6-175): registered analysis, run by run_experiment.py.

Contrast entry (family C05-R3). Items follow the declared seeding procedure (spec FR-003): for every error code of
the diagnostic registry whose registry example is an MGL plan, the example itself and the example's body appended to
each R6-004 song; an item is kept when `studio mgl validate` reports the seeded code as its first error, and a code
is reachable when its bare example is kept. Each item gets one offline repair turn per information arm through
`studio mgl repair --provider mock --info code|locator|hint|fix` (arms A..D): the product's frozen mechanical repairer
as the in-process mock provider's reply, 0 USD, never resent, never another provider.

Primary: per code the mean one-turn success (no error remains) of C minus B; the estimate is the mean over codes, the
raw p the one-sided paired t test on the code-level differences (validated cluster_mean_t; the sign test is the
pre-named fallback), the interval the validated code-cluster bootstrap of the item differences. Outcome on the raw p
(Holm runs once in R6-090): support (p < 0.05 and estimate > 0), contrary (estimate < 0, interval below 0), null,
or not_estimable (missing command, fewer than 25 reachable codes). A mechanism result about the diagnostics, never a
model result.
"""
import hashlib
import json
import re
from pathlib import Path

import stats

ARMS = (("A", "code"), ("B", "locator"), ("C", "hint"), ("D", "fix"))
MIN_CODES = 25
MAX_CODES = None   # every reachable code (the test's bounded dry run sets a small number)
ALPHA = 0.05
MDE = 0.51         # Cohen's d at the family level (entry E50, RP-175 power recheck)
RESAMPLES = stats.BOOTSTRAP_RESAMPLES   # 10,000 cluster bootstrap resamples (validated default)
SONGS = "tests/fixtures/r6/main/songs"
TAXONOMY = "tests/r6/mgl/taxonomy/taxonomy.json"   # MG-739 codes mined from stored Round 5 plans (R6-172)
REPAIRER = ("src/mgl/repair_turn.cpp", "include/midigenesis/mgl/repair_turn.h")
COMMANDS = ("mgl diagnostics", "mgl validate", "mgl repair")
ESCAPE = re.compile(re.escape(chr(92)) + "x([0-9a-fA-F]{2})")   # registry examples escape control bytes as \xNN
DEVIATIONS = [
    "E50 method note: the R6-169 seed table has no CLI exporter; items are the registry's plan examples and their "
    "bodies re-seeded into the 24 R6-004 songs (declared procedure, about 25 items per reachable code instead of about "
    "1,000 items); R6-172 mined instances are represented by marking the codes of the MG-739 taxonomy.",
    "E50 method note: `studio mgl repair` returns only the reply's sha256, so one-turn success is 'no error remains'; "
    "the entry's 'AST outside the seeded span unchanged' is reported as a proxy (reply equal to the fix-applied text).",
    "E50 method note: the product's locator level sends code and location without the message; the message is sent "
    "from the hint level on, so C minus B measures message plus hint.",
    "E50 method note: secondaries are recorded with raw p only; Holm within the entry and within C05-R3 runs in R6-090.",
]


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def safe(name: str) -> str:
    return re.sub(r"[^A-Za-z0-9._-]+", "_", name)


def first_error(env):
    """(first error diagnostic or None) of a validate envelope (the result rides beside the error on exit 4/5)."""
    for d in ((env or {}).get("result") or {}).get("diagnostics") or []:
        if d.get("severity") == "error":
            return d
    return None


def apply_fix(data: bytes, fix) -> bytes:
    """The item bytes with one offered fix's edits applied (byte offsets, back to front)."""
    for e in sorted(fix.get("edits") or [], key=lambda e: e.get("start", 0), reverse=True):
        data = data[:e["start"]] + str(e.get("replacement", "")).encode("utf-8") + data[e["end"]:]
    return data


def build_items(ctx, registry, songs, mined, folder):
    items, not_seedable, unreachable, dropped = [], {}, [], {}
    for c in registry:
        if MAX_CODES is not None and len({i["code"] for i in items}) >= MAX_CODES:
            break
        code, env = ctx.studio("release", "midigenesis_ws", ["mgl", "diagnostics", "--explain", c["code"]])
        entry = ((env or {}).get("result") or {}).get("entry") or {}
        if code != 0 or entry.get("example_kind") != "plan" or not entry.get("example"):
            not_seedable[c["code"]] = entry.get("example_kind") or "no example"
            continue
        example = ESCAPE.sub(lambda m: chr(int(m.group(1), 16)), entry["example"])
        body = "\n".join(ln for ln in example.split("\n") if not ln.startswith("MGL ")).strip("\n")
        candidates = [("example", example)] + [(p.stem, p.read_text(encoding="utf-8").rstrip("\n") + "\n" + body + "\n")
                                              for p in songs]
        for origin, text in candidates:
            path = folder / f"{safe(c['code'])}--{origin}.mgl"
            path.write_bytes(text.encode("utf-8"))
            vcode, venv = ctx.studio("release", "midigenesis_ws", ["mgl", "validate", "--mgl", str(path), "--fixes"])
            first = first_error(venv) if vcode in (0, 4, 5) else None
            if vcode not in (0, 4, 5):
                ctx.exclude(f"validate {path.name}", "timeout" if vcode is None else f"exit {vcode}")
            if not first or first.get("code") != c["code"]:
                if origin == "example":
                    unreachable.append(c["code"])
                    break
                dropped[c["code"]] = dropped.get(c["code"], 0) + 1
                continue
            fixes = first.get("fixes") or []
            items.append({"id": path.stem, "code": c["code"], "stage": c.get("stage"), "origin": origin,
                          "file": path, "sha256": sha256(text.encode("utf-8")), "fixes": len(fixes),
                          "fixed_sha256": sha256(apply_fix(text.encode("utf-8"), fixes[0])) if len(fixes) == 1 else None,
                          "mined": c["code"] in mined})
    return items, not_seedable, unreachable, dropped


def paired(items, attempts, hi, lo):
    """{code: [success(hi) - success(lo) per item observed in both arms]}."""
    out = {}
    for it in items:
        a, b = attempts.get((it["id"], hi)), attempts.get((it["id"], lo))
        if a and b:
            out.setdefault(it["code"], []).append(int(a["success"]) - int(b["success"]))
    return out


def raw_table(ctx, items, attempts):
    """C13: E39's raw table of the primary: unit = error code, one row per item in build order (no seed; aggregation
    skipped, so the unit value is the code mean), success of C minus B; an item missing an arm's attempt is a
    technical failure. Test level permutation: a substitute E39 level whose estimate is the estimand (mean of code
    means); the source's p is the cluster-mean t test."""
    rows = []
    for it in items:
        a, b = attempts.get((it["id"], "C")), attempts.get((it["id"], "B"))
        rows.append(stats.raw_row(it["code"], "B", int(a["success"]) - int(b["success"]) if a and b else None,
                                  ok=bool(a and b)))
    stats.write_raw_table(ctx.out_dir, rows, "B", dict(stats.RAW_LEVELS_HL, test="permutation"), ["aggregation"])


def contrast(ctx, diffs, name):
    """Code-level paired contrast: estimate (mean of code means), cluster bootstrap interval, one-sided raw p."""
    clusters = [diffs[c] for c in sorted(diffs)]
    means = [sum(v) / len(v) for v in clusters]
    if not means:
        return {"id": name, "estimate": None, "interval": None, "p_raw": None, "test": None, "n": 0}
    t = stats.cluster_mean_t(clusters)
    fallback = ctx.fallback_active or t.get("reason") is not None
    p = stats.sign_test(means)["p_greater"] if fallback else t["p_greater"]
    boot = stats.cluster_bootstrap_ci(clusters, resamples=RESAMPLES, seed=stats.BOOTSTRAP_SEED)
    return {"id": name, "estimate": sum(means) / len(means), "interval": list(boot["interval"]), "p_raw": p,
            "test": "sign_test" if fallback else "cluster_mean_t", "sided": "greater", "n": len(means),
            "n_items": sum(len(v) for v in clusters), "item_mean": boot["estimate"],
            "fallback_reason": ("method gate" if ctx.fallback_active else t.get("reason")) if fallback else None}


def mcnemar(items, attempts, hi, lo, name):
    b = c = 0
    for it in items:
        x, y = attempts.get((it["id"], hi)), attempts.get((it["id"], lo))
        if x and y:
            b += x["success"] and not y["success"]
            c += y["success"] and not x["success"]
    return {"id": name, "discordant_hi": b, "discordant_lo": c, "p_raw": stats.mcnemar_exact(b, c),
            "test": "exact_mcnemar (description, two-sided)"}


def analyze(ctx):
    if "release" not in ctx.bin_dirs:
        return {"outcome": "not_estimable", "reason": "no binaries for configuration release",
                "coverage": [{"arm": "release", "status": "no_binaries"}]}
    code, cat = ctx.studio("release", "midigenesis_ws", ["--help"])
    have = {c.get("id") for c in ((cat or {}).get("result") or {}).get("commands", [])}
    missing = [c for c in COMMANDS if c not in have]
    if missing:
        ctx.check("catalog", "missing", ", ".join(missing))
        return {"outcome": "not_estimable", "reason": f"midigenesis_ws (release) has no studio {missing[0]}",
                "coverage": [{"arm": "catalog", "status": f"missing {m}"} for m in missing]}
    root = Path(ctx.root)
    pin = {rel: sha256((root / rel).read_bytes().replace(b"\r\n", b"\n")) if (root / rel).is_file() else None
           for rel in REPAIRER}
    tax = root / TAXONOMY
    mined = {c["code"] for c in json.loads(tax.read_text(encoding="utf-8")).get("codes", [])} if tax.is_file() else set()
    code, env = ctx.studio("release", "midigenesis_ws", ["mgl", "diagnostics", "--list"])
    registry = sorted((c for c in ((env or {}).get("result") or {}).get("codes") or [] if c.get("severity") == "error"),
                      key=lambda c: c["code"])
    folder = ctx.out_dir / "items"
    folder.mkdir(parents=True, exist_ok=True)
    items, not_seedable, unreachable, dropped = build_items(ctx, registry, sorted((root / SONGS).glob("*.mgl")),
                                                            mined, folder)
    reachable = sorted({i["code"] for i in items})
    item_set = sha256("\n".join(sorted(i["sha256"] for i in items)).encode("utf-8"))
    ctx.check("item_set", "frozen", f"{len(items)} items, {len(reachable)} reachable codes, sha256 {item_set}")
    listing = [{k: (ctx.short(str(v)) if k == "file" else v) for k, v in i.items()} for i in items]
    (ctx.out_dir / "items.json").write_text(json.dumps({"repairer": pin, "item_set_sha256": item_set,
                                                         "items": listing}, indent=1, sort_keys=True), encoding="utf-8")
    base = {"repairer_pin": pin, "item_set_sha256": item_set, "reachable_codes": len(reachable),
            "items": len(items), "not_seedable": not_seedable, "unreachable": unreachable, "dropped": dropped,
            "mined_codes": sorted(set(reachable) & mined)}
    if len(reachable) < MIN_CODES:
        return {"outcome": "not_estimable",
                "reason": f"{len(reachable)} reachable codes, fewer than the {MIN_CODES} the primary needs",
                "coverage": [{"arm": "items", "status": f"{len(items)} items over {len(reachable)} codes"}],
                "secondary": base}

    attempts, excluded = {}, []
    for it in items:
        for arm, info in ARMS:
            rc, renv = ctx.studio("release", "midigenesis_ws",
                                  ["mgl", "repair", "--mgl", str(it["file"]), "--provider", "mock", "--info", info])
            res = (renv or {}).get("result") if rc == 0 else None
            if res is None:
                ctx.exclude(f"{it['id']} arm {arm}", "timeout" if rc is None else f"exit {rc}")
                excluded.append({"item": it["id"], "arm": arm, "status": "timeout" if rc is None else f"exit {rc}"})
                continue
            attempts[(it["id"], arm)] = {"success": res.get("errors_after") == 0, "outcome": res.get("outcome"),
                                         "worse": res.get("outcome") == "worse",
                                         "same_as_fix": bool(it["fixed_sha256"]) and
                                         res.get("reply_sha256") == it["fixed_sha256"]}

    raw_table(ctx, items, attempts)
    primary = contrast(ctx, paired(items, attempts, "C", "B"), "E50.c_minus_b")
    if primary["n"] < MIN_CODES:
        return {"outcome": "not_estimable", "reason": f"{primary['n']} codes with paired B and C items after "
                                                      f"exclusions, fewer than {MIN_CODES}",
                "coverage": [{"excluded": x} for x in excluded] or [{"arm": "repair", "status": "too few codes"}],
                "secondary": base}
    per_code = []
    for code_id in reachable:
        its = [i for i in items if i["code"] == code_id]
        row = {"code": code_id, "stage": its[0]["stage"], "mined": its[0]["mined"], "items": len(its)}
        for arm, _ in ARMS:
            obs = [attempts[(i["id"], arm)] for i in its if (i["id"], arm) in attempts]
            row[arm] = sum(o["success"] for o in obs) / len(obs) if obs else None
        row["c_minus_b"] = row["C"] - row["B"] if row["C"] is not None and row["B"] is not None else None
        per_code.append(row)
    (ctx.out_dir / "per-code.json").write_text(json.dumps(per_code, indent=1, sort_keys=True), encoding="utf-8")

    def rate(arm, key, among=None):
        obs = [attempts[(i["id"], arm)] for i in items if (i["id"], arm) in attempts and (among is None or among(i))]
        return sum(o[key] for o in obs) / len(obs) if obs else None

    stages = sorted({i["stage"] for i in items if i["stage"]})
    secondary = dict(base, by_arm={arm: rate(arm, "success") for arm, _ in ARMS},
                     by_stage={s: {arm: rate(arm, "success", lambda i, s=s: i["stage"] == s) for arm, _ in ARMS}
                               for s in stages},
                     new_error_rate={arm: rate(arm, "worse") for arm, _ in ARMS},
                     collateral_proxy={arm: rate(arm, "same_as_fix", lambda i: bool(i["fixed_sha256"]))
                                       for arm, _ in ARMS},
                     excluded=excluded, per_code="per-code.json",
                     primary_item_mean=primary["item_mean"], fallback_reason=primary["fallback_reason"])
    secondaries = [contrast(ctx, paired(items, attempts, "D", "C"), "E50.d_minus_c"),
                   contrast(ctx, paired(items, attempts, "B", "A"), "E50.b_minus_a"),
                   mcnemar(items, attempts, "C", "B", "E50.mcnemar_c_vs_b"),
                   mcnemar(items, attempts, "D", "C", "E50.mcnemar_d_vs_c"),
                   mcnemar(items, attempts, "B", "A", "E50.mcnemar_b_vs_a")]
    est, iv, p = primary["estimate"], primary["interval"], primary["p_raw"]
    negative = [r["code"] for r in per_code if r["c_minus_b"] is not None and r["c_minus_b"] < 0]
    if p < ALPHA and est > 0:
        outcome = "support"
    elif est < 0 and iv[1] < 0:
        outcome = "contrary"
    else:
        outcome = "null"
    if outcome == "contrary":
        secondary["negative_codes"] = negative
    return {"outcome": outcome,
            "primary": {"metric": "one-turn repair success (no error remains), arm C (hint) minus arm B (locator), "
                                  "mean of code-level differences; mechanical repairer on the mock provider",
                        "estimate": est, "interval": iv, "interval_method": "cluster_bootstrap_ci (codes, 10,000)",
                        "p_raw": p, "test": primary["test"], "sided": "one-sided, greater", "mde": MDE,
                        "mde_unit": "Cohen's d (family level)", "n": primary["n"], "n_items": primary["n_items"]},
            "secondaries": secondaries, "secondary": secondary,
            "coverage": [{"arm": arm, "status": "observed"} for arm, _ in ARMS] + [{"excluded": x} for x in excluded]}
