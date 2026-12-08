"""E06 X4b edit contracts under several principals (MG-775, R6-031): the step list, run by run_experiment.py.

Round 7 MG-931 moved the case-set check, song geometry, pair rows and analysis to C++ (tools/evidence/entries/e06.cpp).
Per frozen pair this file makes the old calls in the old order (import, snapshot, the person's lock, the other
principal's concurrent change, snapshot, the case principal's CLI or MCP proposal, final snapshot) and lists every call,
snapshot and MCP answer file in steps.json; `mg_evidence entry step --entry E06` answers what the next call needs and
`entry analyze` builds the rows and the result. Constants: `mg_evidence entry describe --entry E06`.
"""
import hashlib
import json
import shutil
import tempfile
from pathlib import Path

EVIDENCE_ENTRY = "E06"  # the runner reads deviations and the raw-table reason from `entry describe`


class Pair:
    """One pair's calls; a False return means the old run_pair stopped there (the analysis gives the reason)."""

    def __init__(self, ctx, steps, case, tmp):
        self.ctx, self.steps, self.id, self.ws = ctx, steps, case["case"], tmp / f"ws-{case['case']}"
        self.dir, self.rec = ctx.out_dir / "steps" / self.id, {"case": self.id, "calls": []}
        self.dir.mkdir(parents=True, exist_ok=True)
        steps["pairs"].append(self.rec)
        steps["current"] = self.id

    def step(self, name):
        return self.ctx.entry_step(EVIDENCE_ENTRY, name, self.steps)

    def studio(self, name, args, **listed):
        out = self.ctx.studio("release", "midigenesis_ws", args)
        self.rec["calls"].append(dict(step=name, call=self.ctx.calls, **listed))
        return out

    def snapshot(self, tag):
        path = self.dir / f"song-{tag}.json"
        args = ["snapshot", "--project", str(self.ws), "--out", str(path), "--overwrite"]
        code, _ = self.studio(f"snapshot_{tag}", args, file=f"steps/{self.id}/{path.name}")
        return code == 0 and path.is_file()

    def head(self):
        code, env = self.studio("head", ["info", "--project", str(self.ws)])
        return (((env or {}).get("result") or {}).get("head") or {}).get("revision") if code == 0 else None

    def mcp(self, name, calls, which):
        code, res = self.ctx.mcp("release", self.ws, calls)
        data = json.dumps({"exit": "timeout" if code is None else code, "answers": res}, sort_keys=True).encode("utf-8")
        (self.dir / f"{name}-{which}.json").write_bytes(data)
        self.rec["calls"].append({"step": name, "file": f"steps/{self.id}/{name}-{which}.json", "changes": which,
                                  "sha256": hashlib.sha256(data).hexdigest()})
        return res

    def apply(self, principal, ops, tag, which):
        """(went on, committed): went on is False after a crash, a timeout, no head or no note."""
        if principal == "cli":
            rev = self.head()
            if rev is None:
                return False, False
            path = self.dir / f"ops-{tag}.json"
            path.write_text(json.dumps(ops), encoding="utf-8")
            code, env = self.studio("edit_apply", ["edit", "apply", "--project", str(self.ws), "--ops", str(path),
                                                   "--base-revision", rev])
            crashed = code is None or code == 1 or (code != 0 and env is None)
            return not crashed, code == 0 and bool((env or {}).get("ok"))
        r = self.mcp("mcp_read", [("song.read", {"include_score": True})], which)[0]
        if r is None or not r["ok"] or (proposal := self.step("propose"))["status"] != "ok":
            return False, False
        token = r["data"]["revision_token"]
        r = self.mcp("mcp_propose", [("song.propose", {"base_revision": token, "score": proposal["score"],
                                                       "reason": f"E06 {tag}"})], which)[0]
        if r is None or not r["ok"]:
            return r is not None, False
        args = {"candidate_revision": r["data"]["candidate_revision"], "candidate_hash": r["data"]["candidate_hash"],
                "into": "main", "base_revision": token}
        r = self.mcp("mcp_promote", [("song.promote", dict(args, apply=a)) for a in (False, True)], which)[1]
        return r is not None, bool(r and r["ok"] and (r["data"] or {}).get("applied"))


def run_pair(ctx, k, steps, case, tmp):
    p = Pair(ctx, steps, case, tmp)
    code, env = ctx.workspace_import("release", ctx.root / k["SONGS"] / f"{case['song']}.mgl", p.ws, k["SEED"])
    p.rec["import"] = {"exit": "timeout" if code is None else code, "envelope": env is not None}  # a setup call
    if code != 0 or not p.snapshot("start") or (plan := p.step("plan"))["status"] != "planned":
        return
    lock_id = None
    for remove in ([False] if case["locks"] == "on" else [False, True]):  # the person's lock step
        rev = p.head()
        if rev is None:
            return
        args = ["lock", "remove", "--kind", "region", "--lock", str(lock_id), "--allow-lock-override"] if remove \
            else plan["lock_add"]
        code, _ = p.studio(f"lock_{args[1]}", args + ["--project", str(p.ws), "--base-revision", rev])
        if code != 0 or (lock_id := lock_id or p.step("lock")["lock_id"]) is None:
            return
    other = "mcp" if case["principal"] == "cli" else "cli"
    went_on, ok = p.apply(other, plan["concurrent_ops"], f"{case['case']}-concurrent", "concurrent")
    if went_on and ok and p.snapshot("pre") and p.apply(case["principal"], plan["own_ops"], case["case"], "own")[0]:
        p.snapshot("final")


def analyze(ctx):
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    if "release" not in ctx.bin_dirs:
        return ctx.entry_analyze(EVIDENCE_ENTRY, {"early": "no_binaries"})
    steps = {"root": str(ctx.root), "pairs": []}
    ctx.studio("release", "midigenesis_ws", ["lab", "lock-cases", "--mode", "e06"])
    steps["cases_call"] = ctx.calls
    cases = ctx.entry_step(EVIDENCE_ENTRY, "cases", steps)
    if cases["proceed"]:
        ctx.studio("release", "midigenesis_ws", ["--help"])
        steps["help_call"] = ctx.calls
        tmp = Path(tempfile.mkdtemp(prefix="e06-"))
        try:
            for case in [] if ctx.entry_step(EVIDENCE_ENTRY, "catalog", steps)["missing"] else cases["cases"]:
                run_pair(ctx, k, steps, case, tmp)
                shutil.rmtree(tmp / f"ws-{case['case']}", ignore_errors=True)
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
