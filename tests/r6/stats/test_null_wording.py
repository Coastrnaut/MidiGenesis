"""governance.r6_null_wording (MG-708, R6-122): the result.md wording guard and the freeze-time margin rule.

  python -I tests/r6/stats/test_null_wording.py [--evidence FILE]

Checks: a planted result.md saying "no effect" beside an inconclusive outcome fails and its corrected wording passes;
an unadjusted "significant", a null without a margin and a null without the MDE fail; "no effect size" and the quoted
preregistered consequence are not flagged; a runner dry run of the planted null entry passes the guard and names the
margin and the MDE; `evidence.py wording` exits 0 / 5 / 3; a new contrast entry whose null branch names no margin is
refused at freeze (exit 7) and accepted with `margin 0.2`. Offline.
"""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
EXP = ROOT / "scripts" / "experiments"
sys.path.insert(0, str(EXP))  # python -I leaves the script directory off sys.path
sys.path.insert(0, str(ROOT / "tests" / "r6" / "runner"))
sys.path.insert(0, str(HERE))
import freeze  # noqa: E402
import plant as P  # noqa: E402
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)
import stats  # noqa: E402
from run_experiment import wording_problems  # noqa: E402
import oracle_runner  # noqa: E402  (MG-963: render_md from the evidence.r7_oracle_runner export)
from test_multiplicity import add_entry  # noqa: E402

failures, notes = [], {}
HEAD = "# Result E90 (dry run)\n\n- Outcome: null\n- Estimate: 0.03\n- MDE at the achieved n: 0.83 (n = 24)\n"

PLANTED = {  # name: (result.md text, rules that must be reported; empty = passes)
    "no effect, inconclusive": (HEAD + "- Equivalence margin: +/-0.2\n- Equivalence: inconclusive\n\n"
                                "The prompt had no effect on the score.\n", ["overclaim"]),
    "corrected wording": (HEAD + "- Equivalence margin: +/-0.2\n- Equivalence: inconclusive\n\n"
                          "The difference was not distinguished from zero and equivalence within +/-0.2 was not "
                          "shown; the result is inconclusive.\n", []),
    "equivalent beside no difference": (HEAD + "- Equivalence margin: +/-0.2\n\nThe arms are equivalent within "
                                        "+/-0.2, so there is no difference that matters at this margin.\n", []),
    "unadjusted significant": (HEAD + "- Equivalence margin: +/-0.2\n\nThe gain was significant (p = 0.01).\n",
                               ["unadjusted_significant"]),
    "adjusted significant": (HEAD + "- Equivalence margin: +/-0.2\n\nThe gain was significant (Holm adjusted p 0.02 "
                             "in family C13-R4).\n", []),
    "null without margin": (HEAD + "\nThe result is inconclusive.\n", ["null_without_margin"]),
    "null without MDE": ("# Result E90\n\n- Outcome: null\n- Equivalence margin: +/-0.2\n", ["null_without_mde"]),
    "margin not declared": (HEAD + "- Equivalence margin: not declared (the result is never labelled equivalent)\n",
                            []),
    "no effect size, quoted consequence": (HEAD + "- Equivalence margin: +/-0.2\n\nNo effect size is implied beyond "
                                           "the interval.\n\nBack to the paper: \"no effect at the stated MDE\"\n", []),
}


def check(ok, what):
    if not ok:
        failures.append(what)
        print("FAIL", what)


def run(args, **kw):
    return subprocess.run([sys.executable, "-I", *args], capture_output=True, text=True, timeout=600, **kw)


def planted():
    out = {}
    for name, (text, want) in PLANTED.items():
        got = sorted({v["rule"] for v in wording_problems(text)})
        out[name] = got
        check(got == sorted(want), f"{name}: rules {got}, want {want}")
    notes["planted"] = out


def runner_and_cli():
    with P.Planted() as pl:
        r = pl.run("E90", "--dry-run")
        md = pl.read(pl.dry_dir("E90"), "result.md")
        dev = pl.read(pl.dry_dir("E90"), "deviations.md")
        check(r.returncode == 0 and "- Outcome: null" in md, f"E90 dry run: exit {r.returncode}")
        check(wording_problems(md) == [], f"runner null result.md fails the guard: {wording_problems(md)}")
        check("- Equivalence margin: +/-0.2" in md and "MDE at the achieved n" in md,
              "runner null result.md does not name the margin and the MDE")
        check("wording guard" not in dev, "runner recorded a wording deviation for its own null result")
        notes["runner_md"] = md
        tmp = Path(tempfile.mkdtemp(prefix="mg708_"))
        good, bad = tmp / "good.md", tmp / "bad.md"
        good.write_text(PLANTED["corrected wording"][0], encoding="utf-8")
        bad.write_text(PLANTED["no effect, inconclusive"][0], encoding="utf-8")
        codes = {}
        for label, paths, want in (("clean", [good], 0), ("violation", [good, bad], 5),
                                   ("unreadable", [tmp / "missing.md"], 3)):
            c = run([str(EXP / "evidence.py"), "wording", "--root", str(pl.root), *map(str, paths)])
            codes[label] = c.returncode
            check(c.returncode == want, f"evidence.py wording ({label}) exit {c.returncode}, want {want}: {c.stdout}")
            if label == "violation":
                check("bad.md:" in c.stdout and "overclaim" in c.stdout, "violation output names file, line and rule")
        cleanup_temp(tmp)
        notes["cli_exit_codes"] = codes


def equivalence_block():
    """The runner renders an analysis's equivalence block next to the margin and the MDE (FR-006)."""
    eq = stats.tost_paired([0.11, -0.04, 0.025, 0.07, -0.015, 0.13, 0.055, -0.08, 0.035, 0.09], 0.2)
    res = {"outcome": "null", "entry": "E90", "mode": "dry", "entry_sha256": "0" * 64, "margin": 0.2,
           "equivalence": eq, "primary": {"metric": "m", "estimate": 0.03, "interval": [-0.02, 0.08], "p_raw": 0.3,
                                          "mde": 0.83, "n": 10},
           "paper_consequence": "Planted consequence if no effect at the stated MDE (equivalence margin 0.2)."}
    md = oracle_runner.load().render_md(res)
    line = [ln for ln in md.split("\n") if ln.startswith("- Equivalence: ")]
    check(len(line) == 1 and "equivalent within +/-0.2" in line[0] and "90% interval" in line[0]
          and "TOST p" in line[0], f"equivalence line: {line}")
    check(wording_problems(md) == [], f"rendered equivalence result fails the guard: {wording_problems(md)}")
    notes["equivalence_line"] = line


def freeze_margin():
    out = {}
    for label, null, want in (("no margin", "Planted consequence if no effect at the stated MDE.", 7),
                              ("margin 0.2", "Planted consequence if equivalent within margin 0.2.", 0),
                              ("not applicable", "n/a (a census has no null branch)", 0)):
        with P.Planted() as pl:
            add_entry(pl.root, "E98", **{"Claim family (Holm)": "C98-R1", "Claim reasons it may move": "C98-R1",
                                         "Back to the paper if null": null})
            code, msgs = freeze.write(pl.root)
            out[label] = [code, msgs[:1]]
            check(code == want, f"freeze ({label}) exit {code}, want {want}: {msgs}")
            if want == 7:
                check(any("equivalence margin" in m and "E98" in m for m in msgs), f"refusal names entry: {msgs}")
    entries, _ = freeze.load(ROOT)
    out["recorded_without_margin"] = sum(1 for e in entries.values() if e.confirmatory and e.margin is None)
    notes["freeze"] = out


def main(argv):
    for step in (planted, runner_and_cli, equivalence_block, freeze_margin):
        step()
    if "--evidence" in argv:
        ev = Path(argv[argv.index("--evidence") + 1])
        ev.parent.mkdir(parents=True, exist_ok=True)
        ev.write_text(json.dumps({"schema": "midigenesis.r6.wording_selftest.v1", "notes": notes,
                                  "failures": failures}, indent=2, default=str) + "\n", encoding="utf-8")
    if failures:
        print(f"r6_null_wording: {len(failures)} failure(s)")
        return 1
    print(f"r6_null_wording: OK ({len(PLANTED)} planted texts, runner null passes, freeze margin rule)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
