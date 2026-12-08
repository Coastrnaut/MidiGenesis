"""E42 brief-paraphrase robustness of the offline parser (MG-799, R6-144): the step list, run by run_experiment.py.

Round 7 MG-941 moved the analysis to C++ (tools/evidence/entries/e42.cpp). This file only makes the studio calls of
the registered analysis, in the old order, writes the files they read and lists them in steps.json:
1. `entry step --step set`: the MG-713 paraphrase set checked against its manifest; on a change no call is made;
2. the neutral probe brief, then per R6-004 brief its original and each of its 10 paraphrases through the offline
   prose parser (`studio song create --brief FILE --until generate --plan-out FILE`, a prose-only brief); a paraphrase
   is skipped when its original was excluded (timeout or no envelope);
3. when at least one pair was observed, the mock provider once on main-01 (import, consent, budget, then the original
   and first paraphrase of the first brief with an authored reply equal to the offline plan): a labelled pipeline
   check, never analysed.
Then `mg_evidence entry analyze --entry E42` reads the recorded replies and plans and returns the result: explicit-field
agreement against the frozen 0.90 threshold with a brief-cluster bootstrap interval (no p, no claim family), per-field,
per-class, silent-default and parse-failure rates, pairs.json and agreement.json. Constants and deviations:
`mg_evidence entry describe --entry E42`.
"""
import json

EVIDENCE_ENTRY = "E42"  # the runner reads deviations from `entry describe`


def plan(ctx, k, name, text, extra):
    """One prose-only brief to its generation plan: (call number, exit code, envelope, plan file)."""
    cell = ctx.out_dir / "cells" / name
    cell.mkdir(parents=True, exist_ok=True)
    (cell / "brief.json").write_text(json.dumps({"schema": "mg.composer.brief/1", "prompt": text}), encoding="utf-8")
    code, env = ctx.studio("release", "midigenesis_ws", [
        "song", "create", "--brief", str(cell / "brief.json"), "--until", "generate", "--seed", k["SEED"],
        "--plan-out", str(cell / "plan.mgl"), "--overwrite", *extra])
    return ctx.calls, code, env, cell / "plan.mgl"


def excluded(code, env):
    return code is None or env is None


def observed(code, env, out):
    return code == 0 and env is not None and out.is_file()


def mock(ctx, k, doc, song):
    """The mock pipeline check's calls: setup, then per id the authored reply and the mock call."""
    project = ctx.out_dir / "mock-project"
    code, _ = ctx.workspace_import("release", song, project, int(k["SEED"]))
    m = {"import_exit": code, "consent_call": None, "budget_call": None, "rows": []}
    if code != 0:
        return m
    for key, args in (("consent_call", ["consent", "record", "--project", str(project), "--scope", "mock", "--i-agree"]),
                      ("budget_call", ["budget", "set", "--project", str(project), "--session", "studio",
                                       "--max-requests", "6"])):
        code, _ = ctx.studio("release", "midigenesis_ws", args)
        m[key] = ctx.calls
        if code != 0:
            return m
    first = doc["paraphrases"][0]
    for pid, text in ((doc["brief_id"] + "-orig", doc["original"]), (first["id"], first["text"])):
        call, code, env, reply = plan(ctx, k, f"mock-replies/{pid}", text, ("--input", str(song)))
        row = {"id": pid, "reply_call": call, "call": None}
        if observed(code, env, reply):
            script = {"format": "mg.mock_script", "version": 1, "name": "e42-" + pid, "replies": {
                "format": "mg.authored_replies", "version": 1,
                "replies": [{"text": json.dumps({"mgl": reply.read_text(encoding="utf-8")})}]}}
            path = ctx.out_dir / "mock-scripts" / f"{pid}.mock.json"
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(json.dumps(script, sort_keys=True), encoding="utf-8")
            row["call"] = plan(ctx, k, f"mock/{pid}", text,
                               ("--project", str(project), "--provider", "mock:" + str(path)))[0]
        m["rows"].append(row)
    return m


def analyze(ctx):
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    song = ctx.root / k["SONG"]
    steps = {"root": str(ctx.root), "probe_call": None, "docs": [], "mock": None}
    briefs = ctx.entry_step(EVIDENCE_ENTRY, "set", steps)
    if briefs["problems"]:
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    steps["probe_call"], code, env, out = plan(ctx, k, "probe", briefs["probe_text"], ("--input", str(song)))
    if not observed(code, env, out):
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    seen = False
    for d in briefs["docs"]:
        call, code, env, _ = plan(ctx, k, f"offline/{d['brief_id']}-orig", d["original"], ("--input", str(song)))
        row = {"orig_call": call, "paraphrases": []}
        for p in d["paraphrases"]:
            pcall = None
            if not excluded(code, env):
                pcall, pcode, penv, _ = plan(ctx, k, f"offline/{p['id']}", p["text"], ("--input", str(song)))
                seen = seen or not excluded(pcode, penv)
            row["paraphrases"].append({"call": pcall})
        steps["docs"].append(row)
    if seen:  # the old analysis returned not_estimable before the mock check when no pair was observed
        steps["mock"] = mock(ctx, k, briefs["docs"][0], song)
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
