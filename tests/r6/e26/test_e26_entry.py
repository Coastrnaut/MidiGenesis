"""research.r7_equiv_e26 (MG-948): `mg_evidence entry analyze --entry E26` against the old analysis (the oracle export of
scripts/experiments at the pre-migration revision, MG_R7_ORACLE).

S/P: the planted run folders of the old test (test_e26.plant_run: two entries with result, manifest and a .mid file, a
summary and a run log, bundled with evidence.bundle) are judged twice: by the old judge() with the old control record,
and by the analysis on a run folder whose steps.json names the same arm and control bundles with their sha256. Cases:
three identical arms (support, rate 1.0), one changed content file in B (contrary with entry, stage, offset), the same
with a lineage folder, a stray file in A_repeat, differing not_run lists, an impure and a missed control, a control file
in an arm bundle, a failed arm, a clean-room arm that changed the main checkout and a damaged bundle (never support).
Same result, same census.json bytes, same exclusions. New-only: a bundle whose sha256 changed after it was named
(kept_file.hash_mismatch, the arm counts as unbundled), steps.json without arms (exit 5), describe census and the fixed
override refusal, the source check, the runner's dry run and not_run record old vs new.
--plant-difference: the failing-verdict guard (WILL_FAIL).
"""
import os
import json
import shutil
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "runner"))
sys.path.insert(0, str(HERE))
import entry_m7 as M  # noqa: E402
import entry_plant as EP  # noqa: E402
import evidence  # noqa: E402  (scripts/experiments, put on the path by entry_plant)
import test_e26 as T  # noqa: E402  (the old test's planted run folders)

E26 = "scripts/experiments/e26/analysis.py"
BANNED = ("judge", "compare_pair", "release_problems", "not_run_of", "stage_times", "writers", "classify")


def js(x):
    return json.loads(json.dumps(x, default=str))


def ref(p):
    return {"path": str(p), "sha256": evidence.sha256_file(p)}


def old_control(c1, c2, control):
    """control_check's record from its two bundles (the last three lines of the old function)."""
    diffs = sorted(d["path"] for d in evidence.compare_bundles(c1, c2).get("content_differences", []))
    return {"token_path": control, "differences": diffs, "detected": diffs == [control]}


def new_run(d, arms, control_refs, dry=False):
    """A run folder for the analysis: steps.json naming the arms' bundles and the control bundles."""
    d.mkdir(parents=True)
    steps = {"schema": "mg.entry.steps/1", "run_id": "r7-e26", "entry": "E26",
             "context": {"seeds": [], "fallback_active": False, "dry_run": dry},
             "arms": {n: {"steps": a.get("steps", []), "failed_step": a.get("failed_step"),
                          "bundle": ref(a["bundle"]) if a.get("bundle") else None,
                          **({"main_checkout_unchanged": a["main_checkout_unchanged"]}
                             if "main_checkout_unchanged" in a else {})} for n, a in arms.items()},
             "control": control_refs}
    (d / "steps.json").write_text(json.dumps(steps, indent=1), encoding="utf-8")
    return d


class Cases:
    def __init__(self, c, mod, dev_bin, work, plant):
        self.c, self.mod, self.dev_bin, self.work, self.plant, self.n = c, mod, dev_bin, work, plant, 0

    def arms(self, **kw):
        self.n += 1
        base = self.work / f"case-{self.n}"
        return {"A": T.plant_run(base / "A"), "A_repeat": T.plant_run(base / "A_repeat", **kw.get("A_repeat", {})),
                "B": T.plant_run(base / "B", **kw.get("B", {}))}, base

    def control(self, a, base, impure=False):
        """Control bundles from arm A's run folder through the old control_check; impure: one copy also changes
        E-01/result.json and is bundled again."""
        rec = self.mod.control_check(a["A"]["run"], base / "control")
        c1, c2 = base / "control" / "control-1" / "bundle.zip", base / "control" / "control-2" / "bundle.zip"
        self.c.expect(rec == old_control(c1, c2, self.mod.CONTROL), f"E26: old control record from its bundles {rec}")
        if impure:
            (c2.parent / "E-01" / "result.json").write_text('{"changed": true}', encoding="utf-8")
            evidence.bundle(c2.parent)
            rec = old_control(c1, c2, self.mod.CONTROL)
        return rec, [ref(c1), ref(c2)]

    def same(self, name, a, base, control, refs, first=False):
        """old judge vs new analysis on the same bundles: result, census.json bytes, exclusions."""
        for d in (base / "out-old", base / "new"):
            shutil.rmtree(d, ignore_errors=True)
        try:
            ro, err = js(self.mod.judge(a, control, base / "out-old")), None
        except Exception as e:  # noqa: BLE001  (the old analysis raised on an unreadable bundle: evidence.Fail)
            ro, err = None, e
        code, env = M.analyze_dir(self.dev_bin, "E26", new_run(base / "new", a, refs))
        r = (env or {}).get("result") or {}
        rn = r.get("result")
        if self.plant and first:
            rn = dict(rn or {}, planted_difference=True)
        if err is not None:
            self.c.expect(code != 0 or (rn or {}).get("outcome") != "support",
                          f"E26 S {name}: the old analysis raised ({err}); new never support: {code} {str(env)[:300]}")
            return rn
        diffs = sorted(k for k in set(ro) | set(rn or {}) if ro.get(k) != (rn or {}).get(k))
        self.c.expect(code == 0 and not diffs, f"E26 S {name}: old and new equal ({ro.get('outcome')}): {diffs} "
                                               f"old {json.dumps({k: ro.get(k) for k in diffs})[:600]} "
                                               f"new {json.dumps({k: (rn or {}).get(k) for k in diffs})[:600]}")
        co, cn = base / "out-old" / "census.json", base / "new" / "census.json"
        self.c.expect((co.read_bytes() if co.is_file() else None) == (cn.read_bytes() if cn.is_file() else None),
                      f"E26 S {name}: census.json bytes equal")
        want = [{"unit": f"arm {n}", "reason": f"step {x['failed_step']['name']} exit {x['failed_step']['exit_code']}"}
                for n, x in a.items() if x.get("failed_step")]
        self.c.expect(r.get("exclusions", []) == want, f"E26 S {name}: exclusions {r.get('exclusions')} want {want}")
        return rn

    def run(self):
        a, base = self.arms(B={"host": "h2", "start": "2026-12-06T11:00:00Z"})
        control, refs = self.control(a, base)
        rn = self.same("support", a, base, control, refs, first=True)
        if self.plant:
            return
        self.c.expect((rn or {}).get("outcome") == "support" and rn["primary"]["estimate"] == 1.0,
                      f"E26 pinned: three identical arms -> support, rate 1.0: {(rn or {}).get('reason')}")
        a, base = self.arms(B={"change": b"\x00\x00\x00\x07"})
        self.same("changed_b", a, base, control, refs)
        lin = a["A"]["bundle"].parent / "lineage"
        lin.mkdir()
        (lin / "table-T1.json").write_text(json.dumps({"entity": {"e1": {"path": "E-02/song.mid"}},
                                                       "activity": {"render:T1": {}}}), encoding="utf-8")
        self.same("lineage", a, base, control, refs)
        for name, kw in (("stray_a_repeat", {"A_repeat": {"extra": "stray.txt"}}), ("not_run", {"B": {"not_run": ()}})):
            a, base = self.arms(**kw)
            self.same(name, a, base, control, refs)
        a, base = self.arms()
        impure, irefs = self.control(a, base, impure=True)
        self.same("impure_control", a, base, impure, irefs)
        a, base = self.arms()
        self.same("missed_control", a, base, {"detected": False, "differences": [], "token_path": self.mod.CONTROL},
                  None)
        self.mod.plant_control(a["B"]["run"], "deadbeef")
        evidence.bundle(a["B"]["run"])
        self.same("control_in_arm", a, base, control, refs)
        a, base = self.arms()
        a["B"] = {"name": "B", "bundle": None, "steps": [{"name": "build", "exit_code": 1}],
                  "failed_step": {"name": "build", "exit_code": 1}}
        self.same("failed_arm", a, base, control, refs)
        a, base = self.arms()
        a["B"]["main_checkout_unchanged"] = False
        self.same("checkout_changed", a, base, control, refs)
        a, base = self.arms()
        a["B"]["bundle"].write_bytes(a["B"]["bundle"].read_bytes()[:-40] + b"\x00" * 40)
        self.same("damaged_bundle", a, base, control, refs)
        self.p_cases(control, refs)

    def p_cases(self, control, refs):
        a, base = self.arms()
        d = new_run(base / "new", a, refs)
        a["B"]["bundle"].write_bytes(a["B"]["bundle"].read_bytes() + b"\x00")
        code, env = M.analyze_dir(self.dev_bin, "E26", d)
        r = (env or {}).get("result") or {}
        self.c.expect(code == 0 and "kept_file.hash_mismatch" in [t["reason"] for t in r.get("technical_failures", [])]
                      and (r.get("result") or {}).get("reason") == "incomplete run, not repeated: arm B has no bundle",
                      f"E26 P: a bundle changed after it was named -> hash_mismatch, arm B unbundled: {str(env)[:500]}")
        d = base / "no-arms"
        d.mkdir()
        (d / "steps.json").write_text(json.dumps({"schema": "mg.entry.steps/1", "run_id": "x", "entry": "E26",
                                                  "context": {"dry_run": False}}), encoding="utf-8")
        code, env = M.analyze_dir(self.dev_bin, "E26", d)
        self.c.expect(code == 5 and env["error"]["code"] == "entry.validation.missing_key",
                      f"E26 P: steps.json without arms -> exit 5 missing_key: {env}")


def describe_cases(c, mod, dev_bin, work):
    k, over, devs = M.describe(dev_bin, "E26")
    for name in ("CONTROL", "CENSUS_SCHEMA", "ARM_TIMEOUT", "DEVIATIONS"):
        c.expect(k[name] == getattr(mod, name), f"E26 describe: {name} equals the old constant")
    c.expect(k["ARMS"] == list(mod.ARMS) and k["PAIRS"] == [list(p) for p in mod.PAIRS], "E26 describe: ARMS, PAIRS")
    c.expect(over == set() and devs == mod.DEVIATIONS, f"E26 describe: no overridable constant ({over}), D1-D4")
    work.mkdir(parents=True, exist_ok=True)
    (work / "bad.json").write_text(json.dumps({"ARM_TIMEOUT": 1}), encoding="utf-8")
    code, e = M.tool(dev_bin, "entry", "describe", "--entry", "E26", "--test-overrides", work / "bad.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.override_fixed", "E26: fixed ARM_TIMEOUT refused")


def main(argv=None) -> int:
    plant = "--plant-difference" in (argv or sys.argv)
    a = EP.args(argv)
    tag = "r7_equiv_e26" + ("_failing_verdict" if plant else "")
    c = EP.Checks(tag)
    M.source_check(c, "E26", EP.REPO / E26, BANNED)
    if not (a.dev_bin and (Path(a.dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")).is_file()):
        print("no binaries: source check only")
        return c.done()
    mod = T.load()
    with tempfile.TemporaryDirectory(prefix="r7-e26-") as tmp:
        work = Path(tmp)
        Cases(c, mod, a.dev_bin, work / "s", plant).run()
        if plant:
            return M.finish(c, tag, plant)
        describe_cases(c, mod, a.dev_bin, work / "d")
        old = {E26: T.ANALYSIS.read_text(encoding="utf-8")}
        M.real_compare(c, "E26", a.dev_bin, work / "r", old, {})
        M.not_run_case(c, "E26", a.dev_bin, old, {})
    return c.done()


if __name__ == "__main__":
    if "--plant-difference" in sys.argv:
        try:
            code = main()
        except Exception as e:  # noqa: BLE001  (a crash is not the planted verdict: exit 0 fails the WILL_FAIL test)
            print(f"guard crashed: {type(e).__name__}: {e}")
            code = 0
        sys.exit(code)
    sys.exit(main())
