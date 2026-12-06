"""E48 critique checker validity, stored-critique support and explanation consistency (MG-804, R6-164): registered
analysis, run by run_experiment.py. Weight check: no p, no claim family, moves no claim reason.

Stage 1 (primary, a census): every statement of the frozen R6-211 set (tests/r6/critique/validation_set, verified
against its manifest) is checked alone with `studio critique check --facts facts.json --facts-song <song>`. Recall of
contradicted-or-unsupported statements and the false-flag rate on supported ones; not-checkable statements are their
own share. The check passes when recall >= 0.9 and the false-flag rate <= 0.02.
Stage 2 (only when stage 1 passes; counts and proportions with n, never tested): the stored R6-160 items read through
the R6-220 corpus loader against the facts they were given, faithful and planted mock commentary, and the
deterministic critic's own findings stated as text. Secondary: flip-without-local-change over 5 seeds per song
(`studio critique consistency`) and repeat identity. Lead decisions D1-D8: specs/804-.../plan.md.
"""
import hashlib
import json
import re
import sys
from pathlib import Path

SET_DIR = "tests/r6/critique/validation_set"
STORED_DIR = "tests/r6/critique/stored"
FACT_MAP = "tests/r6/e48/stored-fact-map.json"
SONG_DIR = "tests/fixtures/r6/main/songs"
SONGS = [f"main-{n:02d}" for n in range(1, 25)]
SEEDS = [20261203, 20261204, 20261205, 20261206, 20261207]
RECALL_BAR, FALSE_FLAG_BAR = 0.9, 0.02
MOCK_FACTS, MOCK_SHIFT = 5, 0.25
LIMIT = None  # statements checked in stage 1 (None = all; a bounded dry run sets a few)
FLAGGED = ("contradicted", "unsupported")


def sha256(b):
    return hashlib.sha256(b).hexdigest()


def prop(k, n):
    return {"k": k, "n": n, "rate": k / n if n else None}


def verify_set(root):
    """[problem] of the R6-211 set against its manifest (sha256 of every listed file)."""
    man = json.loads((root / SET_DIR / "manifest.json").read_text(encoding="utf-8"))
    files = man.get("files") or {}
    rows = files.items() if isinstance(files, dict) else [(f.get("path"), f) for f in files]
    bad = []
    for path, row in rows:
        want = row.get("sha256") if isinstance(row, dict) else row
        p = root / path
        if not p.is_file() or sha256(p.read_bytes()) != want:
            bad.append(path)
    return bad if rows else ["manifest lists no files"]


def check(ctx, unit, args):
    """The `critique check` result of one call, or None (excluded technical failure or refusal)."""
    code, env = ctx.studio("release", "midigenesis_ws", ["critique", "check"] + args + ["--json"])
    if code is None or env is None:
        ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
        return None
    if code != 0 or not env.get("ok"):
        ctx.exclude(unit, "refused " + ((env.get("error") or {}).get("code") or f"exit {code}"))
        return None
    return env.get("result") or {}


def verdict(res):
    """D1: (flagged, not_checkable, labels) of one checked text."""
    labels = [m.get("label") for m in res.get("matches") or []]
    flagged = any(lab in FLAGGED for lab in labels)
    return flagged, not flagged and all(lab == "not_checkable" for lab in labels), labels


def write(ctx, name, text):
    p = ctx.out_dir / "inputs" / name
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text, encoding="utf-8")
    return p


def arm_counts(rows):
    """rows: [(item, labels)] -> counts over statements, rate over checkable ones, per-item rows."""
    c = {"contradicted": 0, "unsupported": 0, "supported": 0, "not_checkable": 0}
    per_item = []
    for item, labels in rows:
        for lab in labels:
            c[lab] = c.get(lab, 0) + 1
        per_item.append({"item": item, "statements": len(labels),
                         "flagged": sum(1 for lab in labels if lab in FLAGGED)})
    n = sum(c.values())
    checkable = n - c["not_checkable"]
    return dict(c, statements=n, items=len(rows), rate=prop(c["contradicted"] + c["unsupported"], checkable),
                not_checkable_share=prop(c["not_checkable"], n), per_item=per_item)


def stage1(ctx, statements, facts):
    verdicts, tally = [], {"cu": [0, 0], "sup": [0, 0], "nc": [0, 0]}
    for st in statements:
        path = write(ctx, f"{st['id']}.txt", st["text"] + "\n")
        res = check(ctx, st["id"], ["--critique", str(path), "--facts", str(facts), "--facts-song", st["song"]])
        if res is None:
            continue
        flagged, nc, labels = verdict(res)
        verdicts.append({"id": st["id"], "song": st["song"], "class": st["class"], "label": st["label"],
                         "parts": labels, "flagged": flagged, "not_checkable": nc})
        key = {"contradicted": "cu", "unsupported": "cu", "supported": "sup"}.get(st["label"], "nc")
        tally[key][1] += 1
        tally[key][0] += flagged if key != "nc" else nc
    return verdicts, tally


def stored_facts(item, aliases):
    """D3: the item's fact list in the MG-701 per-song shape, and the fact ids left out."""
    facts, left = [], []
    for f in item.get("facts") or []:
        text = f.get("text") or ""
        alias = next((a for a in sorted(aliases, key=len, reverse=True) if text.startswith(a)), None)
        num = re.search(r"-?\d+(?:\.\d+)?", text[len(alias):]) if alias else None
        if not num:
            left.append(f.get("id"))
            continue
        facts.append({"id": f["id"], "kind": "metric", "metric": aliases[alias], "value": float(num.group(0)),
                      "explanation": text, "units": "as stated in the stored fact"})
    return {"facts": facts, "sections": []}, left


def item_text(obj):
    """D3: the critique text of a stored item: its string fields in key order."""
    if isinstance(obj, str):
        return obj
    parts = []
    for k in sorted(obj or {}):
        v = obj[k]
        if isinstance(v, str):
            parts.append(v.strip().rstrip(".") + ".")
        elif isinstance(v, list):
            parts += [x.strip().rstrip(".") + "." for x in v if isinstance(x, str)]
    return " ".join(parts)


def load_stored(ctx):
    """(items with their objects, reason when the stored arm cannot run). Recorded text only through the loader."""
    root = Path(ctx.root)
    try:
        sys.path.insert(0, str(root / STORED_DIR))
        sys.path.insert(0, str(root / "scripts" / "experiments"))
        import corpus as L
        import stored_subset as S
        corp = L.load()
        man = json.loads((root / STORED_DIR / "manifest.json").read_text(encoding="utf-8"))
        return [(it, S.item_object(it, corp)) for it in man["items"]], None
    except Exception as e:  # the recorded corpus is not in every tree (it is in the evidence checkout)
        return None, f"stored critiques unavailable: {type(e).__name__}: {e}"


def stored_arm(ctx, items):
    aliases = json.loads((Path(ctx.root) / FACT_MAP).read_text(encoding="utf-8"))["aliases"]
    rows, split_hits, split_n, left = [], 0, 0, {}
    for it, obj in items:
        facts, out = stored_facts(it, aliases)
        left[it["id"]] = out
        fp = write(ctx, f"stored-{it['index']}-{it['stage']}.facts.json", json.dumps(facts))
        cp = write(ctx, f"stored-{it['index']}-{it['stage']}.txt", item_text(obj) + "\n")
        res = check(ctx, it["id"], ["--critique", str(cp), "--facts", str(fp)])
        if res is None:
            continue
        rows.append((it["id"], [m.get("label") for m in res.get("matches") or []]))
        cited = set(it.get("cited_fact_ids") or [])
        found = {m.get("fact_id") for m in res.get("matches") or []}
        split_n += len(cited)
        split_hits += len(cited & found)
    out = arm_counts(rows)
    out.update(models=sorted({it["label"] for it, _ in items}), facts_left_out=left,
               splitter_recall=prop(split_hits, split_n))
    return out


def mock_arms(ctx, facts_doc, facts_path, songs):
    faithful, planted = [], []
    by_song = {s["song"]: s for s in facts_doc["songs"]}
    for song in songs:
        ms = [f for f in by_song[song]["facts"] if f.get("kind") == "metric" and isinstance(f.get("value"), (int, float))]
        ms = ms[:MOCK_FACTS]
        for name, shift, rows in (("faithful", 0.0, faithful), ("planted", MOCK_SHIFT, planted)):
            text = " ".join(f"The {f['metric']} of {song} is {f['value'] + shift:.3f}." for f in ms)
            p = write(ctx, f"mock-{name}-{song}.txt", text + "\n")
            res = check(ctx, f"mock-{name}|{song}", ["--critique", str(p), "--facts", str(facts_path),
                                                      "--facts-song", song])
            if res is not None:
                rows.append((song, [m.get("label") for m in res.get("matches") or []]))
    return dict(arm_counts(faithful), label="mock"), dict(arm_counts(planted), label="mock")


def critic_arm(ctx, songs):
    """D6: the deterministic critic's findings stated as text and checked against the song."""
    rows, refused = [], []
    for song in songs:
        mgl = str(Path(ctx.root) / SONG_DIR / f"{song}.mgl")
        code, env = ctx.studio("release", "midigenesis_ws", ["critique", "run", "--input", mgl, "--json"])
        if code is None or env is None or code != 0 or not env.get("ok"):
            refused.append(song)
            continue
        report = (env.get("result") or {}).get("report") or {}
        lines = []
        for f in report.get("findings") or []:
            if not isinstance(f.get("value"), (int, float)) or not f.get("metric"):
                continue
            bar, bars = int(f.get("bar") or 1), max(1, int(f.get("bars") or 1))
            where = f"bar {bar}" if bars == 1 else f"bars {bar}-{bar + bars - 1}"
            lines.append(f"{f['metric']} is {f['value']:.3f} in {where}.")
        if not lines:
            continue
        p = write(ctx, f"critic-{song}.txt", " ".join(lines) + "\n")
        res = check(ctx, f"critic|{song}", ["--critique", str(p), "--input", mgl])
        if res is not None:
            rows.append((song, [m.get("label") for m in res.get("matches") or []]))
    if refused and not rows:
        return {"run": False, "reason": f"`critique run` refused the input songs ({len(refused)})"}
    return dict(arm_counts(rows), run=True, label="offline", songs_refused=refused)


def consistency(ctx, songs):
    rows, unchanged, flips, identical = [], 0, 0, 0
    for song in songs:
        args = ["critique", "consistency", "--input", str(Path(ctx.root) / SONG_DIR / f"{song}.mgl"),
                "--seeds", ",".join(map(str, SEEDS)), "--json"]
        code, env = ctx.studio("release", "midigenesis_ws", args)
        if code is None or env is None or code != 0 or not env.get("ok"):
            ctx.exclude(song, "timeout" if code is None else f"consistency exit {code}")
            continue
        r = env.get("result") or {}
        t = r.get("totals") or {}
        same = bool((r.get("repeat_identity") or {}).get("identical"))
        rows.append({"song": song, "pairs": len(r.get("pairs") or []), "unchanged": t.get("unchanged", 0),
                     "flips": t.get("flips", 0), "repeat_identical": same})
        unchanged += t.get("unchanged", 0)
        flips += t.get("flips", 0)
        identical += same
    return {"songs": rows, "totals": {"unchanged": unchanged, "flips": flips, "rate": prop(flips, unchanged)["rate"]},
            "repeat_identical": prop(identical, len(rows)), "seeds": SEEDS,
            "note": "a flip is a property of the typicality design, reported as a count, not a defect"}


def analyze(ctx):
    root = Path(ctx.root)
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    ids = {c.get("id") for c in ((catalog or {}).get("result") or {}).get("commands", [])}
    need = {"critique check", "critique consistency"}
    if not need <= ids:
        return {"outcome": "not_estimable", "reason": f"missing studio commands: {', '.join(sorted(need - ids))}",
                "coverage": [{"unit": "all", "status": "no_commands"}]}
    bad = verify_set(root)
    if bad:
        return {"outcome": "not_estimable", "reason": f"R6-211 set does not verify against its manifest: {bad}",
                "coverage": [{"unit": p, "status": "hash_mismatch"} for p in bad]}
    statements = [json.loads(ln) for ln in (root / SET_DIR / "statements.jsonl").read_text(encoding="utf-8").splitlines()
                  if ln.strip()]
    if LIMIT is not None:
        statements = statements[:LIMIT]
    facts_path = root / SET_DIR / "facts.json"
    verdicts, t = stage1(ctx, statements, facts_path)
    recall, ff, nc = prop(*t["cu"]), prop(*t["sup"]), prop(*t["nc"])
    (ctx.out_dir / "statement-verdicts.json").write_text(json.dumps(verdicts, indent=1, sort_keys=True), encoding="utf-8")
    if not recall["n"] or not ff["n"]:
        return {"outcome": "not_estimable", "reason": "no scored statement in a primary denominator",
                "coverage": [{"unit": "statements", "status": f"{len(verdicts)} checked of {len(statements)}"}]}
    passes = recall["rate"] >= RECALL_BAR and ff["rate"] <= FALSE_FLAG_BAR
    primary = {"metric": "checker recall of contradicted-or-unsupported statements on the frozen R6-211 set "
                         "(validated jointly with the false-flag rate on supported statements)",
               "estimate": recall["rate"], "recall": recall, "false_flag": ff, "false_flag_rate": ff["rate"],
               "not_checkable_class": nc, "thresholds": {"recall_min": RECALL_BAR, "false_flag_max": FALSE_FLAG_BAR},
               "passes": passes, "mde": "not_applicable: a census of a frozen constructed set (no test, no p)"}
    songs = SONGS if LIMIT is None else SONGS[:2]
    if passes:
        facts_doc = json.loads(facts_path.read_text(encoding="utf-8"))
        items, why = load_stored(ctx)
        faithful, planted = mock_arms(ctx, facts_doc, facts_path, songs)
        stage2 = {"described": True,
                  "stored": stored_arm(ctx, items) if items is not None else {"run": False, "reason": why},
                  "mock_faithful": faithful, "mock_planted": planted, "critic": critic_arm(ctx, songs),
                  "basis": "counts and proportions with n; never tested against each other or a threshold"}
    else:
        stage2 = {"described": False, "reason": "stage 1 failed its validation thresholds; stage 2 is not described"}
    res = {"outcome": "support" if passes else "contrary", "primary": primary, "stage2": stage2,
           "consistency": consistency(ctx, songs), "cost_usd": 0.0,
           "coverage": [{"unit": "statements", "status": f"{len(verdicts)} checked of {len(statements)}"}]}
    if not passes:
        res["reason"] = (f"checker validation failed: recall {recall['rate']:.4f} (bar {RECALL_BAR}), false-flag rate "
                         f"{ff['rate']:.4f} (bar {FALSE_FLAG_BAR})")
    return res
