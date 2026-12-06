"""governance.r6_construct_stats and governance.r6_mtmm_stats (MG-718, R6-146): the construct-validity section of
scripts/experiments/stats.py against the hand-computed values of tests/r6/metamorphic/stats/expected.json.

  python -I tests/r6/stats/test_construct_stats.py --part construct|mtmm [--evidence FILE]

construct: known-groups AUC and Cliff's delta, monotonicity (rho, violations, dead zones), Jacobi eigenvalues (1e-9),
the effective number on identical and independent metrics, average linkage, pairwise deletion and exclusions, the
studio levels and matrix readers, the effective-number interval (songs, deterministic). mtmm: the multitrait-
multimethod summary and song means. Both: one definition of every package function under scripts/experiments/ (a
planted copy is reported) and no resampling loop of the toolkit's own. Offline.
"""
import ast
import json
import math
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
EXP = ROOT / "scripts" / "experiments"
sys.path.insert(0, str(EXP))  # python -I leaves the script directory off sys.path
import stats as S  # noqa: E402

E = json.loads((ROOT / "tests" / "r6" / "metamorphic" / "stats" / "expected.json").read_text(encoding="utf-8"))
TOL = 1e-9
R = 200  # resamples for the interval checks (the values under test are point values)
failures, notes = [], {}


def check(ok, what):
    if not ok:
        failures.append(what)
        print("FAIL", what)


def near(a, b, tol=TOL):
    return a is not None and b is not None and abs(a - b) <= tol


def table_of(songs, columns):
    return {m: dict(zip(songs, vals)) for m, vals in columns.items()}


def part_construct():
    kg = E["known_groups"]
    groups = [(s, h, lo) for s, h, lo in kg["groups"]]
    pooled_h = [v for _, h, _ in groups for v in h]
    pooled_l = [v for _, _, lo in groups for v in lo]
    check(near(S.auc_mann_whitney(pooled_h, pooled_l), kg["auc"]), "AUC")
    check(near(S.cliffs_delta(pooled_h, pooled_l), kg["cliffs_delta"]), "Cliff's delta")
    row = S.known_groups(groups, resamples=R)
    check(near(row["auc"]["estimate"], kg["auc"]) and near(row["cliffs_delta"]["estimate"], kg["cliffs_delta"]),
          f"known_groups estimates {row}")
    check(row["n_songs"] == kg["n_songs"] and row["auc"]["n_clusters"] == kg["n_songs"]
          and row["auc"]["n_units"] == kg["n_units"], f"known_groups counts {row}")
    lo, hi = row["auc"]["interval"]
    check(0.0 <= lo <= hi <= 1.0, f"AUC interval {row['auc']['interval']}")
    t = E["known_groups_ties"]
    check(near(S.auc_mann_whitney(t["groups"][0][1], t["groups"][0][2]), t["auc"])
          and near(S.cliffs_delta(t["groups"][0][1], t["groups"][0][2]), t["cliffs_delta"]), "all ties")
    one = S.known_groups([("A", [3], [1])], resamples=R)
    check("not estimable" in one["auc"].get("reason", ""), "one song: interval not estimable")

    m = E["monotonicity"]
    res = S.monotonicity([tuple(r) for r in m["rows"]], m["direction"], resamples=R)
    p = m["rho_parts"]
    check(near(res["rho"]["estimate"], p["numerator"] / math.sqrt(p["sx2"] * p["sy2"])), f"rho {res['rho']}")
    check(res["violations"] == m["violations"] and res["violation_pairs"] == m["violation_pairs"], f"violations {res}")
    check(res["dead_zones"] == m["dead_zones"], f"dead zones {res['dead_zones']}")
    check(res["rho"]["n_clusters"] == 3 and res["n_songs"] == 3, "monotonicity counts")
    flip = S.monotonicity([tuple(r) for r in m["rows"]], -1, resamples=R)
    check(flip["violations"] == 5, f"direction -1 counts the rises: {flip['violations']}")
    c = E["monotonicity_constant"]
    res = S.monotonicity([tuple(r) for r in c["rows"]], 1, resamples=R)
    check(math.isnan(res["rho"]["estimate"]) and "not estimable" in res["rho"].get("reason", "")
          and res["dead_zones"] == c["dead_zones"] and res["violations"] == c["violations"], f"constant metric {res}")
    check(near(S.auc_mann_whitney([2, 2], [2, 2]), 0.5) and near(S.cliffs_delta([2, 2], [2, 2]), 0.0), "constant AUC")

    for case in E["eigen"]:
        got = S.jacobi_eigenvalues(case["matrix"])
        want = case.get("eigenvalues") or [3 + math.sqrt(3), 3.0, 3 - math.sqrt(3)]
        check(all(near(a, b) for a, b in zip(got, want)) and len(got) == len(want), f"eigen {got} != {want}")

    i = E["identical"]
    tab = {f"m{k}": dict(zip([f"s{j}" for j in range(len(i["values"]))], i["values"])) for k in range(i["k"])}
    mat = S.correlation_matrix(tab)
    en = S.effective_number(mat["metrics"], mat["rho"])
    check(near(en["participation_ratio"], i["participation_ratio"]) and en["kaiser"] == i["kaiser"]
          and en["clusters_08"] == i["clusters_08"], f"identical metrics {en}")
    ind = E["independent"]
    mat = S.correlation_matrix(table_of(ind["songs"], ind["columns"]))
    en = S.effective_number(mat["metrics"], mat["rho"])
    check(near(en["participation_ratio"], ind["participation_ratio"]) and en["kaiser"] == ind["kaiser"]
          and en["clusters_08"] == ind["clusters_08"], f"independent metrics {en}")
    notes["effective_number"] = {"identical": 1.0, "independent": en["participation_ratio"]}

    lk = E["linkage"]
    merges = S.average_linkage(lk["names"], lk["rho"])
    check(len(merges) == 2 and all(a == ea and b == eb and near(h, eh) for (a, b, h), (ea, eb, eh)
                                   in zip(merges, lk["merges"])), f"linkage {merges}")
    check([list(g) for g in S.clusters_at(lk["names"], lk["rho"])] == lk["clusters_08"], "clusters at 0.8")
    en = S.effective_number(lk["names"], lk["rho"])
    pp = lk["participation_ratio_parts"]
    check(near(en["participation_ratio"], pp["trace"] ** 2 / pp["frobenius2"]) and en["kaiser"] == lk["kaiser"],
          f"linkage table effective number {en}")

    d = E["deletion"]
    mat = S.correlation_matrix(d["table"], with_pearson=True)
    check(mat["metrics"] == d["metrics"] and mat["n"][0][1] == d["n_m1_m2"] and near(mat["rho"][0][1], d["rho_m1_m2"]),
          f"pairwise deletion {mat}")
    check({x["metric"]: x["reason"] for x in mat["excluded"]} == d["excluded"], f"exclusions {mat['excluded']}")
    check(near(mat["pearson"][0][1], 0.6), "Pearson secondary (ranks equal values here)")

    lv = E["levels_doc"]
    check([list(r) for r in S.levels_rows([lv["doc"]], "repetition", "m.a")] == lv["rows"], "levels reader")
    md = E["matrix_docs"]
    check(S.matrix_table(md["docs"]) == md["table"], f"matrix reader {S.matrix_table(md['docs'])}")

    tab = table_of(ind["songs"], ind["columns"])
    a, b = S.effective_number_ci(tab, resamples=R), S.effective_number_ci(tab, resamples=R)
    check(a == b and a["n_clusters"] == 7 and near(a["estimate"], 3.0), f"effective number interval {a}")
    notes["effective_number_ci"] = a["interval"]


def part_mtmm():
    t = E["mtmm"]
    out = S.mtmm(table_of(t["songs"], t["columns"]), t["traits"], t["methods"])
    check(near(out["convergent_mean"], t["convergent_mean"]) and near(out["htmm_mean"], t["htmm_mean"])
          and near(out["hthm_mean"], t["hthm_mean"]), f"MTMM means {out}")
    crit = out["criteria"]
    for k, (passed, total) in t["criteria"].items():
        check(crit[k]["passed"] == passed and crit[k]["total"] == total, f"criterion {k}: {crit[k]}")
    check("not_estimable" in crit["c4"], f"criterion 4 with two traits: {crit['c4']}")
    # three traits: criterion 4 estimable (two method blocks, three trait pairs)
    cols = dict(t["columns"], C1=[2, 3, 5, 1, 4], C2=[2, 3, 4, 1, 5])
    traits, methods = dict(t["traits"], C1="C", C2="C"), dict(t["methods"], C1="m1", C2="m2")
    three = S.mtmm(table_of(t["songs"], cols), traits, methods)
    check("mean_rho" in three["criteria"]["c4"] and three["counts"]["convergent"] == 3, f"three traits {three}")
    # a failing convergent value is counted, not hidden
    bad = dict(t["columns"], A2=[5, 4, 3, 2, 1])
    fail = S.mtmm(table_of(t["songs"], bad), t["traits"], t["methods"])
    check(fail["criteria"]["c1"]["passed"] == 1, f"negative convergent counted: {fail['criteria']}")
    sm = E["song_means"]
    check(S.song_means(sm["records"]) == sm["expected"], f"song means {S.song_means(sm['records'])}")
    notes["mtmm"] = {k: out[k] for k in ("convergent_mean", "htmm_mean", "hthm_mean")}


def duplicates(root):
    """Package function names (entry points aside) defined again anywhere under root."""
    top = {n.name for n in ast.parse((root / "stats.py").read_text(encoding="utf-8")).body
           if isinstance(n, ast.FunctionDef) and n.name != "main" and not n.name.endswith("_main")}
    out = []
    for p in sorted(root.rglob("*.py")):
        if p.name == "stats.py" and p.parent == root:
            continue
        for n in ast.walk(ast.parse(p.read_text(encoding="utf-8"))):
            if isinstance(n, ast.FunctionDef) and n.name in top:
                out.append(f"{p.relative_to(root).as_posix()}:{n.name}")
    return out


def part_definitions():
    dup = duplicates(EXP)
    check(not dup, f"package functions defined twice: {dup}")
    with tempfile.TemporaryDirectory() as tmp:
        t = Path(tmp)
        (t / "stats.py").write_text((EXP / "stats.py").read_text(encoding="utf-8"), encoding="utf-8")
        (t / "other.py").write_text("def cliffs_delta(a, b):\n    return 0.0\n", encoding="utf-8")
        check(duplicates(t) == ["other.py:cliffs_delta"], f"planted duplicate not reported: {duplicates(t)}")
    src = (EXP / "stats.py").read_text(encoding="utf-8")
    section = src[src.index("# Construct validity (MG-718"):src.index("def levels_rows")]
    check("cluster_bootstrap_ci(" in section and "spearman(" in section, "toolkit calls the package resampling")
    check("RandomStream(" not in section and "_draw(" not in section and "random." not in section,
          "toolkit has no resampling loop of its own")


def main(argv):
    part = argv[argv.index("--part") + 1] if "--part" in argv else "construct"
    evidence = Path(argv[argv.index("--evidence") + 1]) if "--evidence" in argv else None
    name = {"construct": "r6_construct_stats", "mtmm": "r6_mtmm_stats"}.get(part)
    if name is None:
        print(f"error: unknown part {part!r}", file=sys.stderr)
        return 2
    (part_construct if part == "construct" else part_mtmm)()
    part_definitions()
    if evidence:
        evidence.parent.mkdir(parents=True, exist_ok=True)
        evidence.write_text(json.dumps({"test": f"governance.{name}", "failures": failures, "notes": notes},
                                       indent=2, sort_keys=True) + "\n", encoding="utf-8")
    if failures:
        print(f"{name}: FAILED ({len(failures)})")
        return 1
    print(f"{name}: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
