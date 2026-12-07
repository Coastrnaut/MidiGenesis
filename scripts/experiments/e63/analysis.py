"""E63 parser-only route on held-out phrasings (MG-817, R6-226): the step list, run by run_experiment.py.

Round 7 MG-936 moved the analysis to C++ (tools/evidence/entries/e63.cpp). This file prepares the prompt sets with the
attributes each text states, runs P-text (`studio lab arm`) and `studio adherence` per prompt and seed and the E57 check
calls in the old order, lists them in steps.json (sealed briefs by id and attributes only) and calls `entry analyze`.
"""
import json
import os
import re
import shutil
import tempfile
from pathlib import Path

import corpus

EVIDENCE_ENTRY = "E63"  # the runner reads deviations and the raw-table reason from `entry describe`
ATTRS = ("key_tonic", "mode", "tempo", "metre")
KEY_VALUE = re.compile(r"([A-G])(#|b|-sharp|-flat)?(?:\s+([A-Za-z]+))?")


def evidence(ctx, command, *args):  # `mg_evidence entry COMMAND --entry E63 ARGS`: its result
    code, env = ctx.evidence(["entry", command, "--entry", EVIDENCE_ENTRY, *args])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry {command} --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]


def brief_attrs(doc, bid):  # a brief_targets.v1 sidecar as an R6-220 attribute row (stated_in_text -> source text)
    out = {"id": bid, "tempo": None, "key_tonic": None, "mode": None, "metre": None}
    src = (lambda f: "text" if f.get("stated_in_text") is True else "hint")  # noqa: E731
    for field, name in (("tempo_bpm", "tempo"), ("metre", "metre")):
        f = doc.get(field)
        if isinstance(f, dict) and f.get("value") is not None:
            out[name] = {"value": f["value"], "source": src(f)}
    k = doc.get("key")
    m = KEY_VALUE.fullmatch(str(k.get("value") or "").strip()) if isinstance(k, dict) else None
    if m:
        shift = {"#": 1, "-sharp": 1, "b": -1, "-flat": -1}.get(m.group(2) or "", 0)
        out["key_tonic"] = {"value": m.group(1) + {1: "#", -1: "b", 0: ""}[shift],
                            "pc": (corpus.PITCH_CLASS[m.group(1)] + shift) % 12, "source": src(k)}
        if m.group(3) and m.group(3).lower() in corpus.MODES:
            out["mode"] = {"value": m.group(3).lower(), "source": src(k)}
    return out


def text_attrs(a):  # only the attributes the text states; a mode without its tonic is dropped
    out = {k: a[k] for k in ATTRS if a.get(k) and a[k].get("source") == "text"}
    if "mode" in out and "key_tonic" not in out:
        out.pop("mode")
    return out


def units_from(root, prompts_rel, sidecar_rel, set_name, source):
    attrs = {a["id"]: a for a in json.loads((root / sidecar_rel).read_text(encoding="utf-8"))["prompts"]}
    return [{"set": set_name, "source": source, "id": p["id"], "text": p["text"], "attrs": text_attrs(attrs.get(p["id"]) or {}),
             "full": attrs.get(p["id"])} for p in json.loads((root / prompts_rel).read_text(encoding="utf-8"))["prompts"]]


def sealed_units(ctx, holdout):  # (units, problem): the given folder's briefs, or the verified holdout's
    skip, folder = set(), Path(holdout) if holdout is not None else ctx.root / corpus.HOLDOUT_DIR
    if holdout is None:
        try:
            doc = corpus.holdout_verify(ctx.root)
        except corpus.HoldoutExit as e:
            return [], f"holdout not verified: {e}"
        if doc.get("outcome") != "verified":
            return [], f"holdout not verified: {doc.get('outcome')}"
        record = json.loads((ctx.root / corpus.UNSEAL_RECORD).read_text(encoding="utf-8"))
        skip = {x.get("file") for x in record.get("excluded") or []}
    out = []
    for b in sorted((folder / "briefs").glob("*.md")):
        side = folder / "sidecars" / f"{b.stem}.targets.json"
        if f"briefs/{b.name}" not in skip and f"sidecars/{side.name}" not in skip:
            doc = json.loads(side.read_text(encoding="utf-8")) if side.is_file() else {}
            out.append({"set": "heldout", "source": "sealed", "id": b.stem, "text": b.read_text(encoding="utf-8").strip(),
                        "attrs": text_attrs(brief_attrs(doc, b.stem))})
    return out, None


def e57_recorded(ctx, k):  # E57's recorded seed-2026 P-text key count (of record only), or None
    try:
        doc = json.loads((ctx.root / k["E57_RESULT"]).read_text(encoding="utf-8"))
        rows = ((doc.get("secondary") or {}).get("x8") or []) if doc.get("of_record") is True else []
        return next((x.get("observed") for x in rows if x.get("statement") == k["E57_STATEMENT"]), None)
    except (OSError, ValueError, AttributeError, TypeError):
        return None


def realise(ctx, u, seed, smf, neutral):  # P-text, then adherence when it realised (exit 0)
    code, _ = ctx.studio("release", "midigenesis_ws", ["lab", "arm", "--arm", "P-text", "--prompt", u["text"], "--prompt-id",
                                                      u["id"], "--seed", str(seed), "--out", str(smf), "--overwrite"])
    n = ctx.calls
    adh = ctx.studio("release", "midigenesis_ws", ["adherence", "--plan", str(neutral), "--score", str(smf)]) if code == 0 else 0
    return {"seed": seed, "arm_call": n, "adherence": ctx.calls if adh else None}


def analyze(ctx, holdout=None):
    k = {name: c["value"] for name, c in evidence(ctx, "describe")["constants"].items()}
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY,
             "context": {"root": os.path.relpath(ctx.root, ctx.out_dir), "fallback_active": ctx.fallback_active}}
    problem = None if corpus.holdout_hash_ok(ctx.root) else \
        "committed held-out prompts: holdout.json hash differs from the preregistration"
    sealed, problem = sealed_units(ctx, holdout) if problem is None else ([], problem)
    if problem:
        ctx.check("heldout_sources", "missing", problem)
        return entry_analyze(ctx, dict(steps, problem=problem))
    cut = (lambda u: u[:k["MAX_PROMPTS"]]) if k["MAX_PROMPTS"] else (lambda u: u)  # noqa: E731
    held = cut(units_from(ctx.root, corpus.HOLDOUT_PROMPTS, corpus.HOLDOUT_SIDECAR, "heldout", "committed")) + cut(sealed)
    tune = cut(units_from(ctx.root, corpus.TUNING_PROMPTS, corpus.TUNING_SIDECAR, "tuning", "tuning"))
    ctx.check("heldout_sources", "ok", f"{len(held)} held-out and {len(tune)} tuning prompts")
    units, check, tmp = [], None, Path(tempfile.mkdtemp(prefix="e63-"))
    try:
        neutral = tmp / "neutral.mgl"
        neutral.write_text(k["NEUTRAL"], encoding="utf-8")
        for u in held + tune:
            seeds = [realise(ctx, u, s, tmp / f"{len(units):03d}-{s}.mid", neutral) for s in k["SEEDS"]] if u["attrs"] else []
            units.append({f: u[f] for f in ("set", "source", "id", "attrs")} | {"seeds": seeds})
        recorded = e57_recorded(ctx, k)
        if k["E57_CHECK"] and isinstance(recorded, int):
            check = [dict(realise(ctx, u, k["CHECK_SEED"], tmp / f"check-{i:03d}.mid", neutral), id=u["id"],
                          attrs=u["attrs"], full=u["full"]) for i, u in enumerate(tune)]
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return entry_analyze(ctx, dict(steps, units=units, e57={"recorded": recorded, "rows": check}))


def entry_analyze(ctx, steps):
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")
    return evidence(ctx, "analyze", "--run", str(ctx.out_dir), "--mode", ctx.mode)["result"]
