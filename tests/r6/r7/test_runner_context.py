"""MG-951 research.r7_runner_context: the analysis step's ForwardingContext against run_experiment.py's Context.

A stand-in analysis (planted as E90's analysis.py) records the context's public attribute names and values as a note
before any call, then checks that the routes keep their exception types (ValueError for a program that is not a studio
CLI, RuntimeError for a configuration without binaries). Both runners run it on the same planted dry run, so the note
in deviations.md must be byte-identical (run_entry_check.Case compares every byte under out/). Declared extras of
ForwardingContext (state_file, tool: where it reads the run state and the runner that started it) are left out. A
second stand-in lets the RuntimeError escape: both runners must end not_run `analysis_error: RuntimeError`, exit 7.
One planted failing verdict (an extra attribute name) must be reported. Planted roots and dev binaries only; never
registered inputs, never out/r6-holdout. Prints `r7_runner_context: OK` only when everything held."""
import argparse
import json
import os
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import run_entry_check as E  # noqa: E402

P = E.P
DECLARED_EXTRA = {"state_file", "tool"}
ATTRS = '''import json
from pathlib import Path

DECLARED_EXTRA = %r


def plain(v):
    if isinstance(v, Path):
        return v.as_posix()
    if isinstance(v, (set, frozenset)):
        return sorted(plain(x) for x in v)
    if isinstance(v, dict):
        return {str(k): plain(x) for k, x in v.items()}
    if isinstance(v, (list, tuple)):
        return [plain(x) for x in v]
    if hasattr(v, "__dict__"):  # an object (freeze.Entry): its class and fields, never its repr (a memory address)
        return {"__class__": type(v).__name__, **plain(vars(v))}
    return v if v is None or isinstance(v, (str, int, float, bool)) else repr(v)


def analyze(ctx):
    attrs = {k: plain(v) for k, v in sorted(vars(ctx).items()) if not k.startswith("_") and k not in DECLARED_EXTRA}
    ctx.log("attrs: " + json.dumps(attrs, sort_keys=True))
    for program, cfg in (("midigenesis", "release"), ("midigenesis_studio_core", "no-such-config")):
        try:
            ctx.studio(cfg, program, ["info"])
            ctx.log("no exception")
        except Exception as e:
            ctx.log(f"{type(e).__name__}: {e}")
    return {"outcome": "not_estimable", "reason": "planted context check", "coverage": ["planted"]}
''' % (DECLARED_EXTRA,)
CRASH = '''def analyze(ctx):
    ctx.studio("no-such-config", "midigenesis_studio_core", ["info"])
    return {"outcome": "not_estimable", "reason": "unreachable", "coverage": []}
'''


def attrs_of(tree: dict) -> dict:
    text = tree.get("r6-dry/E-90/deviations.md", b"").decode("utf-8")
    for ln in text.splitlines():
        if ln.startswith("- attrs: "):
            return json.loads(ln[len("- attrs: "):])
    return {}


def name_difference(a: dict, b: dict) -> list:
    return sorted(set(a) ^ set(b))


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--mg-evidence", required=True)
    ap.add_argument("--dev-bin", required=True)
    a = ap.parse_args(argv)
    c = E.Case(a)
    dev = ["--dev-bin", a.dev_bin, "--dry-run", "--clock", E.CLOCK]
    with P.Planted() as pl:
        analysis = pl.root / "scripts/experiments/e90/analysis.py"
        analysis.write_text(ATTRS, encoding="utf-8")
        t_old, t_new, _, _ = c.pair("attributes", pl, ["E90", *dev], want_exit=0)
        old, new = attrs_of(t_old), attrs_of(t_new)
        E.expect(old and {"root", "entry", "out_dir", "songs_dir", "bin_dirs", "seq", "notes"} <= set(old),
                 f"attributes: note missing or incomplete {sorted(old)}")
        E.expect(not name_difference(old, new), f"attributes: names differ {name_difference(old, new)}")
        E.expect(old == new, "attributes: values differ " +
                 str([k for k in sorted(set(old) & set(new)) if old[k] != new[k]]))
        dev_md = t_new.get("r6-dry/E-90/deviations.md", b"").decode("utf-8")
        E.expect("- ValueError: " in dev_md and "- RuntimeError: " in dev_md,
                 f"exception types not preserved: {dev_md[-600:]!r}")
        # planted failing verdict: one extra attribute name must be reported
        E.expect(name_difference(old, dict(new, planted_extra=1)) == ["planted_extra"],
                 "planted extra attribute not reported")
        analysis.write_text(CRASH, encoding="utf-8")
        t_old, t_new, _, _ = c.pair("crash", pl, ["E90", *dev], want_exit=7)
        res = json.loads(t_new.get("r6-dry/E-90/result.json", b"{}") or b"{}")
        E.expect(res.get("outcome") == "not_run" and res.get("reason") == "analysis_error: RuntimeError",
                 f"crash: {res.get('outcome')} {res.get('reason')}")
    if E.FAIL:
        print(f"r7_runner_context: FAILED ({len(E.FAIL)} of {E.COUNT[0]} checks)")
        return 1
    print(f"r7_runner_context: OK ({E.COUNT[0]} checks)")
    return 0


if __name__ == "__main__":
    os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
    sys.exit(main(sys.argv[1:]))
