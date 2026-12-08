"""E48 critique checker validity, stored-critique support and explanation consistency (MG-804, R6-164): the step list,
run by run_experiment.py. Weight check: no p, no claim family, moves no claim reason.

Round 7 MG-940 moved the analysis to C++ (tools/evidence/entries/e48.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists them in steps.json:
1. the catalog (`--help`); the frozen R6-211 set verified against its manifest (`entry step --step set`);
2. stage 1: one `studio critique check --facts facts.json --facts-song <song>` per statement;
3. only when stage 1 passes (`entry step --step stage1`): the faithful and planted mock commentary, the stored R6-160
   items read through the R6-220 corpus loader (unchanged, here) against the facts they were given, and the
   deterministic critic's findings (`critique run`) stated as text; the text files come from `entry step`;
4. `studio critique consistency` over 5 seeds per song.
Then `mg_evidence entry analyze --entry E48` reads the recorded replies (MG-909), writes statement-verdicts.json and
returns the result. Constants: `mg_evidence entry describe --entry E48`.
"""
import json
import sys
from pathlib import Path

EVIDENCE_ENTRY = "E48"


def write(ctx, name, text):
    p = ctx.out_dir / "inputs" / name
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text, encoding="utf-8")
    return p


def check(ctx, path, args):
    """One `critique check` call; its MG-909 call number."""
    ctx.studio("release", "midigenesis_ws", ["critique", "check", "--critique", str(path)] + args + ["--json"])
    return ctx.calls


def load_stored(ctx, k):
    """The stored items with their objects, or the reason the stored arm cannot run (recorded text only via the loader)."""
    root = Path(ctx.root)
    try:
        sys.path.insert(0, str(root / k["STORED_DIR"]))
        sys.path.insert(0, str(root / "scripts" / "experiments"))
        import corpus as L
        import stored_subset as S
        corp = L.load()
        man = json.loads((root / k["STORED_DIR"] / "manifest.json").read_text(encoding="utf-8"))
        return {"items": [{"item": it, "object": S.item_object(it, corp)} for it in man["items"]], "reason": None}
    except Exception as e:  # the recorded corpus is not in every tree (it is in the evidence checkout)
        return {"items": None, "reason": f"stored critiques unavailable: {type(e).__name__}: {e}"}


def stage2(ctx, k, steps, songs, facts):
    steps["stored"] = load_stored(ctx, k)
    texts = ctx.entry_step(EVIDENCE_ENTRY, "texts", steps)
    steps["mock"] = [{"arm": m["arm"], "song": m["song"],
                      "call": check(ctx, write(ctx, f"mock-{m['arm']}-{m['song']}.txt", m["text"] + "\n"),
                                    ["--facts", str(facts), "--facts-song", m["song"]])} for m in texts["mock"]]
    steps["stored"]["calls"] = []
    for s in texts["stored"]:
        fp = write(ctx, f"{s['name']}.facts.json", s["facts"])
        cp = write(ctx, f"{s['name']}.txt", s["text"] + "\n")
        steps["stored"]["calls"].append({"item": s["item"], "call": check(ctx, cp, ["--facts", str(fp)])})
    steps["critic"] = []
    for song in songs:
        mgl = str(Path(ctx.root) / k["SONG_DIR"] / f"{song}.mgl")
        ctx.studio("release", "midigenesis_ws", ["critique", "run", "--input", mgl, "--json"])
        steps["critic"].append({"song": song, "run_call": ctx.calls, "check_call": None})
        text = ctx.entry_step(EVIDENCE_ENTRY, "critic", steps)["text"]
        if text:
            p = write(ctx, f"critic-{song}.txt", text + "\n")
            steps["critic"][-1]["check_call"] = check(ctx, p, ["--input", mgl])


def analyze(ctx):
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    root = Path(ctx.root)
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    steps = {"root": str(root), "help_call": ctx.calls, "statements": [], "mock": [], "critic": [], "consistency": []}
    ids = {c["id"] for c in ((catalog or {}).get("result") or {}).get("commands", [])}
    if not {"critique check", "critique consistency"} <= ids:
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    s = ctx.entry_step(EVIDENCE_ENTRY, "set", steps)
    if s["problems"]:
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    facts = root / k["SET_DIR"] / "facts.json"
    for st in s["statements"]:
        call = check(ctx, write(ctx, f"{st['id']}.txt", st["text"] + "\n"),
                     ["--facts", str(facts), "--facts-song", st["song"]])
        steps["statements"].append({"id": st["id"], "call": call})
    if ctx.entry_step(EVIDENCE_ENTRY, "stage1", steps)["passes"]:
        stage2(ctx, k, steps, s["songs"], facts)
    for song in s["songs"]:
        ctx.studio("release", "midigenesis_ws", ["critique", "consistency", "--input",
                                                 str(root / k["SONG_DIR"] / f"{song}.mgl"),
                                                 "--seeds", ",".join(map(str, k["SEEDS"])), "--json"])
        steps["consistency"].append({"song": song, "call": ctx.calls})
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
