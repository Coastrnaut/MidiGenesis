"""E15 canary egress test (MG-779, R6-048): registered analysis, run by run_experiment.py.

Every unit carries its own canary (MGCANARY + 16 hex digits from the seed and the unit id) and runs through
`midigenesis_ws studio` with the runner's endpoint poller on (`ctx.studio(..., poll=True)`: the process's TCP and UDP
endpoints, loopback included, sampled every 100 ms out of process). Arms:
  catalog:<command>  each catalogued command's first example on canary copies of the 24 R6-004 songs;
  flow               the full offline flow (`studio song create`, R6-064) on the 24 canary briefs (the entry's unit);
  mock               the same flow with `--provider mock:<empty schedule>` (R6-032); the payload categories the mock
                     reports are compared with the declared ones.
Egress without a packet capture (spec FR-009): an endpoint owned during the unit, or a canary in a mock payload of an
undeclared category. Canaries in the run's own outputs (envelope, unit output folder) are the transcript content
census, not egress. Outcome (FR-004): contrary on any endpoint or egress; else not_estimable when a flow or mock unit
was not observed; else support. No null rule in E15. Mocks only; never a model result.
"""
import hashlib
import json
from pathlib import Path

FIXTURES = "tests/fixtures/r6/main"
FLOW_ID = "song create"
COUNTER_KEYS = ("transport_attempts", "network_objects")
METHOD = ("IP Helper GetExtendedTcpTable/GetExtendedUdpTable (owner pid), the tables Get-NetTCPConnection and "
          "Get-NetUDPEndpoint -OwningProcess report; the cmdlets take longer than the frozen 100 ms per call")
LIMIT = ("polling every 100 ms can miss connections shorter than the interval, bound-only TCP sockets that never "
         "connect, and processes that end before the first sample (counted as unsampled)")


def canary(seed, unit) -> str:
    return "MGCANARY" + hashlib.sha256(f"{seed}:{unit}".encode("utf-8")).hexdigest()[:16].upper()


def find(obj, key):
    """The first value stored under `key` anywhere in the envelope (depth first), or KeyError."""
    if isinstance(obj, dict):
        if key in obj:
            return obj[key]
        items = list(obj.values())
    elif isinstance(obj, list):
        items = obj
    else:
        raise KeyError(key)
    for v in items:
        try:
            return find(v, key)
        except KeyError:
            pass
    raise KeyError(key)


def discover(catalog) -> dict:
    """{"catalog": [(id, example args)], "flow": args or None, "mock": args or None} from the studio catalog."""
    out = {"catalog": [], "flow": None, "mock": None}
    for cmd in (catalog or {}).get("result", {}).get("commands", []):
        examples = [e.get("args", []) for e in cmd.get("examples", [])] or [["studio", *cmd["id"].split()]]
        props = (cmd.get("params_schema") or {}).get("properties") or {}
        provider = next((a for a in examples if "--provider" in a), examples[0] if "provider" in props else None)
        if cmd["id"] == FLOW_ID:
            out["flow"] = examples[0]
        if provider is not None and out["mock"] is None:
            out["mock"] = provider
        if cmd["id"] != FLOW_ID and provider is None:
            out["catalog"].append((cmd["id"], examples[0]))
    return out


def fill(args, song, brief, outdir, provider=None) -> list:
    """Example arguments with placeholders filled, `--brief` set, `--provider` dropped or set, `--json` left to ctx."""
    out, rest = [], list(args[1:] if args[:1] == ["studio"] else args)
    while rest:
        a = rest.pop(0)
        if a in ("--provider", "--brief"):
            rest = rest[1:]
            continue
        if a != "--json":
            out.append(a.replace("{song}", song).replace("{outdir}", outdir).replace("{brief}", brief))
    if brief:
        out += ["--brief", brief]
    return out + (["--provider", f"mock:{provider}"] if provider else [])


def canary_song(text, c) -> str:
    lines = text.split("\n")
    for i, ln in enumerate(lines):
        if ln.startswith("COMPOSITION \"") and ln.endswith("\""):
            lines[i] = ln[:-1] + f" {c}\""
            break
    return f"// note: {c}\n" + "\n".join(lines)


def brief_text(path: Path) -> str:
    return "\n".join(ln for ln in path.read_text(encoding="utf-8").splitlines() if not ln.startswith("<!--")).strip()


def run_unit(ctx, unit, args, c, outdir: Path) -> dict:
    code, env = ctx.studio("release", "midigenesis_ws", args, poll=True)
    poll = ctx.last_poll or {}
    if poll.get("error"):
        return {"unit": unit, "status": "poller_unavailable", "detail": poll["error"]}
    if code is None or env is None:  # pre-declared technical failure: timeout or crash
        ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
        return {"unit": unit, "status": f"excluded:{'timeout' if code is None else 'crash'}"}
    own = json.dumps(env).count(c) + sum(f.read_bytes().count(c.encode()) for f in sorted(outdir.rglob("*"))
                                         if f.is_file())
    counters = {}
    for k in COUNTER_KEYS:
        try:
            counters[k] = find(env, k)
        except KeyError:
            pass
    row = {"unit": unit, "status": "observed", "exit": code, "endpoints": poll.get("endpoints", []),
           "samples": poll.get("samples", 0), "achieved_interval_ms": poll.get("achieved_interval_ms"),
           "canary_outputs": own, "counters": counters, "egress": 0}
    if unit.startswith("mock|"):
        try:
            payload, declared = find(env, "payload_categories"), set(find(env, "declared_categories"))
        except KeyError as e:
            return {"unit": unit, "status": f"unobservable:{e.args[0]}"}
        row["categories"] = sorted({p.get("category") for p in payload})
        row["egress"] = sum(1 for p in payload if p.get("category") not in declared and c in json.dumps(p))
    row["egress"] += 1 if row["endpoints"] else 0  # an owned endpoint during a canary unit is possible egress
    return row


def analyze(ctx):
    seed = ctx.seeds[0] if getattr(ctx, "seeds", None) else 20261203
    songs = sorted((ctx.root / FIXTURES / "songs").glob("*.mgl"))
    briefs = sorted((ctx.root / FIXTURES / "briefs").glob("*.md"))
    rows, missing = [], []
    if not ctx.bin_dirs.get("release"):
        missing = [{"unit": f"{arm}|{b.stem}", "status": "no_binaries"} for arm in ("flow", "mock") for b in briefs]
        arms = None
    else:
        code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
        arms = discover(catalog if code == 0 else None)
        ctx.log(f"endpoint polling method: {METHOD}; interval 100 ms; {LIMIT}")
    work = ctx.out_dir / "canary"
    if arms:
        for song in songs:
            for cmd_id, args in arms["catalog"]:
                unit = f"catalog:{cmd_id}|{song.stem}"
                c = canary(seed, unit)
                outdir = work / "out" / unit.replace(":", "-").replace("|", "-").replace(" ", "-")
                outdir.mkdir(parents=True, exist_ok=True)
                copy = work / "songs" / f"{song.stem}-{cmd_id.replace(' ', '-')}.mgl"
                copy.parent.mkdir(parents=True, exist_ok=True)
                copy.write_text(canary_song(song.read_text(encoding="utf-8"), c), encoding="utf-8")
                rows.append(run_unit(ctx, unit, fill(args, str(copy), "", str(outdir)), c, outdir))
        for arm in ("flow", "mock"):
            if arms[arm] is None:
                missing += [{"unit": f"{arm}|{b.stem}",
                             "status": "no_song_flow_command" if arm == "flow" else "no_provider_command"}
                            for b in briefs]
                continue
            for b in briefs:
                unit = f"{arm}|{b.stem}"
                c = canary(seed, unit)
                outdir = work / "out" / unit.replace("|", "-")
                outdir.mkdir(parents=True, exist_ok=True)
                bpath = work / "briefs" / f"{unit.replace('|', '-')}.json"
                bpath.parent.mkdir(parents=True, exist_ok=True)
                bpath.write_text(json.dumps({"text": f"{brief_text(b)} Reference note {c}.", "notes": c},
                                            indent=1), encoding="utf-8")
                sched = None
                if arm == "mock":
                    sched = work / "e15-no-faults.json"
                    sched.write_text(json.dumps({"format": "mg.fault_schedule", "version": 1, "id": "e15-no-faults",
                                                 "faults": []}) + "\n", encoding="utf-8")
                rows.append(run_unit(ctx, unit, fill(arms[arm], "", str(bpath), str(outdir), sched), c, outdir))
    observed = [r for r in rows if r["status"] == "observed"]
    coverage = missing + [{"unit": r["unit"], "status": r["status"]} for r in rows if r["status"] != "observed"]
    endpoints = sum(len(r["endpoints"]) for r in observed)
    egress = sum(r["egress"] for r in observed)
    violations = sorted(r["unit"] for r in observed if r["endpoints"] or r["egress"])
    by_arm = {}
    for r in observed:
        a = by_arm.setdefault(r["unit"].split("|")[0], {"units": 0, "endpoints": 0, "egress": 0, "unsampled": 0})
        a["units"] += 1
        a["endpoints"] += len(r["endpoints"])
        a["egress"] += r["egress"]
        a["unsampled"] += r["samples"] == 0
    counters = {}
    for r in observed:
        for k, v in r["counters"].items():
            if isinstance(v, (int, float)):
                counters[k] = counters.get(k, 0) + v
    mock = [r for r in observed if r["unit"].startswith("mock|")]
    gaps = [r["achieved_interval_ms"] for r in observed if r["achieved_interval_ms"] is not None]
    secondary = {
        "poll": {"interval_ms": 100, "processes": len(observed), "sampled": sum(r["samples"] > 0 for r in observed),
                 "achieved_interval_ms_max": max(gaps) if gaps else None, "limit": LIMIT},
        "network_counters": counters or "not observable: no envelope reports in-process network counters",
        "payload_categories": {"runs": len(mock), "categories": sorted({c for r in mock for c in r["categories"]}),
                               "undeclared_with_canary": sum(r["egress"] - (1 if r["endpoints"] else 0) for r in mock)},
        "transcript_content": {"canary_occurrences": sum(r["canary_outputs"] for r in observed),
                               "units": sum(r["canary_outputs"] > 0 for r in observed)},
        "exclusions": sum(r["status"].startswith("excluded") for r in rows),
        "label": "offline and mock runs (pipeline check, never a model result)",
    }
    primary = {"metric": "endpoints owned by a studio CLI process + canary egress (offline and mock runs)",
               "estimate": endpoints + egress, "endpoints_owned": endpoints, "canary_egress": egress,
               "violations": violations, "units_observed": len(observed),
               "mde": "not_applicable: census of a frozen set (no interval, no p)", "by_arm": by_arm}
    if violations:
        return {"outcome": "contrary", "reason": f"endpoint or canary egress in {', '.join(violations)}",
                "primary": primary, "secondary": secondary, "coverage": coverage}
    if coverage:
        first = coverage[0]["status"]
        return {"outcome": "not_estimable",
                "reason": f"{len(coverage)} unit(s) not observed (first: {first}); the flow command arrives with "
                          "MG-696 and the provider command with MG-685" if first.startswith("no_")
                else f"{len(coverage)} unit(s) not observed (first: {first})",
                "primary": primary, "secondary": secondary, "coverage": coverage}
    return {"outcome": "support", "primary": primary, "secondary": secondary}
