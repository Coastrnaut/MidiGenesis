"""research.r7_helpers (MG-909): the shared helpers of scripts/experiments/run_experiment.py against the old copies.

The old copies are the e02 `one_sided`, `shift`, `mde_at` and `tost_row` and the e43 `clean` and `write`, taken from
their source files and run on the stats.py oracle; the helpers call the real slot studio (`studio stats paired` and
`studio stats proportion`). Planted difference lists and counts only; never registered inputs.
  python -I test_helpers.py --studio-core EXE"""
import argparse
import ast
import json
import math
import os
import sys
import tempfile
import types
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
import run_experiment as R  # noqa: E402
import stats  # noqa: E402  (the oracle of the old copies only)
from tmpclean import cleanup_temp  # noqa: E402

LISTS = {  # six planted difference lists (spec FR-013)
    "positive": [0.5, 1.2, 0.3, 0.8, 1.5, 0.2, 0.9, 0.4, 1.1, 0.7, 0.6, 1.3],
    "none": [0.3, -0.2, 0.1, -0.4, 0.5, -0.1, 0.2, -0.3, 0.05, -0.15, 0.25, -0.35],
    "negative": [-0.5, -1.2, -0.3, -0.8, -1.5, -0.2, -0.9, -0.4, -1.1, -0.7, -0.6, -1.3],
    "zeros": [0.0, 0.4, 0.0, 0.7, -0.2, 0.9, 0.0, 0.3, 0.6, -0.1, 0.8, 0.5],
    "ties": [0.5, 0.5, -0.5, 1.0, 1.0, 0.5, -1.0, 0.5, 1.0, 1.5, 0.5, 1.0],
    "short": [0.4, 0.9, 0.2],  # n = 3: the MDE search does not reach power 0.8
}
MARGIN = 0.5
failures = []


def expect(ok, what):
    if not ok:
        failures.append(what)


def canon(x):
    """Canonical JSON as the analyses write it: non-finite floats as null (the old `clean`, applied in `write`), so an
    old infinite TOST bound or NaN rule-of-three bound equals the studio's null."""
    return json.dumps(R.clean(x), sort_keys=True)


def old_functions(path, names, env):
    """The named top-level functions of an analysis file, executed from their own source (the real old copies)."""
    tree = ast.parse(path.read_text(encoding="utf-8"))
    body = [n for n in tree.body if isinstance(n, ast.FunctionDef) and n.name in names]
    ns = dict(env)
    exec(compile(ast.Module(body=body, type_ignores=[]), str(path), "exec"), ns)
    return {n: ns[n] for n in names}


def context(tmp, folder):
    out = tmp / "run"
    out.mkdir()
    entry = types.SimpleNamespace(id="E93")
    return R.Context(REPO, entry, "dry_run", False, [7], out, {"release": folder}, None, tmp / "rid-1" / "songs")


def key_values(doc, dotted):
    """Whether doc carries the dotted key (a.b)."""
    cur = doc
    for part in dotted.split("."):
        if not isinstance(cur, dict) or part not in cur:
            return False
        cur = cur[part]
    return True


def oracle_python_differs():
    """Chore C48-2 (lead decision 2026-12-07): the stats.py oracle of the old copies is pinned to the CPython version of
    tests/r6/stats/r7/pins/crt.json (major.minor). Under another CPython (3.15 changed math.lgamma, so sign_test p-values
    move in the last digits) the test reports Not Run with the reason; it is never passed, failed or re-pinned."""
    import platform
    crt = json.loads((REPO / "tests" / "r6" / "stats" / "r7" / "pins" / "crt.json").read_text(encoding="utf-8"))
    pinned = ".".join(crt["python"].split(".")[:2])
    running = ".".join(platform.python_version().split(".")[:2])
    return None if running == pinned else f"oracle CPython {platform.python_version()} differs from pinned {pinned}"


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--studio-core", required=True)
    a, _ = ap.parse_known_args(argv)
    reason = oracle_python_differs()
    if reason:
        print(f"r7_helpers: Not Run ({reason})")
        return 0
    folder = Path(a.studio_core).resolve().parent
    # MG-930: the old E02 functions come from the oracle export (the step list no longer holds them)
    e02 = old_functions(Path(os.environ["MG_R7_ORACLE"]) / "scripts/experiments/e02/analysis.py",
                        ("one_sided", "mde_at", "shift", "tost_row"),
                        {"stats": stats, "MARGIN": MARGIN, "_MDE": {}, "MDE_BOUND": 5.0})
    # MG-935: the old e43 copy comes from the wave-2 oracle export (the repository file is now a step list)
    e43 = old_functions(Path(os.environ.get("MG_R7_ORACLE", REPO)) / "scripts/experiments/e43/analysis.py", ("clean", "write"), {"math": math, "json": json})
    tmp = Path(tempfile.mkdtemp(prefix="mg909-helpers-"))
    live = {"paired": [], "proportion": []}
    compared = 0
    try:
        ctx = context(tmp, folder)
        # 1. paired_test against the old copies, without and with the registered fallback
        for name, d in LISTS.items():
            for fallback in (False, True):
                ctx.fallback_active = fallback
                r = R.paired_test(ctx, d, mde_power=0.8, tost_margin=MARGIN)
                expect(r is not None, f"{name}: paired_test returned None")
                if r is None:
                    continue
                live["paired"].append(r)
                pairs = [(f"{name} one_sided fallback={fallback}", R.one_sided_of(r), list(e02["one_sided"](ctx, d)))]
                if not fallback:
                    pairs += [(f"{name} shift", R.shift_of(r), e02["shift"](d)),
                              (f"{name} tost_row", R.tost_row_of("f", "fam", r), e02["tost_row"]("f", "fam", d))]
                    mv, mnote = R.mde_of(r)
                    ov, onote = e02["mde_at"](len(d))
                    pairs.append((f"{name} mde value", mv, ov))
                    pairs.append((f"{name} mde note present", mnote is not None, onote is not None))
                for what, got, want in pairs:
                    compared += 1
                    expect(canon(list(got) if isinstance(got, tuple) else got) == canon(want),
                           f"{what}: helper {canon(got)[:200]} old {canon(want)[:200]}")
                expect(r["method"] == ("sign_test" if fallback else "wilcoxon_signed_rank_exact"),
                       f"{name}: method {r['method']} with fallback={fallback}")
        ctx.fallback_active = False
        # one_sample_test is paired_test on the values minus mu
        a1 = R.one_sample_test(ctx, [x + 2.0 for x in LISTS["positive"]], mu=2.0, hl=False)
        b1 = R.paired_test(ctx, [x + 2.0 - 2.0 for x in LISTS["positive"]], hl=False)
        expect(a1 is not None and canon(a1) == canon(b1), "one_sample_test equals paired_test on values minus mu")
        # 2. proportion_test against the stats.py functions the MG-900 contract names
        s = R.proportion_test(ctx, k=3, n=20, p0=0.5)
        p = R.proportion_test(ctx, a=10, b=7, c=2, d=11)
        i = R.proportion_test(ctx, k1=12, n1=20, k2=5, n2=20)
        for r in (s, p, i):
            expect(r is not None, "proportion_test returned None")
            if r is not None:
                live["proportion"].append(r)
        if s and p and i:
            cases = [("single wilson", s["wilson"], list(stats.wilson(3, 20))),
                     ("single clopper_pearson", s["clopper_pearson"], list(stats.clopper_pearson(3, 20, 0.95))),
                     ("single binomial", s["binomial"], stats.binomial_exact(3, 20, 0.5)),
                     ("single rule_of_three", s["rule_of_three"], stats.rule_of_three(3, 20)),
                     ("paired mcnemar two-sided", p["mcnemar"]["p_two_sided"], stats.mcnemar_exact(7, 2, "two-sided")),
                     ("paired mcnemar greater", p["mcnemar"]["p_greater"], stats.mcnemar_exact(7, 2, "greater")),
                     ("independent fisher", i["fisher"], stats.fisher_exact(12, 8, 5, 15)),
                     ("independent risk_difference", i["risk_difference"], stats.risk_difference(12, 20, 5, 20))]
            for what, got, want in cases:
                compared += 1
                expect(canon(got) == canon(want), f"{what}: helper {canon(got)[:200]} old {canon(want)[:200]}")
        # 3. S: the result on success, None on a non-zero exit and on a usage refusal
        expect(R.S(ctx, "stats", "describe", _program="midigenesis_studio_core") is not None, "S stats describe")
        expect(R.S(ctx, "no-such-command") is None, "S returns None on a non-zero exit")
        expect(R.S(ctx, "stats", "paired", params={"bogus": 1}, _program="midigenesis_studio_core") is None,
               "S returns None on a refused call")
        # 4. write: the e43 bytes
        obj = {"b": [1.5, float("nan")], "a": {"x": float("inf"), "y": "é"}}
        R.write(ctx, "new.json", obj)
        e43["write"](ctx, "old.json", obj)
        expect((ctx.out_dir / "new.json").read_bytes() == (ctx.out_dir / "old.json").read_bytes(), "write bytes")
        # 5. no statistics in the helper block, and the check catches a planted one
        src = (REPO / "scripts/experiments/run_experiment.py").read_text(encoding="utf-8")
        start, end = src.index("shared helpers (MG-909)"), src.index("recorded inputs (MG-909, O10)")
        block = src[start:end].split("\n", 1)[1]

        def stats_in(text):
            tree = ast.parse(text)
            for n in ast.walk(tree):
                if isinstance(n, (ast.Import, ast.ImportFrom)):
                    mods = [x.name for x in n.names] + ([n.module] if isinstance(n, ast.ImportFrom) else [])
                    if any(m and m.split(".")[0] in ("stats", "statistics", "scipy", "numpy") for m in mods):
                        return True
                if isinstance(n, ast.Attribute) and isinstance(n.value, ast.Name) and n.value.id == "stats":
                    return True
            return False
        expect(not stats_in(block), "the helper block holds a statistics import or call")
        expect(stats_in(block + "\n\ndef planted(d):\n    return stats.median(d)\n"), "source check misses a planted call")
        # 6. condition 9: every key read from studio output is in a real capture or a live result
        captures = REPO / "tests/r6/stats/r7/captures"
        real = {"paired": [json.loads(f.read_text(encoding="utf-8")) for f in sorted(captures.glob("paired-*.json"))],
                "proportion": [json.loads(f.read_text(encoding="utf-8"))
                               for f in sorted(captures.glob("proportion-*.json"))]}
        envelopes = [json.loads(f.read_bytes()) for f in sorted((ctx.out_dir / "recorded").glob("call-*.json"))
                     if f.stat().st_size]
        keys = [ln.split() for ln in (HERE / "keys.txt").read_text(encoding="utf-8").splitlines()
                if ln.strip() and not ln.startswith("#")]
        for kind, key in keys:
            if kind == "envelope":
                found = any(key_values(e, key) for e in envelopes)
            else:
                found = (any(key_values(d, key) for d in real[kind])
                         and any(key_values(d, key) for d in live[kind]))
            expect(found, f"condition 9: {kind} key {key} is absent from every real capture or live result")
        expect(len(keys) >= 20, f"keys.txt lists {len(keys)} keys")
    finally:
        cleanup_temp(tmp)
    for f in failures:
        print("error:", f)
    if failures:
        print(f"r7_helpers: FAILED ({len(failures)})")
        return 1
    print(f"r7_helpers: OK ({compared} comparisons, {len(LISTS)} lists, 3 proportion forms)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
