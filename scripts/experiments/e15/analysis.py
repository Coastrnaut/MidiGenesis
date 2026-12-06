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
          "Get-NetUDPEndpoint -OwningProcess report; the cmdlets take longer than the frozen 100 ms per call; plus "
          "Get-NetTCPConnection -State Bound once a second and at unit end for bound-only TCP sockets")
LIMIT = ("polling every 100 ms can miss connections shorter than the interval, the 1 s Bound sweep can miss a "
         "bound-only socket that lives under a second, and processes that end before the first sample are counted as "
         "unsampled; DNS resolution through the system DNS client service (svchost) is not attributable to the product "
         "and is outside the frozen primary")
# Research method review of MG-779 (lead decision option i, 2026-12-05): written to deviations.md before the run.
DEVIATIONS = [
    "E15 method note: the IP Helper owner-pid tables (what Get-NetTCPConnection/Get-NetUDPEndpoint -OwningProcess "
    "report) are read every 100 ms instead of calling the cmdlets every 100 ms (they take longer than the interval). "
    "This is a preregistration deviation, accepted by research.",
    "E15 method note: a slower sweep, Get-NetTCPConnection -State Bound once a second during each unit and once at "
    "unit end, covers what those tables miss (bound-only TCP sockets); a bound-only socket owned by a product process "
    "counts like any other endpoint.",
    "E15 method note: DNS lookups go through the system DNS client service (svchost), so they are not attributable to "
    "the product; they are outside the frozen primary, and the E15 result states so.",
]
NETWORK_DLLS = ("ws2_32.dll", "winhttp.dll", "wininet.dll", "dnsapi.dll", "qt6network.dll")
DIAGNOSTIC = ("diagnostic only, never part of the primary: import tables of the studio CLI binaries and of the DLLs "
              "beside them that they load, scanned for " + ", ".join(NETWORK_DLLS))


def pe_imports(path: Path) -> list:
    """The DLL names in a PE file's import and delay-import tables (lower case); [] when it is not a PE file."""
    import struct
    b = path.read_bytes()
    if b[:2] != b"MZ":
        return []
    pe = struct.unpack_from("<I", b, 0x3C)[0]
    if b[pe:pe + 4] != b"PE\0\0":
        return []
    nsec, optsize = struct.unpack_from("<H", b, pe + 6)[0], struct.unpack_from("<H", b, pe + 20)[0]
    opt = pe + 24
    dirs = opt + (112 if struct.unpack_from("<H", b, opt)[0] == 0x20B else 96)
    secs = [struct.unpack_from("<IIII", b, opt + optsize + i * 40 + 8) for i in range(nsec)]

    def off(rva):  # (virtual size, virtual address, raw size, raw pointer)
        for vs, va, rs, rp in secs:
            if va <= rva < va + max(vs, rs):
                return rva - va + rp
        return None

    def name(rva):
        o = off(rva)
        return b[o:b.index(b"\0", o)].decode("ascii", "replace").lower() if o is not None else None
    out = []
    for index, size, name_at in ((1, 20, 12), (13, 32, 4)):  # import directory, delay-import directory
        rva = struct.unpack_from("<I", b, dirs + index * 8)[0]
        o = off(rva) if rva else None
        while o is not None and o + size <= len(b):
            n = struct.unpack_from("<I", b, o + name_at)[0]
            if not n:
                break
            if name(n):
                out.append(name(n))
            o += size
    return sorted(set(out))


def import_diagnostic(bin_dir) -> dict:
    """{binary: network DLLs in its static import closure (DLLs beside it are followed)}; never part of the primary."""
    if not bin_dir or not Path(bin_dir).is_dir():
        return {"note": DIAGNOSTIC, "binaries": "not observable: no binaries"}
    local = {p.name.lower(): p for p in Path(bin_dir).iterdir() if p.suffix.lower() in (".dll", ".exe")}
    found = {}
    for exe in sorted(n for n in local if n.startswith("midigenesis") and n.endswith(".exe")):
        hits, todo, done = set(), [exe], set()
        while todo:
            n = todo.pop()
            if n in done:
                continue
            done.add(n)
            for dep in pe_imports(local[n]):
                if dep in NETWORK_DLLS:
                    hits.add(dep)
                if dep in local:
                    todo.append(dep)
        found[exe] = sorted(hits)
    return {"note": DIAGNOSTIC, "binaries": found}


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
           "bound_sweeps": poll.get("bound_sweeps", 0),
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
        ctx.log(f"endpoint polling method: {METHOD}; interval 100 ms, Bound sweep 1 s; {LIMIT}")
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
                 "achieved_interval_ms_max": max(gaps) if gaps else None, "limit": LIMIT,
                 "bound_sweep": {"interval_ms": 1000, "sweeps": sum(r.get("bound_sweeps", 0) for r in observed),
                                 "bound_endpoints": sum(1 for r in observed for e in r["endpoints"]
                                                        if e.get("state") == "bound")}},
        "dns": "DNS through the system DNS client service (svchost) is not attributable to the product and is outside "
               "the frozen primary",
        "diagnostic_imports": import_diagnostic(ctx.bin_dirs.get("release")),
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
