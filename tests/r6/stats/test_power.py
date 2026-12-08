"""governance.r6_stats_power (MG-705, R6-121): the power and MDE calculator in scripts/experiments/stats.py.

  python -I tests/r6/stats/test_power.py [--evidence FILE]

Checks: (1) every case of power_reference.json (written by power_reference.py beside it, never typed in) is matched,
exact cases within 0.01 (or the case's own tolerance), simulated cases within three combined Monte Carlo standard
errors; the reference file regenerates byte-identically; (2) the power section defines no statistical test of its
own: each package test is defined once in stats.py and nowhere else under scripts/experiments/; (3) `python -I
scripts/experiments/stats.py E-NN` prints the n for power 0.8 and the MDE for a sized entry; (4) freeze.py refuses to
freeze an underpowered entry unless it is labelled precision-only with a target half-width (temporary root). Offline.
"""
import ast
import json
import math
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
EXP = ROOT / "scripts" / "experiments"
sys.path.insert(0, str(EXP))  # python -I leaves the script directory off sys.path
sys.path.insert(0, str(HERE))
import stats  # noqa: E402
import power_reference  # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

failures = []


def check(ok, what):
    if not ok:
        failures.append(what)
        print("FAIL", what)


def close(got, want, tol, what):
    check(abs(got - want) <= tol, f"{what}: {got:.5f} vs reference {want:.5f} (tolerance {tol:.5f})")


def pinned_reference():
    """Chore C48-2: power_reference.py calls math.erf and math.exp, whose last bits come from the C runtime. A runtime
    with a runtime pin set (tests/fixtures/runtime-pins/<label>/runtime.json lists it) that holds power_reference.json
    regenerates byte-identically to that file (recorded there; core.r7_stats_runtime_pins checks its decisions equal
    the Windows file); every other runtime to the file beside this script. The cases below always come from that file."""
    import evidence
    runtime = evidence.math_runtime()
    for f in sorted((ROOT / "tests" / "fixtures" / "runtime-pins").glob("*/runtime.json")):
        if runtime in json.loads(f.read_text(encoding="utf-8")).get("math_runtimes", []) and (f.parent / "power_reference.json").is_file():
            print(f"math runtime {runtime}: runtime pin set {f.parent.name} (chore C48-2)")
            return f.parent / "power_reference.json"
    return HERE / "power_reference.json"


def reference_cases():
    ref = json.loads((HERE / "power_reference.json").read_text(encoding="utf-8"))
    regenerated = json.dumps(power_reference.table(), indent=2, sort_keys=True) + "\n"
    pinned = pinned_reference()
    check(pinned.read_bytes().decode("utf-8").replace("\r\n", "\n") == regenerated,
          f"{pinned.name} regenerates byte-identically from power_reference.py")
    results = []
    for c in ref["cases"]:
        k = c["kind"]
        tol = c.get("tolerance", 0.01)
        if k == "wilcoxon":
            r = stats.power_wilcoxon(c["n"], c["effect"], c["alpha"])
            tol = 3 * math.sqrt(r["mc_se"] ** 2 + c["mc_se"] ** 2)
            close(r["power"], c["power"], tol, f"wilcoxon n={c['n']} d={c['effect']}")
            check(stats._wilcoxon_critical(c["n"], c["alpha"]) == c["critical"],
                  f"wilcoxon n={c['n']}: critical W+ from the package equals the 2^n enumeration {c['critical']}")
            got = r["power"]
        elif k == "sign":
            r = stats.power_sign(c["n"], c["effect"], c["alpha"])
            close(r["power"], c["power"], max(0.01, 3 * r["mc_se"]), f"sign n={c['n']} d={c['effect']}")
            got = r["power"]
        elif k == "mcnemar":
            got = stats.power_mcnemar(c["n"], c["p_b"], c["p_c"], c["alpha"])["power"]
            close(got, c["power"], tol, f"mcnemar n={c['n']} {c['p_b']}/{c['p_c']}")
        elif k == "wilson_halfwidth":
            got = stats.wilson_halfwidth(c["n"], c["p"])
            close(got, c["value"], tol, f"wilson half-width n={c['n']} p={c['p']:.4f}")
        elif k == "tost":
            got = stats.power_tost(c["n"], c["margin"], c["effect"], alpha=c["alpha"])["power"]
            close(got, c["power"], tol, f"tost n={c['n']} margin={c['margin']}")
        elif k == "retrodesign":
            r = stats.retrodesign(c["true_effect"], c["se"], c["alpha"])
            for f in ("power", "type_s", "type_m"):
                close(r[f], c[f], tol, f"retrodesign D={c['true_effect']} s={c['se']} {f}")
            got = r["power"]
        else:
            check(False, f"unknown reference kind {k}")
            continue
        results.append({"kind": k, "case": {x: c[x] for x in c if x not in ("source",)}, "computed": got})
    # Simple identities.
    close(stats.design_effect(5, 0.3), 2.2, 1e-12, "design effect m=5 icc=0.3")
    close(stats.effective_n(110, 5, 0.3), 50.0, 1e-9, "effective n 110 units in clusters of 5")
    close(stats.power_wilcoxon(10, 0.0)["power"], 0.0, 0.05 + 3 * 0.0022, "wilcoxon size at d=0 stays near alpha")
    # Newcombe and Spearman half-widths: identities (no independent published table is used for them).
    close(stats.newcombe_halfwidth(50, 0.3, 50, 0.5), stats.newcombe_halfwidth(50, 0.5, 50, 0.3), 1e-12,
          "Newcombe half-width is symmetric in the two groups")
    check(stats.newcombe_halfwidth(50, 0.3, 50, 0.3) > stats.wilson_halfwidth(50, 0.3),
          "Newcombe half-width of a difference exceeds one group's Wilson half-width")
    check(stats.spearman_halfwidth(100, 0.5) < stats.spearman_halfwidth(24, 0.5),
          "Spearman half-width narrows as n grows")
    # Entry parsing: a bare "m = 17" (Holm family size) is not a cluster size; "cluster size m = 5" is.
    s = stats.size_entry("n = 24, one-sided alpha 0.05, Wilcoxon signed-rank test at d 0.7; m = 17 primaries",
                         searches=False)
    check("cluster_size" not in s, f"a Holm 'm = 17' is not read as a cluster size: {s}")
    s = stats.size_entry("n = 110, one-sided alpha 0.05, Wilcoxon signed-rank test at d 0.5; cluster size m = 5, ICC 0.3",
                         searches=False)
    check(s.get("cluster_size") == 5 and s.get("effective_n") == 50 and s.get("icc") == 0.3,
          f"cluster size and ICC give the effective n: {s}")
    return results


def no_second_tests():
    """Each package test is defined once (stats.py) and not again anywhere under scripts/experiments/."""
    tests = ("wilcoxon_signed_rank", "mcnemar_exact", "wilson", "holm", "bootstrap_ci", "bootstrap_rank_biserial",
             "spearman", "quantile7", "kendall_tau_b")
    defs = {}
    for p in sorted(EXP.rglob("*.py")):
        for node in ast.walk(ast.parse(p.read_text(encoding="utf-8"))):
            if isinstance(node, ast.FunctionDef):
                defs.setdefault(node.name, []).append(p.relative_to(ROOT).as_posix())
    for t in tests:
        check(defs.get(t) == ["scripts/experiments/stats.py"], f"{t} defined once, in stats.py (found {defs.get(t)})")
    # The power functions reach the tests through the package names (calls, not copies).
    src = (EXP / "stats.py").read_text(encoding="utf-8")
    power_src = src[src.index("# Power and minimum detectable effect"):]
    for call in ("wilcoxon_signed_rank(", "mcnemar_exact(", "wilson("):
        check(call in power_src, f"the power section calls {call[:-1]}")
    check("random.seed(" not in power_src and "random.random(" not in power_src,
          "the power section never uses the global random generator")


def run(args, cwd=None):
    return subprocess.run([sys.executable, "-I", *args], capture_output=True, text=True, cwd=cwd, timeout=600)


ENTRY_TEMPLATE = """## {eid}

- **Research question**: test entry.
- **Units, sample size and power or precision**: {units}
- **Claim family (Holm)**: C99-R1
- **Claim reasons it may move**: C99-R1
- **Evidence weight**: contrast
"""


def make_root(units, eid="E90"):
    root = Path(tempfile.mkdtemp(prefix="mg_power_"))
    text = ENTRY_TEMPLATE.format(eid=eid, units=units).rstrip("\n")
    sha = stats_sha(text)
    doc = f"# Experiments\n\n| Entry | Title | sha256 |\n|---|---|---|\n| [{eid}](#{eid.lower()}) | test | `{sha}` |\n\n{text}\n"
    p = root / "docs/lab/round6/experiments-r6.md"
    p.parent.mkdir(parents=True)
    p.write_bytes(doc.encode("utf-8"))
    return root


def stats_sha(text):
    import hashlib
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def cli_and_freeze():
    sized = "unit = song, n = 24. Power: exact one-sided Wilcoxon signed-rank test, n = 24, one-sided alpha 0.05; at d 0.7."
    under = "unit = song, n = 8. Power: exact one-sided Wilcoxon signed-rank test, n = 8, one-sided alpha 0.05; at d 0.55."
    precision = under + " precision-only: target half-width 0.20."
    no_width = under + " precision-only."
    out = {}
    for label, units, want_rc in (("sized", sized, 0), ("underpowered", under, 7), ("precision-only", precision, 0),
                                  ("label-without-half-width", no_width, 7)):
        root = make_root(units)
        try:
            r = run([str(EXP / "stats.py"), "E90", "--root", str(root), "--json"])
            check(r.returncode == 0, f"stats.py E90 ({label}) exit {r.returncode}: {r.stderr.strip()}")
            s = json.loads(r.stdout) if r.returncode == 0 else {}
            out[label] = s
            if label == "sized":
                check(s.get("kind") == "wilcoxon_signed_rank" and s.get("n") == 24, f"sized entry read: {s}")
                check(s.get("power", 0) >= 0.8 and s.get("n_for_power") is not None and s.get("mde") is not None,
                      f"sized entry prints power >= 0.8, the n for 0.8 and the MDE: {s}")
                check("mc_se" in s, "simulated power carries its Monte Carlo SE")
            f = run([str(EXP / "freeze.py"), "--write", "--root", str(root)])
            check(f.returncode == want_rc, f"freeze --write ({label}) exit {f.returncode}, want {want_rc}: {f.stdout.strip()}")
            if want_rc == 7:
                check("precision-only" in f.stdout, "the refusal names the precision-only label")
        finally:
            cleanup_temp(root)
    return out


def main(argv):
    evidence = Path(argv[argv.index("--evidence") + 1]) if "--evidence" in argv else None
    # chore C48-2: stats.py and power_reference.py are pinned to the CPython of tests/r6/stats/r7/pins/crt.json (3.15
    # changed math.lgamma, so power_reference.json no longer regenerates byte-identically), and a runtime pin set made
    # without that CPython holds no power_reference.json for its runtime: Not Run with the reason, never pass or fail
    sys.path.insert(0, str(HERE / "r7"))
    import make_pins  # noqa: E402  (imports only stats.py)
    reason = make_pins.oracle_not_run()
    if reason:
        print(f"r6_stats_power: Not Run ({reason})")
        return 0
    results = reference_cases()
    no_second_tests()
    cli = cli_and_freeze()
    if evidence:
        evidence.parent.mkdir(parents=True, exist_ok=True)
        evidence.write_text(json.dumps({"schema": "midigenesis.r6.power_selftest.v1", "reference": results,
                                        "entries": cli, "failures": failures}, indent=2) + "\n", encoding="utf-8")
    if failures:
        print(f"r6_stats_power: {len(failures)} failure(s)")
        return 1
    print(f"r6_stats_power: OK ({len(results)} reference cases)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
