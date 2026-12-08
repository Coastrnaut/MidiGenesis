"""Round 7 M2 (MG-935..937): the old analysis and the new step list on the same simulated studio.

SimCtx is the runner's Context (scripts/experiments/run_experiment.py) with only the process launch replaced by a
responder (an old test's Sim.studio): every studio call is recorded exactly as a real run records it (the MG-909
listing recorded/index.jsonl and recorded/call-NNNN.json, the attempt line), and `ctx.evidence` runs the real
mg_evidence from the slot's build folder. compare() runs the oracle analysis and the step list on two such contexts and
returns the differences: the result (`overrides` left out of the new one), every run file the old analysis wrote, the
exclusions and checks of the attempt log, and the call log (row O10). Planted and synthetic inputs only.
"""
import json
import types
from pathlib import Path

import run_experiment as RX

SKIP = {"attempts.jsonl", "steps.json", RX.RECORDED_INDEX}


class SimCtx(RX.Context):
    def __init__(self, root, entry_id, responder, dev_bin, mode="dry", seeds=(20261203, 20261204, 20261205),
                 overrides=None, out=None, run_id="r1"):
        root = Path(root)
        out_dir = Path(out) if out else root / "out"
        out_dir.mkdir(parents=True, exist_ok=True)
        songs = root / "out-songs" / entry_id / run_id / "songs"
        songs.mkdir(parents=True, exist_ok=True)
        entry = types.SimpleNamespace(id=entry_id, number=entry_id[1:].zfill(2))
        bins = {"release": Path(dev_bin)} if dev_bin else {}
        super().__init__(root, entry, mode, False, seeds, out_dir, bins, None, songs)
        self.responder = responder
        p = root / "scripts" / "experiments" / f"e{entry.number}" / "test-overrides.json"
        if overrides is not None:
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(json.dumps(overrides), encoding="utf-8")
        elif p.is_file():
            p.unlink()

    def studio(self, config, program, args, request=None, timeout=300, poll=False, env=None, cwd=None, label=None,
               keep=True):
        """The runner's studio() with the responder's (exit, envelope) in place of the process."""
        args = [str(a) for a in args]
        self.calls += 1
        code, envelope = self.responder(config, program, list(args))
        stdout = json.dumps(envelope).encode("utf-8") if envelope is not None else b""
        envelope = json.loads(stdout) if stdout else None
        self._append({"kind": "call", "program": program, "config": config, "args": [self.short(a) for a in args],
                      "exit": code if code is not None else "timeout", "ok": (envelope or {}).get("ok"),
                      "error_code": ((envelope or {}).get("error") or {}).get("code"),
                      "envelope_sha256": RX.sha256(stdout) if stdout else None})
        self._record(program, config, args, code, stdout)
        return code, envelope

    def keep_song(self, *a, **k):  # songs/ is the runner's business; the comparison is about the analysis
        return None

    def attempt_lines(self, kind):
        lines = [json.loads(x) for x in self.attempts.read_text(encoding="utf-8").splitlines() if x.strip()]
        return [{k: v for k, v in x.items() if k != "seq"} for x in lines if x.get("kind") == kind]

    def listing(self):
        p = self.out_dir / RX.RECORDED_INDEX
        return RX.read_listing(p) if p.is_file() else []


def dumps(x):
    return json.dumps(x, sort_keys=True, default=list)


def run_files(out_dir):
    out = {}
    for p in sorted(Path(out_dir).rglob("*")):
        rel = p.relative_to(out_dir).as_posix()
        if p.is_file() and rel not in SKIP and not rel.startswith(("recorded/", "steps/")):
            out[rel] = p.read_bytes()
    return out


def compare(old_ctx, new_ctx, old_result, new_result, extra_calls=None, files=True):
    """The differences of two simulated runs (empty when the new run equals the old one)."""
    diffs = []
    new_result = dict(new_result or {})
    new_result.pop("overrides", None)
    a, b = dumps(json.loads(dumps(old_result))), dumps(json.loads(dumps(new_result)))
    if a != b:
        diffs.append(f"result: old {a[:700]} | new {b[:700]}")
    if files:
        fo, fn = run_files(old_ctx.out_dir), run_files(new_ctx.out_dir)
        for name in sorted(set(fo) | set(fn)):
            if fo.get(name) != fn.get(name):
                diffs.append(f"run file {name}: old {len(fo.get(name) or b'')} bytes, new {len(fn.get(name) or b'')} "
                             f"bytes {(fo.get(name) or b'')[:200]!r} | {(fn.get(name) or b'')[:200]!r}")
    for kind in ("exclusion", "check"):
        if old_ctx.attempt_lines(kind) != new_ctx.attempt_lines(kind):
            diffs.append(f"{kind}s: old {old_ctx.attempt_lines(kind)[:6]} | new {new_ctx.attempt_lines(kind)[:6]}")
    want = old_ctx.listing() if extra_calls is None else extra_calls(old_ctx.listing())
    d = RX.call_log_difference(want, new_ctx.listing())
    if d is not None:
        diffs.append(f"call log: {d}")
    return diffs
