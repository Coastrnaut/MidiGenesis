"""E08 kill-and-recover over real histories (MG-773, R6-026): the step list, run by run_experiment.py.

Round 7 MG-945 moved scripts, kill moments and analysis to C++ (tools/evidence/entries/e08.cpp). This file keeps the
reply-driven loop (steps, the stopped call with the kill moment as timeout, reopen, read-back, head, no resend) and
lists every call and clock reading in steps.json for `mg_evidence entry analyze --entry E08`.
"""
import json
import time

EVIDENCE_ENTRY = "E08"  # the runner reads deviations and the raw-table reason from `entry describe`


def evidence(ctx, args):
    code, env = ctx.evidence(args)
    if code != 0:
        raise RuntimeError(f"mg_evidence {' '.join(args[:2])} --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]


class History:  # the argv state of one history (heads from accepted replies); every call and reading is listed
    def __init__(self, ctx, k, row, folder, clock):
        self.ctx, self.k, self.row, self.p, self.clock = ctx, k, row, str(folder), clock
        self.main, self.draft, self.accepted, row["calls"] = None, None, [], []

    def call(self, role, args, timeout=None, op=None, step=None):
        timeout = self.k["CALL_TIMEOUT"] if timeout is None else timeout
        self.clock.append(time.perf_counter())
        code, env = self.ctx.studio("release", "midigenesis_ws", [*args, "--project", self.p], timeout=timeout)
        self.clock.append(time.perf_counter())
        self.row["calls"].append({"call": self.ctx.calls, "role": role, "op": op, "step": step, "timeout": timeout,
                                  "clock": len(self.clock) - 2})
        return code, env or {}

    def args(self, op, song, i):
        mgl = str(self.ctx.root / self.k["SONGS"] / f"{song if op == 'commit' else self.row['song']}.mgl")
        if op == "commit":
            return ["plan", "apply", "--mgl", mgl, "--replace", "--base-revision", self.main]
        if op == "branch_commit":  # the history's own plan recompiled with another seed (merges cleanly)
            return ["plan", "apply", "--branch", "d1", "--mgl", mgl, "--seed", str(self.row["seed"] + i),
                    "--base-revision", self.draft]
        return ["branch", "merge", "--branch", "main", "--from", "d1", "--accept-semantic",
                "--base-revision", self.main]

    def after(self, op, code, env):
        if code == 0 and env.get("revision"):
            self.call("accept_show", ["revision", "show", "--revision", env["revision"]])
            self.accepted.append(env["revision"])
            setattr(self, "draft" if op == "branch_commit" else "main", env["revision"])

    def start(self):
        code, _ = self.ctx.workspace_import("release", self.ctx.root / self.k["SONGS"] / f"{self.row['song']}.mgl",
                                            self.p, self.row["seed"])
        self.row["import_exit"] = code if code is not None else "timeout"
        if code != 0:
            return False
        code, env = self.call("info", ["info"])
        self.after("commit", code, env)
        return code == 0 and bool(env.get("revision"))

    def recover(self, op):
        self.row["recover_clock"] = len(self.clock)
        self.clock.append(time.perf_counter())
        for _ in range(self.k["RETRIES"]):
            code, _ = self.call("reopen", ["info"])
            if code == 0:
                self.row["reopen_clock"] = len(self.clock)
                self.clock.append(time.perf_counter())
                break
            if code is None or not 0 <= code <= 10:
                return
            time.sleep(self.k["RETRY_WAIT"])
        else:
            return
        for rev in self.accepted:
            self.call("readback", ["revision", "show", "--revision", rev])
        self.call("head", ["revision", "show", "--branch", "d1" if op == "branch_commit" else "main"])


def run(ctx, k, row, folder, clock):
    if not (h := History(ctx, k, row, folder, clock)).start():
        return
    for i, (op, song) in enumerate(row["steps"], 1):
        if op == "branch_commit" and h.draft is None:  # d1 starts at main's head
            if h.call("branch_create", ["branch", "create", "--name", "d1"], step=i)[0] != 0:
                return
            h.draft = h.main
        stop = i == row.get("stop_at")
        code, env = h.call("stop" if stop else "step", h.args(op, song, i), op=op, step=i,
                           timeout=row["moment_s"] if stop else None)
        h.after(op, code, env)  # a timeout or crash is never accepted
        if stop:
            return h.recover(op)
        if "stop_at" in row and (code is None or not 0 <= code <= 10):  # a calibration history runs to the end
            return


def analyze(ctx):
    described = evidence(ctx, ["entry", "describe", "--entry", EVIDENCE_ENTRY])
    k = {name: c["value"] for name, c in described["constants"].items()}
    catalog = ctx.studio("release", "midigenesis_ws", ["--help"])[1] or {}
    ids = {c.get("id") for c in catalog.get("result", {}).get("commands", [])}
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "catalog_call": ctx.calls,
             "has_workspace_import": hasattr(ctx, "workspace_import"), "calibration": [], "histories": [], "clock": [],
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active,
                         "dry_run": ctx.mode != "registered"}}
    missing = [c for c in k["NEEDED"] if c not in ids] + ([] if steps["has_workspace_import"] else ["workspace_import"])
    step = ["entry", "step", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir), "--mode", ctx.mode, "--step"]
    save = lambda: (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True))  # noqa: E731
    if missing:
        ctx.check("catalog", "missing", ", ".join(missing))
    else:
        for phase, name in (("calibration", "calibration"), ("histories", "history")):  # the step reads steps.json
            save()
            steps[phase] = evidence(ctx, step + [f"{name}-scripts"])["result"]["histories"]
            for row in steps[phase]:
                run(ctx, k, row, ctx.out_dir / phase / row["id"], steps["clock"])
    save()
    return evidence(ctx, ["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                          "--mode", ctx.mode])["result"]
