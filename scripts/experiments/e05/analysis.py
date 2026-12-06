"""E05 validator error rates (MG-771, R6-021): registered analysis, run by run_experiment.py.

900 labelled items made by seeded text edits of the 24 R6-004 songs (12 invalid and 6 valid-but-unusual classes, 50
items each; rules frozen in specs/771-mg-771-e05-validator-error-rate-study/contracts/e05-classes.md). Each item goes
through `studio plan lint` (parse, semantic validation and lint); each invalid item also through `studio plan apply
--replace --dry-run` (the patch path). Primary: false-pass rate on the 600 invalid items, Wilson 95% interval, raw
one-sided exact binomial p against 0.05 (H1 below; Holm once in R6-090, family C05-R2). Outcome order: not_estimable,
support (p < 0.05 and rate < 0.05), contrary (Wilson upper bound above 0.05, the falsifier), null.
"""
import hashlib
import json
import math
import random
import re

import stats

SONGS = "tests/fixtures/r6/main/songs"
BRIEFS = [f"main-{n:02d}" for n in range(1, 25)]
PER_CLASS = 50
P0 = 0.05


# ------------------------------------------------------------------------------------------------- edit rules
def _pick(rng, pattern, text, flags=re.M):
    ms = list(re.finditer(pattern, text, flags))
    return ms[rng.randrange(len(ms))] if ms else None


def _sub(text, m, new):
    return text[:m.start()] + new + text[m.end():]


def unknown_keyword(t, r):
    m = _pick(r, r"^(TEMPO|METER|KEY|COMPOSITION)\b", t)
    return m and _sub(t, m, m.group(1) + "X")


def bad_note(t, r):
    m = _pick(r, r"(?<=MOTIF )[^;]*", t)
    if not m:
        return None
    notes = m.group(0).split()
    i = r.randrange(len(notes))
    notes[i] = "H4" if notes[i] == "R" else "H" + notes[i][1:]
    return _sub(t, m, " ".join(notes))


def rhythm_count(t, r):
    m = _pick(r, r"(?<=RHYTHM )[^}]*?(?= \})", t)
    return m and _sub(t, m, " ".join(m.group(0).split()[:-1]))


def undefined_theme(t, r):
    m = _pick(r, r"(?<=THEME )[A-Z_0-9]+(?=;| \})", t)
    return m and _sub(t, m, "NO_SUCH_THEME")


def duplicate_track(t, r):
    m = _pick(r, r"^TRACK .*$", t)
    return m and t[:m.end()] + "\n" + m.group(0) + t[m.end():]


def bad_meter(t, r):
    m = _pick(r, r"^METER \d+/\d+", t)
    return m and _sub(t, m, r.choice(["METER 4/0", "METER 0/4", "METER 4/5"]))


def tempo_range(t, r):
    m = _pick(r, r"^TEMPO \d+", t)
    return m and _sub(t, m, "TEMPO " + r.choice(["0", "1000", "-5"]))


def unbalanced_brace(t, r):
    m = _pick(r, r"\}", t)
    return m and t[:m.start()] + t[m.end():]


def unknown_engine(t, r):
    m = _pick(r, r"(?<=ENGINE )[a-z_]+", t)
    return m and _sub(t, m, "no_such_engine")


def bad_register(t, r):
    m = _pick(r, r"(?<=REGISTER )([A-G][b#]?-?\d)\.\.([A-G][b#]?-?\d)", t)
    return m and _sub(t, m, m.group(2) + ".." + m.group(1))


def bad_key(t, r):
    m = _pick(r, r"^KEY \S+", t)
    return m and _sub(t, m, "KEY " + r.choice(["H_MAJOR", "C_PURPLE", "X"]))


def bad_chord(t, r):
    m = _pick(r, r"(?<=HARMONY main \{ )[^ |}]+", t)
    return m and _sub(t, m, "Qmaj9#")


def comments(t, r):
    lines = t.split("\n")
    i = r.randrange(2, len(lines))
    return "\n".join(lines[:i] + ["", "// a comment line added for E05"] + lines[i:])


def whitespace(t, r):
    return re.sub(r"; ", lambda m: ";   " if r.random() < 0.5 else "; ", t)


def track_order(t, r):
    ms = list(re.finditer(r"^TRACK .*$", t, re.M))
    tracks = [m.group(0) for m in ms]
    r.shuffle(tracks)
    for m, new in reversed(list(zip(ms, tracks))):
        t = _sub(t, m, new)
    return t


def rename_theme(t, r):
    names = re.findall(r"^THEME ([A-Z_0-9]+)", t, re.M)
    if not names:
        return None
    n = r.choice(names)
    return re.sub(rf"\b{n}\b", n + "_R", t)


def tempo_edge(t, r):
    m = _pick(r, r"^TEMPO \d+", t)
    return m and _sub(t, m, "TEMPO " + r.choice(["40", "220"]))


def title(t, r):
    m = _pick(r, r'^COMPOSITION ".*"', t)
    return m and _sub(t, m, 'COMPOSITION "' + r.choice(["Ä", "x", ("A very long title " * 3).strip()]) + '"')


INVALID = [unknown_keyword, bad_note, rhythm_count, undefined_theme, duplicate_track, bad_meter, tempo_range,
           unbalanced_brace, unknown_engine, bad_register, bad_key, bad_chord]
VALID = [comments, whitespace, track_order, rename_theme, tempo_edge, title]
CLASSES = [(f.__name__, "invalid", f) for f in INVALID] + [(f.__name__, "valid", f) for f in VALID]


def make_items(root, out):
    """The 900 items (frozen draw): item i of class k starts at song (i mod 24) + 1 with seed 20261203 + 1000 (k+1)
    + i; a rule that does not apply, or leaves the text unchanged, moves to the next song."""
    songs = {b: (root / SONGS / f"{b}.mgl").read_text(encoding="utf-8") for b in BRIEFS}
    out.mkdir(parents=True, exist_ok=True)
    items = []
    for k, (name, label, rule) in enumerate(CLASSES):
        for i in range(PER_CLASS):
            seed = 20261203 + 1000 * (k + 1) + i
            for step in range(len(BRIEFS)):
                song = BRIEFS[(i + step) % len(BRIEFS)]
                text = rule(songs[song], random.Random(seed))
                if text and text != songs[song]:
                    break
            else:
                raise RuntimeError(f"class {name} applies to no song")
            path = out / f"{name}-{i:02d}.mgl"
            path.write_bytes(text.encode("utf-8"))
            items.append({"id": f"{name}-{i:02d}", "class": name, "label": label, "song": song, "seed": seed,
                          "sha256": hashlib.sha256(text.encode("utf-8")).hexdigest(), "file": path})
    return items


# ------------------------------------------------------------------------------------------------- analysis
def discover(catalog):
    ids = {c.get("id") for c in (catalog or {}).get("result", {}).get("commands", [])}
    return [c for c in ("plan lint", "plan apply") if c not in ids]


def classify(ctx, unit, code, env):
    """'passed', 'rejected', 'internal' (exit 1, a rejected item without a located diagnostic) or 'excluded'."""
    if code is None or not 0 <= code <= 10:
        ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
        return "excluded"
    return "passed" if code == 0 else "internal" if code == 1 else "rejected"


def binom_cdf(k, n, p):
    return sum(math.comb(n, i) * p ** i * (1 - p) ** (n - i) for i in range(k + 1))


def mde(n, alpha=0.05, power=0.8):
    """0.05 - p1, p1 the largest true rate the one-sided exact test detects with the given power at this n."""
    kc = -1
    while binom_cdf(kc + 1, n, P0) <= alpha:
        kc += 1
    if kc < 0:
        return None
    lo, hi = 0.0, P0
    for _ in range(60):
        mid = (lo + hi) / 2
        lo, hi = (mid, hi) if binom_cdf(kc, n, mid) >= power else (lo, mid)
    return round(P0 - lo, 6)


def rate_row(k, n):
    lo, hi = stats.wilson(k, n) if n else (None, None)
    return {"k": k, "n": n, "rate": round(k / n, 6) if n else None,
            "wilson": [round(lo, 6), round(hi, 6)] if n else None}


def analyze(ctx):
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    missing = discover(catalog)
    if missing:
        ctx.check("catalog", "missing", ", ".join(missing))
        return {"outcome": "not_estimable", "reason": f"no studio {', '.join(missing)} in this build",
                "coverage": [{"unit": "900 items", "status": "no_" + missing[0].replace(" ", "_")}]}
    items = make_items(ctx.root, ctx.out_dir / "items")
    for it in items:
        code, env = ctx.studio("release", "midigenesis_ws", ["plan", "lint", "--mgl", str(it["file"])])
        it["lint"] = classify(ctx, it["id"] + "|lint", code, env)
        it["lint_code"] = ((env or {}).get("error") or {}).get("code")
        if it["label"] == "invalid" and it["lint"] != "excluded":
            code, env = ctx.studio("release", "midigenesis_ws", [
                "plan", "apply", "--mgl", str(it["file"]), "--input", str(ctx.root / SONGS / f"{it['song']}.mgl"),
                "--replace", "--dry-run"])
            ok = code is not None and 0 <= code <= 10
            if not ok:
                ctx.exclude(it["id"] + "|apply", "timeout" if code is None else f"crash exit {code}")
            it["visible"] = (code != 0 and bool(((env or {}).get("error") or {}).get("code"))) if ok else None
    listing = [{k: v for k, v in it.items() if k != "file"} for it in items]
    (ctx.out_dir / "items.json").write_text(json.dumps(listing, indent=1, sort_keys=True), encoding="utf-8")

    def obs(label):
        return [it for it in items if it["label"] == label and it["lint"] != "excluded"]

    inv, val = obs("invalid"), obs("valid")
    classes = []
    for name, label, _ in CLASSES:
        rows = [it for it in items if it["class"] == name]
        seen = [it for it in rows if it["lint"] != "excluded"]
        wrong = sum(1 for it in seen if (it["lint"] == "passed") == (label == "invalid"))
        classes.append(dict(rate_row(wrong, len(seen)), **{
            "class": name, "label": label, "items": len(rows), "passed": sum(it["lint"] == "passed" for it in seen),
            "internal": sum(it["lint"] == "internal" for it in seen), "excluded": len(rows) - len(seen),
            "error": "false_pass" if label == "invalid" else "false_reject"}))
    patch = [it for it in inv if it.get("visible") is not None]
    patch_row = dict(rate_row(sum(it["visible"] for it in patch), len(patch)),
                     invisible=[it["id"] for it in patch if not it["visible"]])
    internal = [{"id": it["id"], "label": it["label"], "code": it["lint_code"]} for it in items if it["lint"] == "internal"]
    per_class = {"classes": classes, "patch_path": patch_row, "internal_rejects": internal}
    (ctx.out_dir / "per-class.json").write_text(json.dumps(per_class, indent=1, sort_keys=True), encoding="utf-8")
    false_reject = rate_row(sum(it["lint"] != "passed" for it in val), len(val))
    secondary = {"false_reject": false_reject, "patch_path_visibility": {k: patch_row[k] for k in ("k", "n", "rate", "wilson")},
                 "patch_path_invisible": patch_row["invisible"], "internal_rejects": internal,
                 "per_class": [{k: c[k] for k in ("class", "label", "error", "k", "n", "rate")} for c in classes]}
    if not inv:
        return {"outcome": "not_estimable", "reason": "no invalid item observed",
                "coverage": [{"unit": it["id"], "status": it["lint"]} for it in items if it["label"] == "invalid"],
                "secondary": secondary}
    k, n = sum(it["lint"] == "passed" for it in inv), len(inv)
    lo, hi = stats.wilson(k, n)
    p = stats.binomial_exact(k, n, P0)["p_less"]
    rate = k / n
    support = p < 0.05 and rate < P0
    outcome = "support" if support else "contrary" if hi > P0 else "null"
    res = {"outcome": outcome,
           "primary": {"metric": "false-pass rate on invalid items (studio plan lint exit 0)", "estimate": rate,
                       "k": k, "n": n, "interval": [lo, hi], "interval_method": "wilson_ci",
                       "p_raw": p, "test": "exact_binomial one-sided (H1: rate < 0.05)", "p0": P0,
                       "support_raw": support, "mde": mde(n),
                       "false_passes": [it["id"] for it in inv if it["lint"] == "passed"]},
           "secondary": secondary}
    if outcome == "contrary":
        res["reason"] = f"Wilson upper bound {hi:.4f} > {P0} ({k} of {n} invalid items passed)"
    return res
