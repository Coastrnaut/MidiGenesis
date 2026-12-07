"""MG-898 oracle pins for the stats.py C++ port (core.r7_stats_portable_math, core.r7_stats_python_rng,
core.r7_stats_draw_order). The Python side of the parity oracle: it imports only scripts/experiments/stats.py, math,
random and the MG-721 reference fixtures (dev inputs; never registered inputs or out/r6-holdout).

    python -I make_pins.py           check: regenerate in memory and compare with pins/ (exit 1 when stale)
    python -I make_pins.py --write   write pins/*.json

Arguments of the function tables come from stats.RandomStream(seed).uniform() by the rule stored in each file, so the
C++ test regenerates them without a list of arguments."""
import hashlib
import json
import math
import random
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
sys.path.insert(0, str(ROOT / "scripts" / "experiments"))
import stats as S  # noqa: E402

PINS = HERE / "pins"
REF = ROOT / "tests" / "r6" / "stats" / "reference"
COUNT = 2000
SEEDS = [0, 1, 20261203]
DRAWS = 10000


def bits(x):
    return "%016x" % struct.unpack("<Q", struct.pack("<d", x))[0]


# Argument rules (the C++ test implements the same arithmetic): u = RandomStream(seed).uniform(), i = 0..COUNT-1.
RULES = {
    "exp": (1, "i even: -745 + u * 1455; i odd: -10 + u * 20"),
    "erfc": (2, "i even: -6 + u * 34; i odd: -3 + u * 6"),
    "lgamma": (3, "i % 4 == 0: u * 300; 1: 1 + floor(u * 170); 2: -50 + u * 50; 3: u * 0.001"),
}


def argument(name, i, u):
    if name == "exp":
        return -745.0 + u * 1455.0 if i % 2 == 0 else -10.0 + u * 20.0
    if name == "erfc":
        return -6.0 + u * 34.0 if i % 2 == 0 else -3.0 + u * 6.0
    return [u * 300.0, 1.0 + math.floor(u * 170.0), -50.0 + u * 50.0, u * 0.001][i % 4]


def call(fn, x):
    try:
        return bits(fn(x))
    except (ValueError, OverflowError):  # lgamma at a pole raises in Python; the C++ port returns +inf there
        return "pole"


def math_pins():
    funcs = {"exp": math.exp, "erfc": math.erfc, "lgamma": math.lgamma}
    out = {"schema": "mg.stats.r7.pins.math/1", "generator": "tests/r6/stats/r7/make_pins.py", "count": COUNT,
           "python": "CPython %d.%d" % sys.version_info[:2], "functions": {}}
    for name, (seed, rule) in RULES.items():
        rng = S.RandomStream(seed)
        res = [call(funcs[name], argument(name, i, rng.uniform())) for i in range(COUNT)]
        out["functions"][name] = {"seed": seed, "rule": rule, "results": res}
    return out


def sum_pins():
    rng = S.RandomStream(4)
    cases = [("cancel", [1e16, 1.0, -1e16]), ("tenths", [0.1] * 10), ("neg_zero", [-0.0]), ("neg_zeros", [-0.0, -0.0]),
             ("overflow", [1e308, 1e308, -1e308]), ("inf", [float("inf"), 1.0]), ("single", [2.5]),
             ("empty", []), ("tiny_big", [1e-300, 1e300, -1e300, 1e-300])]
    for k in range(6):
        cases.append(("random_%d" % k, [(rng.uniform() - 0.5) * 10.0 ** (rng.range(-20, 20)) for _ in range(500)]))
    rows = []
    for name, items in cases:
        plain = 0.0
        for x in items:
            plain += x
        rows.append({"name": name, "items": [bits(x) for x in items], "python_sum": bits(float(sum(items))),
                     "plain_sum": bits(plain)})
    return {"schema": "mg.stats.r7.pins.sum/1", "cases": rows}


def repr_pins():
    vals = [0.0, -0.0, 1.0, -1.0, 0.1, 0.5, 1.5, 100.0, 1e5, 1e6, 999999.5, 123456.789, 1234567890123456.7,
            9999999999999998.0, 1e16, 1e17, 1e22, 0.0001, 0.00012345, 1e-05, 1.5e-07, 0.30000000000000004, 1 / 3, 2 / 3,
            5e-324, 2.2250738585072014e-308, 1.7976931348623157e308, 12345678.9, 0.05, 0.95, 1.959963984540054,
            20261203.0, 1e-12, 4.5e15, 1.0e15, 123456.0, 1234567.0, 0.999995, 9.999995, 5.0e-5, 0.00099999]
    rng = S.RandomStream(5)
    for _ in range(500):
        vals.append((rng.uniform() * 2 - 1) * 10.0 ** rng.range(-320, 300))
    return {"schema": "mg.stats.r7.pins.repr/1",
            "cases": [[bits(v), repr(v), format(v, "g")] for v in vals]}


def digest(lines):
    return hashlib.sha256("\n".join(lines).encode("ascii")).hexdigest()


def rng_pins():
    seqs = {}
    for seed in SEEDS:
        kinds = {}
        for kind in ("random", "getrandbits32", "randbelow1000", "gauss"):
            r = random.Random(seed)
            if kind == "random":
                lines = [repr(r.random()) for _ in range(DRAWS)]
            elif kind == "getrandbits32":
                lines = [str(r.getrandbits(32)) for _ in range(DRAWS)]
            elif kind == "randbelow1000":
                lines = [str(r._randbelow(1000)) for _ in range(DRAWS)]
            else:
                lines = [repr(r.gauss(0.0, 1.0)) for _ in range(DRAWS)]
            kinds[kind] = {"sha256": digest(lines), "first": lines[:5]}
        seqs[str(seed)] = kinds
    samples = []
    for seed, n, k in ((7, 10, 3), (7, 100, 30), (8, 1000, 512), (9, 50, 50), (10, 4096, 6)):
        samples.append({"seed": seed, "n": n, "k": k, "result": random.Random(seed).sample(range(n), k)})
    # MG-905: betavariate (both gammavariate branches) for the coverage simulation's beta-binomial rates
    beta = []
    for a, b in ((2.7, 6.3), (0.7, 1.6333333333333333), (1.0, 2.0)):
        r = random.Random(20261203)
        lines = [repr(r.betavariate(a, b)) for _ in range(1000)]
        beta.append({"seed": 20261203, "alpha": a, "beta": b, "draws": 1000, "sha256": digest(lines), "first": lines[:5]})
    return {"schema": "mg.stats.r7.pins.rng/1", "seeds": SEEDS, "draws": DRAWS, "sequences": seqs, "sample": samples,
            "betavariate": beta}


class _Recording(S.RandomStream):
    log = []

    def range(self, lo, hi):
        v = super().range(lo, hi)
        _Recording.log.append(v)
        return v


class _RecordingRandom(random.Random):
    def __init__(self, seed):
        super().__init__(seed)
        self.log = []

    def random(self):
        v = super().random()
        self.log.append(0 if v < 0.5 else 1)
        return v


def draw_order_pins():
    pct = json.loads((REF / "percentile_bootstrap_ci.json").read_text(encoding="utf-8"))["cases"][0]["args"]["units"]
    clu = json.loads((REF / "cluster_bootstrap_ci.json").read_text(encoding="utf-8"))["cases"][0]["args"]["clusters"]
    saved = S.RandomStream
    try:  # the stats.py functions themselves draw; the recording subclass only logs what `_draw` takes
        S.RandomStream = _Recording
        _Recording.log = []
        S.percentile_bootstrap_ci(pct, resamples=1000)
        p_log = _Recording.log[:1000]
        _Recording.log = []
        S.cluster_bootstrap_ci(clu, resamples=1000)
        c_raw = _Recording.log
        _Recording.log = []
        S.bca_ci(pct, resamples=1000)  # MG-902: BCa draws through the same `_boot_values`
        b_log = _Recording.log[:1000]
    finally:
        S.RandomStream = saved
    # levels by replaying the two-stage structure: k cluster indices, then each drawn cluster's units (none for size 1)
    c_log, pos = [], 0
    while len(c_log) < 1000:
        firsts = c_raw[pos:pos + len(clu)] if len(clu) > 1 else [0]
        if len(clu) > 1:
            c_log += [[0, i] for i in firsts]
            pos += len(clu)
        for ci in firsts:
            m = len(clu[ci])
            if m > 1:
                c_log += [[1, i] for i in c_raw[pos:pos + m]]
                pos += m
    diffs = [((-1) ** i) * (0.25 + 0.5 * i) for i in range(20)]
    rr = _RecordingRandom(S.MULTIVERSE_SEED)
    S.permutation_test(diffs, rng=rr, flips=100)
    return {"schema": "mg.stats.r7.pins.draw_order/1", "seed": S.BOOTSTRAP_SEED,
            "percentile": {"fixture": "tests/r6/stats/reference/percentile_bootstrap_ci.json#cases[0]", "units": pct,
                           "indices": p_log},
            "cluster": {"fixture": "tests/r6/stats/reference/cluster_bootstrap_ci.json#cases[0]", "clusters": clu,
                        "draws": c_log[:1000]},
            "bca": {"fixture": "tests/r6/stats/reference/percentile_bootstrap_ci.json#cases[0]", "units": pct,
                    "indices": b_log},
            "permutation": {"diffs": diffs, "seed": S.MULTIVERSE_SEED, "flips": rr.log[:1000]}}


def finite_view(x):
    """JSON view of a stats.py value: tuples as lists, nan and infinities as the strings "nan", "inf", "-inf"."""
    if isinstance(x, dict):
        return {k: finite_view(v) for k, v in x.items()}
    if isinstance(x, (list, tuple)):
        return [finite_view(v) for v in x]
    if isinstance(x, float) and not math.isfinite(x):
        return "nan" if x != x else ("inf" if x > 0 else "-inf")
    return x


# MG-903: power, MDE and entry sizing calls (hand-built dev arguments). Each pin: function, args, the stats.py result or
# the Python exception text.
POWER_CALLS = [
    ("retrodesign", [0.2, 0.1]), ("retrodesign", [0.0, 0.25]), ("retrodesign", [-0.3, 0.2, 0.1]), ("retrodesign", [1, 2]),
    ("retrodesign", [0.2, 0.0]),
    ("power_tost", [20, 0.5]), ("power_tost", [24, 0.5, 0.1, 1.2, 0.1]), ("power_tost", [5, 0.1]), ("power_tost", [10, 0.5, 0.0, 0.0]),
    ("wilson_halfwidth", [30, 0.5]), ("wilson_halfwidth", [263, 0.30798479087452474]), ("wilson_halfwidth", [10, 0]),
    ("wilson_halfwidth", [7, 1.0, 2.5]),
    ("newcombe_halfwidth", [40, 0.3, 35, 0.2]), ("newcombe_halfwidth", [12, 0.0, 9, 1.0, 1.644853626951472]),
    ("spearman_halfwidth", [3, 0.4]), ("spearman_halfwidth", [4, 0.4]), ("spearman_halfwidth", [30, 1.0]),
    ("spearman_halfwidth", [50, -0.35, 0.9]),
    ("design_effect", [17, 0.3]), ("design_effect", [1]), ("effective_n", [50, 17, 0.3]), ("effective_n", [40]),
    ("effective_n", [10, 3, -0.5]),
    ("power_binomial_less", [40, 0.05, 0.2]), ("binomial_mde", [40, 0.2]), ("binomial_mde", [0, 0.2]),
    ("power_mcnemar", [30, 0.3, 0.1]), ("power_mcnemar", [25, 0.0, 0.0]), ("power_mcnemar", [18, 0.25, 0.1, 0.1, "two-sided"]),
    ("power_mcnemar", [16, 0.1, 0.3, 0.05, "less"]), ("power_mcnemar", [1100, 0.2, 0.1]),
    ("_wilcoxon_critical", [5, 0.05]), ("_wilcoxon_critical", [10, 0.05]), ("_wilcoxon_critical", [3, 0.05]),
    ("_wilcoxon_critical", [24, 0.01]),
    ("power_wilcoxon", [10, 0.5, 0.05, 500]), ("power_wilcoxon", [3, 0.8, 0.05, 200]), ("power_wilcoxon", [14, 0.0, 0.1, 300, 7]),
    ("power_sign", [12, 0.4, 0.05, 500]), ("power_sign", [9, 0.0, 0.05, 300, 11]),
    ("size_entry", ["n = 24 songs, Wilcoxon signed-rank, one-sided alpha 0.0125, d 0.6", 600, 20261203, False]),
    ("size_entry", ["n = 12 pairs; sign test, d 0.5", 400, 5, True]),
    ("size_entry", ["n = 30 pairs, McNemar, p_b 0.3, p_c 0.1, one-sided alpha 0.05", 10000, 20261203, False]),
    ("size_entry", ["n = 30 pairs, McNemar, p_b 0.3, one-sided alpha 0.05", 10000, 20261203, True]),
    ("size_entry", ["n = 30 pairs, McNemar, p_b 0.3, p_c 0.1", 10000, 20261203, True]),
    ("size_entry", ["precision-only, half-width <= 0.08, n = 40", 10000, 20261203, False]),
    ("size_entry", ["Precision-only label; n = 40, Wilcoxon signed-rank, d 0.3", 300, 20261203, False]),
    ("size_entry", ["Descriptive census of all songs, no inferential test", 10000, 20261203, False]),
    ("size_entry", ["n = 51 songs in 3 albums, cluster size m = 17, ICC 0.2, Wilcoxon signed-rank, d 0.5", 300, 1, False]),
    ("size_entry", ["n = 51, cluster size 17, Wilcoxon signed-rank, d 0.5, m = 4", 300, 1, False]),
    ("size_entry", ["Wilcoxon signed-rank, d 0.5", 10000, 20261203, False]),
    ("size_entry", ["n = 20, Wilcoxon signed-rank", 10000, 20261203, False]),
    ("size_entry", [chr(0xE9) + "n = 20, Wilcoxon signed-rank, d 0.4; and = 9", 200, 3, False]),
    ("size_entry", ["  n = 20," + chr(9) + "sign   test," + chr(10) + " d .45  " + chr(0xA0), 200, 3, False]),
    ("size_entry", ["a t-test with n = 20", 10000, 20261203, False]),
    ("size_entry", ["", 10000, 20261203, False]),
]


def power_pins():
    out = []
    for fn, args in POWER_CALLS:
        try:
            res = getattr(S, fn)(*args)
            if fn == "size_entry":
                res = {"sizing": res, "freeze_problem": S.freeze_problem(res)}
            out.append({"function": fn, "args": args, "result": finite_view(res)})
        except (OverflowError, ZeroDivisionError) as e:
            out.append({"function": fn, "args": args, "error": str(e)})
    return {"schema": "mg.stats.r7.pins.power/1", "generator": "tests/r6/stats/r7/make_pins.py", "calls": out}


def multiverse_synthetic():
    """MG-904 edge tables (dev inputs): first_seed with missing seeds, cluster_percentile with min_clusters below and
    above, a specification without a usable unit, all-equal estimates, numeric units and clusters."""
    rows = [{"unit": "a", "seed": 3, "status": "ok", "values": {"v": 5.0}, "cluster": "k1"},
            {"unit": "a", "seed": 1, "status": "technical_failure", "values": {"v": None}, "cluster": "k1"},
            {"unit": "a", "seed": 2, "status": "ok", "values": {"v": 9.0}, "cluster": "k1"},
            {"unit": "b", "seed": 2, "status": "ok", "values": {"v": None}, "cluster": "k2"},
            {"unit": "b", "seed": 4, "status": "ok", "values": {"v": -1.0}, "cluster": "k2"},
            {"unit": "c", "status": "ok", "values": {"v": 4.0}},
            {"unit": "c", "status": "ok", "values": {"v": 6.0}},
            {"unit": 7, "seed": 1.5, "status": "ok", "values": {"v": 2}, "cluster": None},
            {"unit": "d", "seed": 1, "status": "ok", "values": {"v": 0.0}, "cluster": "k2"}]
    dims = [{"name": "aggregation", "options": ["seed_mean", "first_seed", "seed_median"], "preregistered": "seed_mean"},
            {"name": "interval", "options": ["percentile", "cluster_percentile", "bca"], "preregistered": "percentile"},
            {"name": "zeros", "options": ["drop", "pratt"], "preregistered": "pratt"},
            {"name": "unknown", "options": ["exclude", "pessimistic", "incomparable"], "preregistered": "exclude"},
            {"name": "exclusions", "options": ["as_registered", "failures_as_failures"], "preregistered": "as_registered"}]
    base = {"schema": "mg.multiverse.declaration/1", "entry": "E-planted", "primary": "P9", "raw": "raw.json",
            "raw_sha256": "0" * 64, "resamples": 99, "failure_value": -7}
    empty = [{"unit": "z", "status": "technical_failure", "values": {"v": None}},
             {"unit": "y", "status": "ok", "values": {"v": None}}]
    flat = [{"unit": "u%d" % i, "seed": 1, "status": "ok", "values": {"v": 2.0}} for i in range(5)]
    return [
        ("d1_min_clusters_above", dict(base, dimensions=dims, min_clusters=12), rows, 1.0),
        ("d1_min_clusters_below", dict(base, dimensions=dims, min_clusters=2), rows, -0.5),
        ("no_usable_unit", dict(base, dimensions=[dims[3], dims[4]], resamples=50), empty, 1),
        ("all_equal", dict(base, dimensions=[{"name": "test", "options": ["wilcoxon", "sign", "permutation"],
                                              "preregistered": "sign"}], resamples=40), flat, 2.0),
        ("unicode_names", dict(base, entry="E-é", primary="P_ü.1", dimensions=[dims[0]], resamples=30), rows, 0.0),
    ]


def multiverse_pins():
    """MG-904: sha256 of json.dumps(specification_curve, indent=2, sort_keys=True) and of curve_svg for every planted case
    of multiverse_reference.json (the declaration as stored, frozen from the case) and the synthetic tables above."""
    ref = json.loads((ROOT / "tests" / "r6" / "stats" / "multiverse_reference.json").read_text(encoding="utf-8"))
    out = []

    def pin(name, decl, rows, frozen, inline):
        curve = S.specification_curve(decl, rows, frozen)
        item = {"name": name, "frozen_estimate": frozen, "problems": S.validate_multiverse(decl, rows),
                "curve_sha256": hashlib.sha256(json.dumps(curve, indent=2, sort_keys=True).encode("utf-8")).hexdigest(),
                "svg_sha256": hashlib.sha256(S.curve_svg(curve).encode("utf-8")).hexdigest(),
                "label": curve["summary"]["label"], "n": curve["summary"]["n"], "sampled": curve["sampled"]}
        if inline:
            item.update(declaration=decl, rows=rows)
        out.append(item)
    for name, case in ref["cases"].items():
        pin(name, case["declaration"], case["raw"]["rows"], case["frozen_estimate"], False)
    for name, decl, rows, frozen in multiverse_synthetic():
        pin(name, decl, rows, frozen, True)
    return {"schema": "mg.stats.r7.pins.multiverse/1", "generator": "tests/r6/stats/r7/make_pins.py",
            "reference": "tests/r6/stats/multiverse_reference.json", "cases": out}


def all_pins():
    return {"math.json": math_pins(), "sum.json": sum_pins(), "repr.json": repr_pins(), "rng.json": rng_pins(),
            "draw_order.json": draw_order_pins(), "power.json": power_pins(), "multiverse.json": multiverse_pins()}


def text(doc):
    return json.dumps(doc, indent=1, sort_keys=True) + "\n"


def main(argv):
    pins = all_pins()
    if "--write" in argv:
        PINS.mkdir(exist_ok=True)
        for name, doc in pins.items():
            (PINS / name).write_bytes(text(doc).encode("utf-8"))
        print("make_pins: wrote %d files" % len(pins))
        return 0
    stale = [n for n, d in pins.items()  # parsed comparison: a checkout's line endings do not matter
             if not (PINS / n).is_file() or json.loads((PINS / n).read_text(encoding="utf-8")) != json.loads(text(d))]
    for n in stale:
        print("error: pin %s differs from the oracle (regenerate with --write)" % n)
    if not stale:
        print("make_pins: OK (%d pin files equal to stats.py)" % len(pins))
    return 1 if stale else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
