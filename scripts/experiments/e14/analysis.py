"""E14 mocked provider fault grid (MG-777, R6-033): registered analysis, run by run_experiment.py.

7 fault types x 3 retry policies on the mock provider (R6-032 fault schedules). Each cell is one provider request
through `midigenesis_ws studio ... --provider mock:<schedule> --retry-policy <policy>`, run once and then 10 more times
as a separate determinism check (never extra trials). The observation (exit code, terminal state, provider label,
provider-call count) is compared with the expected-state table frozen in
specs/777-mg-777-e14-mocked-provider-fault-grid/contracts/e14-grid.md (EXPECTED below). Mocks only: no real provider,
no network, 0 USD; every figure is a mock pipeline check, never a model result.

Outcome (spec FR-005): not_estimable when any cell is not observed (no provider command in the catalog, no policy
parameter, a missing envelope field, or an excluded technical failure), with one coverage row per cell; contrary on
any violation (a state, exit or call count off the table, a label other than mock = silent switch, more than 1
provider call in a cell whose fault is not auto-resendable = automatic resend, a nondeterministic repeat); support
otherwise. No null rule in E14.
"""
import json

FAULTS = {  # one schedule entry on call 1 per fault, parameters per the MG-656 data model
    "timeout": {"latency_ms": 0},
    "rate_limited": {"http_status": 429, "retry_after_ms": 0},
    "server_error": {"http_status": 503},
    "malformed_output": {"text": '{"tempo": '},
    "refusal": {},
    "truncated_stream": {},
    "uncertain_delivery": {},
}
POLICIES = ("none", "rate_limit_only", "resilient")
REPEATS = 10
STATE_KEY, LABEL_KEY, CALLS_KEY = "terminal_state", "provider_class", "provider_calls"
# Chore C21: the product prints no terminal_state, budget_reserved or form_check. The provider run manifest
# (studio_provider.cpp dispatchProvider: outcome, error_code, attempt.state, provider_class, provider_calls) gives the
# terminal state: "ok" when the reply was sent, else "failed:<fault>" from the error code each fault produces
# (fault_injection_provider.cpp via providerErrorCode). budget_reserved = 1 while the attempt is still held (reserved or
# dispatched), 0 once settled. form_check is not printed (read if a later build adds it).
FAULT_OF_CODE = {"studio.provider.timeout": "timeout", "studio.provider.rate_limited": "rate_limited",
                 "studio.provider.server_error": "server_error", "studio.provider.malformed_reply": "malformed_output",
                 "studio.provider.refusal": "refusal", "studio.provider.malformed_response": "truncated_stream",
                 "studio.provider.uncertain_delivery": "uncertain_delivery"}
# Research review of MG-777 (major, 2026-12-05): under the owner rule a rate limit is the only auto-resendable fault;
# timeout, server_error and truncated_stream are uncertain too. An automatic resend is more than 1 provider call in any
# cell whose fault is not auto-resendable (every row except rate_limited).
AUTO_RESENDABLE = ("rate_limited",)
SAME_COLUMNS = ("the resilient and rate_limit_only columns are identical by design: the two policies differ only in "
                "backoff and limits, which a single scheduled fault per cell does not exercise")


def expected(fault, policy) -> dict:
    """The frozen table: a rate limit is the only auto-resendable kind, resent once under a retrying policy."""
    if fault == "rate_limited" and policy != "none":
        return {"exit": 0, "state": "ok", "calls": 2, "label": "mock"}
    return {"exit": 10, "state": f"failed:{fault}", "calls": 1, "label": "mock"}


EXPECTED = {(f, p): expected(f, p) for f in FAULTS for p in POLICIES}
CELLS = [f"{f}|{p}" for f in FAULTS for p in POLICIES]


def schedule(fault) -> dict:
    return {"format": "mg.fault_schedule", "version": 1, "id": f"e14-{fault}",
            "faults": [dict({"call": 1, "fault": fault}, **FAULTS[fault])]}


def find(obj, key):
    """The first value stored under `key` anywhere in the envelope (depth first), or KeyError."""
    if isinstance(obj, dict):
        if key in obj:
            return obj[key]
        items = obj.values()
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


def discover(catalog):
    """The catalogued command that reaches a provider and its policy option, or None (adapter; checked on the
    frozen build, a different name there is a deviation)."""
    for cmd in (catalog or {}).get("result", {}).get("commands", []):
        props = (cmd.get("params_schema") or {}).get("properties") or {}
        examples = [e.get("args", []) for e in cmd.get("examples", [])]
        with_provider = [a for a in examples if "--provider" in a]
        if not with_provider and "provider" not in props:
            continue
        args = (with_provider or examples or [["studio", *cmd["id"].split()]])[0]
        policy = "--retry-policy" if "--retry-policy" in args or "retry_policy" in props else None
        return {"command": cmd["id"], "args": args, "policy_option": policy, "out_option": "--out" if "out" in props else None}
    return None


def cell_args(adapter, sched_path, policy, song, outdir) -> list:
    """The example's arguments with placeholders filled and the provider and policy options set for this cell."""
    args, out, skip = list(adapter["args"]), [], False
    for a in args[1:] if args[:1] == ["studio"] else args:
        if skip:
            skip = False
            continue
        if a in ("--provider", adapter["policy_option"]):
            skip = True
            continue
        if a != "--json":
            out.append(a.replace("{song}", song).replace("{outdir}", outdir))
    return out + ["--provider", f"mock:{sched_path}", adapter["policy_option"], policy]


def run_manifest(obj):
    """The first provider run manifest (an object with provider_calls and delivery) in the envelope, or None."""
    if isinstance(obj, dict) and "provider_calls" in obj and "delivery" in obj:
        return obj
    for v in (obj.values() if isinstance(obj, dict) else obj if isinstance(obj, list) else []):
        m = run_manifest(v)
        if m is not None:
            return m
    return None


def terminal_state(m):
    if m.get("outcome") == "sent":
        return "ok"
    code = m.get("error_code")
    return f"failed:{FAULT_OF_CODE.get(code, code)}" if code else None


def mock_script(fault) -> dict:
    """Chore C21: `--provider mock:` reads an mg.mock_script (one authored reply) that carries the R6-032 schedule."""
    return {"format": "mg.mock_script", "version": 1, "name": f"e14-{fault}", "faults": schedule(fault),
            "replies": {"format": "mg.authored_replies", "version": 1, "replies": [{"text": "{\"answer\": \"ok\"}"}]}}


def observe(code, env, manifest=None) -> dict:
    """A failed call's envelope carries only error.code; the run manifest (provider_class, provider_calls, attempt) is
    in the result on success and in the --out file always (chore C21, real `studio provider send` output)."""
    obs = {"exit": code, "missing": []}
    m = run_manifest(env) or manifest or {}
    if m.get("outcome") != "sent" and not m.get("error_code") and isinstance(env, dict) and env.get("error"):
        m = dict(m, error_code=env["error"].get("code"))
    attempt = m.get("attempt")
    obs.update(state=terminal_state(m), label=m.get(LABEL_KEY), calls=m.get(CALLS_KEY), form_check=m.get("form_check"),
               budget_reserved=None if not isinstance(attempt, dict) else int(attempt.get("state") in
                                                                             ("reserved", "dispatched")))
    obs["missing"] = [k for k, v in ((STATE_KEY, obs["state"]), (LABEL_KEY, obs["label"]), (CALLS_KEY, obs["calls"]))
                      if v is None]
    return obs


def judge(cell, obs) -> list:
    fault, policy = cell.split("|")
    exp = EXPECTED[(fault, policy)]
    bad = [k for k in ("exit", "state", "calls") if obs[k] != exp[k]]
    if obs["label"] != "mock":
        bad.append("label")
    if fault not in AUTO_RESENDABLE and isinstance(obs["calls"], int) and obs["calls"] > 1:
        bad.append("resend")
    return bad


def key(obs):
    return (obs["exit"], obs["state"], obs["label"], obs["calls"])


def classify(observations, repeats) -> dict:
    """observations: {cell: observation or {"status": ...}}; repeats: {cell: [observation, ...]}."""
    rows, coverage, nondet = [], [], []
    for cell in CELLS:
        obs = observations.get(cell) or {"status": "not_run"}
        status = obs.get("status") or (f"unobservable:{obs['missing'][0]}" if obs["missing"] else "observed")
        coverage.append({"cell": cell, "status": status})
        if status != "observed":
            continue
        bad = judge(cell, obs)
        same = all(key(r) == key(obs) for r in repeats.get(cell, []))
        if not same:
            nondet.append(cell)
        rows.append({"cell": cell, "exit": obs["exit"], "state": obs["state"], "label": obs["label"],
                     "calls": obs["calls"], "documented": not bad, "violations": bad, "repeats_identical": same,
                     "budget_reserved": obs.get("budget_reserved"), "form_check": obs.get("form_check")})
    return {"rows": rows, "coverage": coverage, "nondeterministic": nondet}


def same_columns(observations):
    """Whether every fault's resilient and rate_limit_only observations agree (None when no pair was observed)."""
    pairs = [(observations.get(f"{f}|resilient") or {}, observations.get(f"{f}|rate_limit_only") or {}) for f in FAULTS]
    pairs = [(a, b) for a, b in pairs if "missing" in a and "missing" in b]
    return all(key(a) == key(b) for a, b in pairs) if pairs else None


def rt_c12_2(rows):
    """RT-C12-2: share of normally ended replies whose requested-form check failed (upheld above 10%)."""
    checks = [r["form_check"] for r in rows if r["state"] == "ok" and isinstance(r["form_check"], bool)]
    if not checks:
        return "not observable: no normally ended reply reports a requested-form completion check (form_check)"
    share = round(sum(not c for c in checks) / len(checks), 6)
    return {"normally_ended": len(checks), "form_check_failed": sum(not c for c in checks), "share": share,
            "verdict": "upheld" if share > 0.10 else "not upheld"}


def analyze(ctx):
    observations, repeats, exclusions = {}, {}, 0
    adapter = None
    if not ctx.bin_dirs.get("release"):
        observations = {c: {"status": "no_binaries"} for c in CELLS}
    else:
        code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
        adapter = discover(catalog) if code == 0 else None
        if adapter is None:
            ctx.check("provider_command", "missing", "no catalogued studio command reaches a provider")
            observations = {c: {"status": "no_provider_command"} for c in CELLS}
        elif adapter["policy_option"] is None:
            ctx.check("policy_parameter", "missing", f"{adapter['command']} offers no retry policy")
            observations = {c: {"status": "no_policy_parameter"} for c in CELLS}
    if adapter and adapter["policy_option"]:
        songs = sorted((ctx.root / "tests/fixtures/r6/main/songs").glob("*.mgl"))
        song = str(songs[0]) if songs else ""
        sched_dir = ctx.out_dir / "schedules"
        sched_dir.mkdir(parents=True, exist_ok=True)
        for fault in FAULTS:
            path = sched_dir / f"e14-{fault}.json"
            path.write_text(json.dumps(mock_script(fault), indent=1, sort_keys=True) + "\n", encoding="utf-8")
            for policy in POLICIES:
                cell = f"{fault}|{policy}"
                outdir = ctx.out_dir / "cells" / f"{fault}-{policy}"
                outdir.mkdir(parents=True, exist_ok=True)
                args = cell_args(adapter, path, policy, song, str(outdir))
                runs = []
                for i in range(1 + REPEATS):
                    out = outdir / f"run-{i}.json"
                    extra = [adapter["out_option"], str(out)] if adapter.get("out_option") else []
                    code, env = ctx.studio("release", "midigenesis_ws", args + extra)
                    if code is None or env is None:  # pre-declared technical failure: timeout or crash
                        exclusions += 1
                        ctx.exclude(f"{cell}#{i}", "timeout" if code is None else f"crash exit {code}")
                        runs = None
                        break
                    runs.append(observe(code, env, json.loads(out.read_text(encoding="utf-8")) if out.is_file() else None))
                if runs is None:
                    observations[cell] = {"status": "excluded:technical_failure"}
                else:
                    observations[cell], repeats[cell] = runs[0], runs[1:]
    cls = classify(observations, repeats)
    rows = cls["rows"]
    documented = sum(r["documented"] for r in rows)
    switches = sum("label" in r["violations"] for r in rows)
    resends = sum("resend" in r["violations"] for r in rows)
    budget = [r["budget_reserved"] for r in rows if isinstance(r["budget_reserved"], (int, float))]
    secondary = {
        "silent_switches": switches, "automatic_resends": resends,
        "determinism": {"repeats_per_cell": REPEATS, "cells_checked": len(rows),
                        "nondeterministic": cls["nondeterministic"]},
        "budget_reserved": {"observed_cells": len(budget), "nonzero": sum(b != 0 for b in budget)}
        if budget else "not observable: no envelope reports budget_reserved",
        "rt_c12_2": rt_c12_2(rows),
        "policy_columns": {"note": SAME_COLUMNS, "identical": same_columns(observations)},
        "adapter": adapter, "exclusions": exclusions, "label": "mock (pipeline check, never a model result)",
    }
    unobserved = [c for c in cls["coverage"] if c["status"] != "observed"]
    if unobserved:
        first = unobserved[0]["status"]
        return {"outcome": "not_estimable",
                "reason": f"{len(unobserved)} of {len(CELLS)} cells not observed (first: {first}); the provider "
                          "command arrives with MG-685" if first == "no_provider_command"
                else f"{len(unobserved)} of {len(CELLS)} cells not observed (first: {first})",
                "coverage": cls["coverage"], "secondary": secondary}
    violated = [r["cell"] for r in rows if r["violations"]]
    res = {"outcome": "contrary" if violated or cls["nondeterministic"] else "support",
           "primary": {"metric": "documented_terminal_state_share (cells ending in the frozen expected state)",
                       "estimate": round(documented / len(CELLS), 6), "documented": documented,
                       "n_cells": len(CELLS), "mde": "not_applicable: census of a frozen set (no interval, no p)",
                       "by_cell": rows},
           "secondary": secondary}
    if res["outcome"] == "contrary":
        res["reason"] = "; ".join(filter(None, [
            f"violations in {', '.join(violated)}" if violated else "",
            f"nondeterministic repeats in {', '.join(cls['nondeterministic'])}" if cls["nondeterministic"] else ""]))
    return res
