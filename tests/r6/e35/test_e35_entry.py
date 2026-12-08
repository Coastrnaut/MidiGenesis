"""research.r7_equiv_e35 (MG-949): the E35 step list plus `mg_evidence entry analyze --entry E35` against the old
analysis (the oracle export of scripts/experiments at the pre-migration revision, MG_R7_ORACLE), through the shared M8
harness (tests/r6/runner/entry_m8.py).

P: every simulated-studio case of the old test (research.r6_e35: a clean report, an extra-field and a wrong-type false
pass, a crash without an envelope, a timeout, a usage refusal, an audited tool missing on a path, a path disagreement,
an unfuzzed offered cell, a false pass on a path the tool is not offered on) plus an empty census, a failed audit, a
crash with an envelope (exit 1), a counterexample without its optional keys, and a census or fuzz tool without `name`
(the old KeyError: both sides fail the run). S: the bounded entry (PER_TOOL 5, seed 11) through the runner with the
slot's binaries (offline, 0 USD; never registered), compared with `mg_evidence equiv compare` and the call log. R:
MG-909 refusals, a missing required key, override refusals, the result check, the describe census and the source
check. Never the holdout.
"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import entry_m8 as M8  # noqa: E402
import test_e35 as OLD  # noqa: E402  (the old test's simulated studio and planted reports)

CLASSES, cls, tool, report = OLD.CLASSES, OLD.cls, OLD.tool, OLD.report


class Sim(OLD.Sim):
    """The old simulated studio plus a planted audit exit code."""

    def __init__(self, tmp, fuzz, audit=OLD.AUDIT, audit_code=0):
        super().__init__(tmp, fuzz, audit=audit)
        self.audit_code = audit_code

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        code, out = super().studio(config, program, args, request, timeout, env, cwd, label)
        return (self.audit_code, out) if args[:2] == ["toolsafety", "audit"] else (code, out)


def rep_with(change):
    r = report()
    change(r)
    return r


def extra_field(r):
    r["tools"][3]["classes"]["extra_field"] = cls(4, 0, fp=1)
    r["disagreements"] = [{"tool": "song.notes", "path": "mcp", "class": "extra_field", "oracle": False,
                           "accepted": True, "input": {"x": 1}, "shrunk": {"x": 1}}]
    r["outcome"] = "disagreement"


def wrong_type(r):
    r["tools"][1]["classes"]["wrong_type"] = cls(4, 0, fp=2)


def sparse_counterexample(r):  # the optional keys of a counterexample keep their old None default
    r["tools"][1]["classes"]["wrong_type"] = cls(4, 0, fp=1)
    r["disagreements"] = [{"tool": "melody.motif", "class": "wrong_type"}]


def drop_song_notes(r):
    r["tools"] = [t for t in r["tools"] if t["name"] != "song_notes"]


def path_disagreement(r):
    r["tools"][2]["classes"]["boundary"] = cls(4, 4, accepted=3, fr=1)


def unfuzzed_cell(r):
    r["tools"][4]["classes"] = {k: cls(0, 0) for k in CLASSES}


def not_offered_fp(r):
    extra = tool("song_plan", "mcp")
    extra["classes"]["wrong_type"] = cls(4, 0, fp=3)
    r["tools"].append(extra)


def fuzz_tool_without_name(r):
    r["tools"][0].pop("name")


AUDIT_EMPTY = {"ok": True, "result": {"format": "mg.toolsafety.census", "tools": []}}
AUDIT_NAMELESS = json.loads(json.dumps(OLD.AUDIT))
AUDIT_NAMELESS["result"]["tools"][0].pop("name")


def scenarios(_old):
    def mk(code=0, rep="clean", **kw):
        return lambda d, mod: Sim(d, (code, report() if rep == "clean" else rep), **kw)
    return [("clean", mk(), None),
            ("extra-field-false-pass", mk(rep=rep_with(extra_field)), None),
            ("wrong-type-false-pass", mk(rep=rep_with(wrong_type)), None),
            ("sparse-counterexample", mk(rep=rep_with(sparse_counterexample)), None),
            ("crash-no-envelope", mk(code=3221225477, rep=None), None),
            ("crash-exit-1", mk(code=1, rep={"error": "crash"}), None),
            ("timeout", mk(code=None, rep=None), None),
            ("usage-refusal", mk(code=2, rep={"error": "usage"}), None),
            ("tool-missing-on-a-path", mk(rep=rep_with(drop_song_notes)), None),
            ("path-disagreement", mk(rep=rep_with(path_disagreement)), None),
            ("unfuzzed-cell", mk(rep=rep_with(unfuzzed_cell)), None),
            ("false-pass-not-offered", mk(rep=rep_with(not_offered_fp)), None),
            ("empty-census", mk(audit=AUDIT_EMPTY), None),
            ("audit-failed", mk(audit=None, audit_code=3), None),
            ("raise-census-tool-without-name", mk(audit=AUDIT_NAMELESS), None),
            ("raise-fuzz-tool-without-name", mk(rep=rep_with(fuzz_tool_without_name)), None)]


def missing_name(run_dir, lines):
    """The fuzz reply without `name` on its first tool: a required key (old KeyError)."""
    line = next(x for x in lines if x["argv"][2:4] == ["toolsafety", "fuzz"])
    env = json.loads((run_dir / line["path"]).read_bytes())
    env["result"]["tools"][0].pop("name")
    return line["path"], json.dumps(env).encode("utf-8"), "name"


E35 = M8.Entry("E35", OLD, scenarios, files=["per-class.json", "counterexamples.json", "coverage.json"],
               banned=("norm", "interval", "row", "add"), frozen="FUZZ_TIMEOUT",
               bounds=([("PER_TOOL = 200", "PER_TOOL = 5")], {"PER_TOOL": 5}), min_calls=2)

if __name__ == "__main__":
    sys.exit(M8.entry_main(E35, klass="S", missing_key=missing_name))
