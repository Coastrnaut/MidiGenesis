"""Paper experiment X8 (RP-164): recorded MG-286 LLM-written MGL plans replayed offline on the pinned build.

Analysis plan: x8-plan.md (committed before this script first ran). 0 USD: this script contains no provider or
network path; it only runs the two pinned CLI binaries' `midigenesis.exe` subcommands on local files.

usage: python -I x8_run.py BINDIR OUTDIR
  BINDIR  directory holding the pinned midigenesis.exe and midigenesis_ws.exe (hash-verified; never rebuilt)
  OUTDIR  raw output directory (gitignored), e.g. out/paper-exp/x8
Writes OUTDIR/attempts.jsonl (every command, full stdout/stderr), rows.jsonl (one per plan file),
proxy_rows.jsonl (parser-only proxy cells), cells.jsonl (all recorded cells used), manifest.json.
Earlier jsonl files in OUTDIR are renamed to <name>.<utc>.jsonl, never deleted; every compiled song is also kept in
out/experiments/paper-x8/<run-utc>/songs/ (RP-185, docs/lab/keep_songs.py).
"""
import json
import os
import re
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))  # docs/lab: keep_songs
from common import canonical_events, load_project, sha256, summary  # noqa: E402
from keep_songs import Songs, command_of, set_aside  # noqa: E402

PINNED = {"midigenesis.exe": "d5590d71cc7a0a892859617780ce7884d2b655ed5f3c4d27b0dcfc7dbe5f67b7",
          "midigenesis_ws.exe": "69333a7542cf4e28f24ae5fbb7b989f1f5e6beee280eb569f89e361be0e83371"}
EVID = "C:/GIT/MidiGenesis/.autonomy/evidence/MG-286"
RUNS = {"claude": f"{EVID}/real-claude-20261201T2103Z", "qwen": f"{EVID}/real-qwen-ctx66048-20261202T0220Z"}
REPORT = f"{EVID}/real-comparative-report-20261202.json"
HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
PROMPTS = os.path.join(REPO, "docs", "lab", "engineering", "protocol", "prompts", "tuning.json")
LLM_ARMS = ("claude-direct-mgl", "claude-tools", "local-llm", "local-llm-tools")

STATE = {"first": None, "n": 0, "nonzero": 0}


def run(cmd, log):
    """Run a command; log argv, rc, wall time and the FULL stdout/stderr (no tails)."""
    t0 = time.time()
    utc = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    STATE["first"] = STATE["first"] or utc
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=600)
        rc, out, err = r.returncode, r.stdout, r.stderr
    except subprocess.TimeoutExpired:
        rc, out, err = "timeout", "", ""
    STATE["n"] += 1
    STATE["nonzero"] += rc != 0
    rec = {"argv": [os.path.basename(cmd[0])] + [a.replace("\\", "/") for a in cmd[1:]], "rc": rc,
           "wall_s": round(time.time() - t0, 3), "utc": utc, "stdout": out, "stderr": err}
    with open(log, "a", encoding="utf-8") as f:
        f.write(json.dumps(rec) + "\n")
    return rec


def compile_plan(exe, plan, seed, base, log):
    rec = run([exe, "mgl", "compile", plan, "--seed", str(seed), "--out", base + ".mid", "--project", base + ".mgproj"], log)
    ok = rec["rc"] == 0 and os.path.exists(base + ".mid") and os.path.exists(base + ".mgproj")
    return ok, rec


def main() -> int:
    bindir, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
    bins = {n: sha256(os.path.join(bindir, n)) for n in PINNED}
    if bins != PINNED:
        print("STOP: pinned binary hash mismatch", bins)
        return 3
    exe = os.path.join(bindir, "midigenesis.exe")
    os.makedirs(out, exist_ok=True)
    for name in ("attempts.jsonl", "rows.jsonl", "proxy_rows.jsonl", "cells.jsonl"):
        set_aside(os.path.join(out, name))  # keep an earlier run's logs (RP-185)
    songs = Songs("paper-x8")
    log = os.path.join(out, "attempts.jsonl")
    inputs = {PROMPTS: sha256(PROMPTS), REPORT: sha256(REPORT)}
    prompts = {p["id"]: p for p in json.load(open(PROMPTS, encoding="utf-8"))["prompts"]}

    cells_out = open(os.path.join(out, "cells.jsonl"), "w", encoding="utf-8")
    rows_out = open(os.path.join(out, "rows.jsonl"), "w", encoding="utf-8")
    pairs_needed = set()
    for provider, rdir in RUNS.items():
        cpath = os.path.join(rdir, "cells.jsonl")
        inputs[cpath] = sha256(cpath)
        for line in open(cpath, encoding="utf-8"):
            c = json.loads(line)
            keep = {k: c.get(k) for k in ("arm", "prompt", "seed", "status", "mgl_sha256", "midi_sha256", "model", "error")}
            keep["provider"] = provider
            cells_out.write(json.dumps(keep) + "\n")
            if c["arm"] not in LLM_ARMS:
                continue  # A4: refinement not exposed by the CLI (not_estimable)
            pairs_needed.add((c["prompt"], c["seed"]))
            plan = os.path.join(rdir, "mgl", f"{c['arm']}_{c['prompt']}_{c['seed']}.mgl")
            if not os.path.exists(plan):
                continue
            inputs[plan] = sha256(plan)
            cid = f"{provider}_{c['arm']}_{c['prompt']}_{c['seed']}"
            row = {"id": cid, "provider": provider, "arm": c["arm"], "prompt": c["prompt"], "seed": c["seed"],
                   "plan_sha256_ok": inputs[plan] == c.get("mgl_sha256"), "recorded_midi_sha256": c.get("midi_sha256")}
            v = run([exe, "mgl", "validate", plan], log)
            row["validate_rc"] = v["rc"]
            d = os.path.join(out, "plans")
            os.makedirs(d, exist_ok=True)
            a_ok, a = compile_plan(exe, plan, c["seed"], os.path.join(d, cid + "_a"), log)
            row["compile_rc"] = a["rc"]
            arm, model = f"{provider}-{c['arm']}", c.get("model") or provider
            if a_ok:
                songs.keep(os.path.join(d, cid + "_a.mid"), arm, f"{c['prompt']}_a", c["seed"], model,
                           command_of(a["argv"]), [plan, os.path.join(d, cid + "_a.mgproj")])
            row["compile_stdout"] = a["stdout"]
            row["compile_diag_codes"] = sorted(set(re.findall(r": (?:warning|note|error) ([a-z0-9_.]+):", a["stderr"])))
            row["fallback_lines"] = sum(1 for l in a["stdout"].splitlines() if "fallback" in l.lower())
            if a_ok:
                pa = load_project(os.path.join(d, cid + "_a.mgproj"))
                row["summary"] = summary(pa)
                row["midi_sha256_a"] = sha256(os.path.join(d, cid + "_a.mid"))
                b_ok, b = compile_plan(exe, plan, c["seed"], os.path.join(d, cid + "_b"), log)
                row["second_ok"] = b_ok
                if b_ok:
                    songs.keep(os.path.join(d, cid + "_b.mid"), arm, f"{c['prompt']}_b", c["seed"], model,
                               command_of(b["argv"]), [plan, os.path.join(d, cid + "_b.mgproj")])
                    row["midi_sha256_b"] = sha256(os.path.join(d, cid + "_b.mid"))
                    row["identical_bytes"] = row["midi_sha256_a"] == row["midi_sha256_b"]
                    row["identical_events"] = canonical_events(pa) == canonical_events(load_project(os.path.join(d, cid + "_b.mgproj")))
                rt = os.path.join(d, cid + "_rt")
                r1 = run([exe, "mgl", "decompile", os.path.join(d, cid + "_a.mgproj"), "--out", rt + ".mgl"], log)
                # Counts mentions of the code; on builds from main f75e3cb3 (MG-665) it reports notes moved to overflow
                # lanes, not dropped (x8_analyze.py splits dropped from moved).
                row["rt_overlap_warnings_text"] = (r1["stdout"] + r1["stderr"]).count("mgl.decompile.overlap")
                row["rt_decompile_rc"] = r1["rc"]
                if r1["rc"] == 0:
                    r2 = run([exe, "mgl", "compile", rt + ".mgl", "--seed", str(c["seed"]), "--out", rt + ".mid",
                              "--project", rt + ".mgproj"], log)
                    row["rt_compile_rc"] = r2["rc"]
                    if r2["rc"] == 0:
                        songs.keep(rt + ".mid", arm, f"{c['prompt']}_rt", c["seed"], model, command_of(r2["argv"]),
                                   [rt + ".mgl", rt + ".mgproj"])
                        from collections import Counter
                        ea, eb = canonical_events(pa), canonical_events(load_project(rt + ".mgproj"))
                        ca, cb = Counter(ea), Counter(eb)
                        row["rt_identical"] = ea == eb
                        row["rt_events"], row["rt_events_rt"] = len(ea), len(eb)
                        row["rt_preserved_fraction"] = sum((ca & cb).values()) / len(ea) if ea else 1.0
                        row["rt_added"] = sum((cb - ca).values())
            rows_out.write(json.dumps(row) + "\n")
            rows_out.flush()
    cells_out.close()
    rows_out.close()

    # Parser-only proxies on every (prompt, seed) that has an LLM cell.
    presets = set()
    pr = run([exe, "presets"], log)
    for l in pr["stdout"].splitlines():
        parts = l.split("\t")
        if len(parts) >= 5:
            presets.add(parts[0])
    pout = open(os.path.join(out, "proxy_rows.jsonl"), "w", encoding="utf-8")
    d = os.path.join(out, "proxy")
    os.makedirs(d, exist_ok=True)
    for prompt, seed in sorted(pairs_needed):
        p = prompts[prompt]
        hint = p["hints"]
        arms = {"P-text": ["--prompt", p["text"], "--seed", str(seed)],
                "P-hint": ["--prompt", p["text"], "--tempo", str(hint["tempo"]), "--seed", str(seed)]
                + (["--preset", hint["genre"]] if hint["genre"] in presets else [])}
        for arm, args in arms.items():
            base = os.path.join(d, f"{arm}_{prompt}_{seed}")
            rec = run([exe, "generate", *args, "--out", base + ".mid", "--project", base + ".mgproj"], log)
            row = {"arm": arm, "prompt": prompt, "seed": seed, "rc": rec["rc"], "argv_tail": args,
                   "preset_lines": [l for l in rec["stdout"].splitlines() if l.startswith("prompt preset")]}
            if rec["rc"] == 0 and os.path.exists(base + ".mgproj"):
                pj = load_project(base + ".mgproj")
                row["summary"] = summary(pj)
                req = json.loads(pj.get("metadata", {}).get("request", "{}") or "{}")
                row["request_preset"] = req.get("preset")
                row["mid_sha256"] = sha256(base + ".mid")
                songs.keep(base + ".mid", arm, prompt, seed, command=command_of(rec["argv"]), sources=[base + ".mgproj"])
            pout.write(json.dumps(row) + "\n")
    pout.close()

    scripts = {n: sha256(os.path.join(HERE, n)) for n in ("x8_run.py", "common.py", "x8-plan.md")}
    json.dump({"binaries": bins, "scripts": scripts, "inputs": {k.replace("\\", "/"): v for k, v in sorted(inputs.items())},
               "first_command_utc": STATE["first"], "last_command_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
               "commands": STATE["n"], "nonzero_exit_commands": STATE["nonzero"], "presets": len(presets)},
              open(os.path.join(out, "manifest.json"), "w", encoding="utf-8"), indent=1)
    print(f"done: {STATE['n']} commands, {STATE['nonzero']} nonzero exits")
    return 0


if __name__ == "__main__":
    sys.exit(main())
