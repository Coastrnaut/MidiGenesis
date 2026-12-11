"""Run one CLI-backend cell: headless `claude -p` driving MidiGenesis over MCP only.

Thin measuring script for the C1 parity check (cli-backend-amendment-v2.md). No product code.
Usage (python -I):
  run_cell.py --bin DIR --brief B01 --cell 1 --run c1 --usage-start 14 --usage-now 14
--bin is the lead's copied binary folder. Writes out/claude-code-arm/<run>/cell-NN/ under the main checkout.
"""
import argparse, csv, platform, hashlib, json, os, subprocess, sys, time
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = Path("C:/GIT/MidiGenesis/out/claude-code-arm")
BRIEFS = HERE.parent / "paper/exp/briefs.json"
TUNING = HERE.parent / "engineering/protocol/prompts/tuning.json"  # P-ids used by the API lines
MODEL = "claude-opus-5-5"
KEY_VARS = ("ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN")
TIME_LIMIT_S = 1800
# Plugins shipped inside Claude Code 2.1.332 (init "path": "builtin"); turned off per run.
BUILTIN_PLUGINS = ("cc-plugin-agents-md@builtin", "cc-plugin-telemetry@builtin", "cc-plugin-privacy@builtin",
                   "cc-plugin-plugin-authoring@builtin")
MAX_TURNS = 40


def sha(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def ws(bin_dir, *args):
    r = subprocess.run([str(bin_dir / "midigenesis_ws.exe"), *args], capture_output=True, text=True, timeout=300)
    return r.returncode, r.stdout, r.stderr


def void_reason(init, allowed_prefix="mcp__midigenesis__"):
    """Return why the cell is void, or '' when init shows only the MidiGenesis setup."""
    extra = [t for t in init.get("tools", []) if not t.startswith(allowed_prefix)]
    if extra:
        return "tools outside MidiGenesis: " + ",".join(extra)
    if init.get("plugins"):
        return "plugins loaded: " + ",".join(p.get("name", "?") for p in init["plugins"])
    servers = [s.get("name") for s in init.get("mcp_servers", [])]
    if servers != ["midigenesis"]:
        return "mcp servers: " + ",".join(map(str, servers))
    if init.get("skills"):
        return "skills loaded: " + ",".join(map(str, init["skills"]))
    if init.get("apiKeySource") not in (None, "none"):
        return "API key source " + str(init["apiKeySource"])
    if init.get("model") and not str(init["model"]).startswith(MODEL):
        return "model " + str(init["model"])
    return ""


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--bin", required=True, type=Path)
    a.add_argument("--brief", required=True)
    a.add_argument("--cell", required=True, type=int)
    a.add_argument("--run", required=True)
    a.add_argument("--usage-start", required=True, type=float)
    a.add_argument("--usage-now", required=True, type=float)
    o = a.parse_args()

    run_dir = OUT / o.run
    cell = run_dir / f"cell-{o.cell:02d}"
    rec = {"run": o.run, "cell": o.cell, "brief": o.brief, "backend": "cli", "model_requested": MODEL,
           "usage_start": o.usage_start, "usage_now": o.usage_now}

    # Stops and pre-flight (no model call).
    if o.usage_now - o.usage_start > 5 or o.usage_now >= 85:
        sys.exit("weekly-usage stop reached; pilot stops")
    if any(os.environ.get(k) for k in KEY_VARS):
        sys.exit("an API key variable is set; cell not started")
    if cell.exists():
        sys.exit(f"{cell} exists; cells are never overwritten")
    if o.brief.startswith("P"):
        brief = {"prose": next(q["text"] for q in json.loads(TUNING.read_text(encoding="utf-8"))["prompts"] if q["id"] == o.brief)}
    else:
        brief = next(b for b in json.loads(BRIEFS.read_text(encoding="utf-8"))["briefs"] if b["brief_id"] == o.brief)
    cell.mkdir(parents=True)
    project = cell / "project"
    rc, out, err = ws(o.bin, "create", str(project), "--title", f"{o.run} {o.brief}", "--json")
    if rc:
        sys.exit(f"workspace create failed rc={rc}: {err}")
    prompt = (HERE / "task-prompt.txt").read_text(encoding="utf-8") + brief["prose"] + "\n"
    mcp = {"mcpServers": {"midigenesis": {"command": str(o.bin / "midigenesis_ws_mcp.exe"),
                                          "args": ["--workspace", str(project), "--grant-propose"]}}}
    (cell / "mcp.json").write_text(json.dumps(mcp, indent=1), encoding="utf-8")
    env = {k: v for k, v in os.environ.items() if k not in KEY_VARS}
    env.update(CLAUDE_CODE_DISABLE_CLAUDE_MDS="1", CLAUDE_CODE_DISABLE_AUTO_MEMORY="1",
               CLAUDE_AGENT_SDK_DISABLE_BUILTIN_AGENTS="1")
    cmd = ["claude", "-p", prompt, "--model", MODEL,
           "--strict-mcp-config", "--mcp-config", str(cell / "mcp.json"),
           "--tools", "", "--allowedTools", "mcp__midigenesis__*",
           "--disallowedTools", "Agent", "Skill",
           "--disable-slash-commands", "--setting-sources", "project,local",
           "--settings", json.dumps({"disableAllHooks": True, "enabledPlugins": {b: False for b in BUILTIN_PLUGINS}}),
           "--permission-mode", "dontAsk", "--no-session-persistence", "--max-turns", str(MAX_TURNS),
           "--max-budget-usd", "3", "--output-format", "stream-json", "--verbose", "--include-hook-events"]
    rec.update(host=platform.node(), isolation_flags=[c for c in cmd[3:] if c != prompt],
               env_flags=["CLAUDE_CODE_DISABLE_CLAUDE_MDS", "CLAUDE_CODE_DISABLE_AUTO_MEMORY", "CLAUDE_AGENT_SDK_DISABLE_BUILTIN_AGENTS"],
               auth="subscription", prompt_sha256=hashlib.sha256(prompt.encode()).hexdigest(),
               cli_version=subprocess.run(["claude", "--version"], capture_output=True, text=True).stdout.strip(),
               bin=str(o.bin), mcp_sha256=sha(o.bin / "midigenesis_ws_mcp.exe"), start=time.strftime("%Y-%m-%d %H:%M:%S"))

    # Run, checking the init event before any model turn is used.
    t0 = time.time()
    p = subprocess.Popen(cmd, cwd=cell, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                         encoding="utf-8", shell=False)
    outcome, result, init = None, {}, {}
    with open(cell / "stream.jsonl", "w", encoding="utf-8") as log:
        for line in p.stdout:
            log.write(line)
            try:
                ev = json.loads(line)
            except ValueError:
                continue
            if ev.get("type") == "system" and ev.get("subtype") == "init":
                init = ev
                why = void_reason(ev)
                if why:
                    p.kill(); outcome = "void"; rec["void_reason"] = why; break
            elif ev.get("type") == "system" and str(ev.get("subtype", "")).startswith("hook"):
                p.kill(); outcome = "void"; rec["void_reason"] = "hook event " + ev["subtype"]; break
            elif ev.get("type") == "result":
                result = ev
            if time.time() - t0 > TIME_LIMIT_S:
                p.kill(); outcome = "limit"; rec["stop"] = "30-minute limit"; break
    p.wait()
    (cell / "stderr.txt").write_text(p.stderr.read() if p.stderr else "", encoding="utf-8")
    rec.update(exit_code=p.returncode, duration_s=round(time.time() - t0, 1),
               init_tools=init.get("tools"), init_model=init.get("model"), init_plugins=init.get("plugins"),
               init_agents=init.get("agents"), init_skills=init.get("skills"), api_key_source=init.get("apiKeySource"),
               served_models=sorted((result.get("modelUsage") or {}).keys()) or "unverified",
               num_turns=result.get("num_turns"), model_usage=result.get("modelUsage"),
               cost_estimate_usd=result.get("total_cost_usd"), permission_denials=result.get("permission_denials"),
               result_subtype=result.get("subtype"), is_error=result.get("is_error"))

    # Outcome: the harness, not the model, validates and exports.
    if outcome is None:
        if result.get("subtype", "").startswith("error_max") or "budget" in str(result.get("subtype", "")):
            outcome = "limit"
        elif result.get("permission_denials"):
            outcome = "tool_refused"
        elif p.returncode != 0 or not result:
            outcome = "cli_error"
    # Proposals land on draft branches (approval stays with the person); the harness takes the newest head.
    rc_i, info, _ = ws(o.bin, "info", str(project), "--json")
    (cell / "info.json").write_text(info, encoding="utf-8")
    try:
        branches = json.loads(info).get("branches", [])
    except ValueError:
        branches = []
    created = json.loads(info).get("latest", {}).get("id") if rc_i == 0 and branches else None
    heads = sorted(branches, key=lambda b: b.get("createdAt", ""))
    head = heads[-1]["head"] if heads else None
    rec.update(branches=[(b.get("name"), b.get("kind"), b.get("head")) for b in branches])
    songs = run_dir / "songs"; songs.mkdir(exist_ok=True)
    mid, mgp = songs / f"cell-{o.cell:02d}.mid", songs / f"cell-{o.cell:02d}.mgproj"
    only_created = len(branches) <= 1 and head == created
    rc_v, rc_e = None, None
    if head and not only_created:
        rc_v, _, _ = ws(o.bin, "validate", str(project), "--json")
        rc_e, _, _ = ws(o.bin, "export", str(project), "--out", str(mid), "--revision", head, "--format", "mid")
        ws(o.bin, "export", str(project), "--out", str(mgp), "--revision", head, "--format", "mgproj")
    rec.update(validate_rc=rc_v, export_rc=rc_e, exported_revision=head if not only_created else None,
               mid_bytes=mid.stat().st_size if mid.exists() else 0)
    if outcome is None:
        if only_created or not head:
            outcome = "no_revision"
        elif rc_e == 0 and rec["mid_bytes"] > 100:
            outcome = "finished"
        else:
            outcome = "invalid"
    rec["outcome"] = outcome
    rec["end"] = time.strftime("%Y-%m-%d %H:%M:%S")
    with open(run_dir / "cells.jsonl", "a", encoding="utf-8") as f:
        f.write(json.dumps(rec) + "\n")
    new = not (run_dir / "index.csv").exists()
    with open(run_dir / "index.csv", "a", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        if new:
            w.writerow(["cell", "brief", "outcome", "mid_sha256", "mgproj_sha256"])
        w.writerow([o.cell, o.brief, outcome, sha(mid) if mid.exists() else "", sha(mgp) if mgp.exists() else ""])
    print(json.dumps({k: rec[k] for k in ("cell", "brief", "outcome", "num_turns", "cost_estimate_usd", "duration_s")}))


if __name__ == "__main__":
    main()
