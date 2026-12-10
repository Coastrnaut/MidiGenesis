# MG-1083e disposition of the tests/r6/stats assertion sites

Counting rule (clarify Q2): one site per source line holding a `check(` call (the files' own counter) or an
`assert` statement. Subject is judged from the enclosing function (the smallest `def` holding the line): a function
that runs freeze.py, evidence.py, the runner, plant.py, the stats.py command line or a subprocess is "pipeline"; one
that builds an independent reference without calling stats.py is "test-side reference"; every other is stats.py in
process. Every file imports scripts/experiments/stats.py in-process, so every file stays whole in Python under lead rule
T4 (2026-12-07) and CLAUDE.md (stats parity oracle until governance.r6_stats_parity covers every method). No site has a
subject outside retained Python or the oracle's own reference data, so no site is routed "converted" (research R1).

| file | sites | kept-T4 | retires-with-MG-1084 | converted |
|---|---|---|---|---|
| test_construct_stats.py | 36 | 32 | 4 | 0 |
| test_effects.py | 29 | 18 | 11 | 0 |
| test_multiplicity.py | 28 | 0 | 28 | 0 |
| test_multiverse.py | 41 | 17 | 24 | 0 |
| test_null_wording.py | 11 | 0 | 11 | 0 |
| test_power.py | 17 | 8 | 9 | 0 |
| test_tost.py | 19 | 19 | 0 | 0 |
| test_validation.py | 25 | 0 | 25 | 0 |
| total | 206 | 94 | 112 | 0 |

Helpers: power_reference.py (writes power_reference.json, read by test_power.py) and stats_reference.py (writes
tests/r6/stats/reference/*.json, read by test_validation.py) import nothing from scripts/experiments; they are the
independent expected-value sources of the oracle tests and stay with them (kept-T4). Retires-with-MG-1084 sites are
inside files that also import stats.py in-process; they leave when freeze.py, evidence.py and the runner retire
(MG-1084), which must first retarget or drop these sites (open item for MG-1084).

| file | line | assertion | enclosing function | subject | route |
|---|---|---|---|---|---|
| test_construct_stats.py | 50 | `check(near(S.auc_mann_whitney(pooled_h, pooled_l), kg["auc"]), "AUC")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 51 | `check(near(S.cliffs_delta(pooled_h, pooled_l), kg["cliffs_delta"]), "Cliff's delta")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 53 | `check(near(row["auc"]["estimate"], kg["auc"]) and near(row["cliffs_delta"]["estimate"], kg["cliffs_delta"]),` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 55 | `check(row["n_songs"] == kg["n_songs"] and row["auc"]["n_clusters"] == kg["n_songs"]` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 58 | `check(0.0 <= lo <= hi <= 1.0, f"AUC interval {row['auc']['interval']}")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 60 | `check(near(S.auc_mann_whitney(t["groups"][0][1], t["groups"][0][2]), t["auc"])` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 63 | `check("not estimable" in one["auc"].get("reason", ""), "one song: interval not estimable")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 68 | `check(near(res["rho"]["estimate"], p["numerator"] / math.sqrt(p["sx2"] * p["sy2"])), f"rho {res['rho']}")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 69 | `check(res["violations"] == m["violations"] and res["violation_pairs"] == m["violation_pairs"], f"violations {r` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 70 | `check(res["dead_zones"] == m["dead_zones"], f"dead zones {res['dead_zones']}")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 71 | `check(res["rho"]["n_clusters"] == 3 and res["n_songs"] == 3, "monotonicity counts")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 73 | `check(flip["violations"] == 5, f"direction -1 counts the rises: {flip['violations']}")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 76 | `check(math.isnan(res["rho"]["estimate"]) and "not estimable" in res["rho"].get("reason", "")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 78 | `check(near(S.auc_mann_whitney([2, 2], [2, 2]), 0.5) and near(S.cliffs_delta([2, 2], [2, 2]), 0.0), "constant A` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 83 | `check(all(near(a, b) for a, b in zip(got, want)) and len(got) == len(want), f"eigen {got} != {want}")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 89 | `check(near(en["participation_ratio"], i["participation_ratio"]) and en["kaiser"] == i["kaiser"]` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 94 | `check(near(en["participation_ratio"], ind["participation_ratio"]) and en["kaiser"] == ind["kaiser"]` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 100 | `check(len(merges) == 2 and all(a == ea and b == eb and near(h, eh) for (a, b, h), (ea, eb, eh)` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 102 | `check([list(g) for g in S.clusters_at(lk["names"], lk["rho"])] == lk["clusters_08"], "clusters at 0.8")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 105 | `check(near(en["participation_ratio"], pp["trace"] ** 2 / pp["frobenius2"]) and en["kaiser"] == lk["kaiser"],` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 110 | `check(mat["metrics"] == d["metrics"] and mat["n"][0][1] == d["n_m1_m2"] and near(mat["rho"][0][1], d["rho_m1_m` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 112 | `check({x["metric"]: x["reason"] for x in mat["excluded"]} == d["excluded"], f"exclusions {mat['excluded']}")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 113 | `check(near(mat["pearson"][0][1], 0.6), "Pearson secondary (ranks equal values here)")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 116 | `check([list(r) for r in S.levels_rows([lv["doc"]], "repetition", "m.a")] == lv["rows"], "levels reader")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 118 | `check(S.matrix_table(md["docs"]) == md["table"], f"matrix reader {S.matrix_table(md['docs'])}")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 122 | `check(a == b and a["n_clusters"] == 7 and near(a["estimate"], 3.0), f"effective number interval {a}")` | part_construct | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 129 | `check(near(out["convergent_mean"], t["convergent_mean"]) and near(out["htmm_mean"], t["htmm_mean"])` | part_mtmm | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 133 | `check(crit[k]["passed"] == passed and crit[k]["total"] == total, f"criterion {k}: {crit[k]}")` | part_mtmm | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 134 | `check("not_estimable" in crit["c4"], f"criterion 4 with two traits: {crit['c4']}")` | part_mtmm | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 139 | `check("mean_rho" in three["criteria"]["c4"] and three["counts"]["convergent"] == 3, f"three traits {three}")` | part_mtmm | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 143 | `check(fail["criteria"]["c1"]["passed"] == 1, f"negative convergent counted: {fail['criteria']}")` | part_mtmm | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 145 | `check(S.song_means(sm["records"]) == sm["expected"], f"song means {S.song_means(sm['records'])}")` | part_mtmm | stats.py (in-process) | kept-T4 |
| test_construct_stats.py | 165 | `check(not dup, f"package functions defined twice: {dup}")` | part_definitions | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_construct_stats.py | 170 | `check(duplicates(t) == ["other.py:cliffs_delta"], f"planted duplicate not reported: {duplicates(t)}")` | part_definitions | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_construct_stats.py | 173 | `check("cluster_bootstrap_ci(" in section and "spearman(" in section, "toolkit calls the package resampling")` | part_definitions | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_construct_stats.py | 174 | `check("RandomStream(" not in section and "_draw(" not in section and "random." not in section,` | part_definitions | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_effects.py | 105 | `check(got == [c["low"], c["high"]], f"Newcombe Table II {c}: got {got}")` | published | stats.py (in-process) | kept-T4 |
| test_effects.py | 108 | `check(round(r["estimate"], 2) == t["icc"], f"Shrout-Fleiss ICC(1,1): {r['estimate']}")` | published | stats.py (in-process) | kept-T4 |
| test_effects.py | 116 | `check(near(r["estimate"], h_median(walsh)) and r["zeros"] == 2, f"paired Hodges-Lehmann: {r}")` | hand | stats.py (in-process) | kept-T4 |
| test_effects.py | 119 | `check(near(r["estimate"], h_median([a - b for a in x for b in y])), f"two-sample Hodges-Lehmann: {r}")` | hand | stats.py (in-process) | kept-T4 |
| test_effects.py | 121 | `check(near(r["estimate"], h_rank_biserial(d)) and r["zeros"] == 2, f"rank-biserial: {r}")` | hand | stats.py (in-process) | kept-T4 |
| test_effects.py | 132 | `check(near(r["estimate"], p1 - p2) and near(r["interval"][0], max(-1, lo)) and` | hand | stats.py (in-process) | kept-T4 |
| test_effects.py | 136 | `check(abs(h_tail_ge(k, n, lo) - 0.025) < 1e-9 and abs(1 - h_tail_ge(k + 1, n, hi) - 0.025) < 1e-9,` | hand | stats.py (in-process) | kept-T4 |
| test_effects.py | 138 | `check(near(S.clopper_pearson(0, 20)[1], 1 - 0.025 ** (1 / 20)) and` | hand | stats.py (in-process) | kept-T4 |
| test_effects.py | 142 | `check(near(r["estimate"], 2.5) and near(r["interval"][0], lo / (1 - lo)) and near(r["interval"][1], hi / (1 - ` | hand | stats.py (in-process) | kept-T4 |
| test_effects.py | 146 | `check(near(r["estimate"], h_kendall(xs, ys)), f"Kendall tau-b: {r}")` | hand | stats.py (in-process) | kept-T4 |
| test_effects.py | 149 | `check(r["interval"] == [old["low"], old["high"]] and r["undefined"] == old["undefined"],` | hand | stats.py (in-process) | kept-T4 |
| test_effects.py | 153 | `check(rb["interval"] == [old["low"], old["high"]], "rank-biserial row interval differs from bootstrap_rank_bis` | hand | stats.py (in-process) | kept-T4 |
| test_effects.py | 156 | `check(near(r["estimate"], h_icc1(g)), f"unbalanced ICC(1): {r}")` | hand | stats.py (in-process) | kept-T4 |
| test_effects.py | 167 | `check(wa > wb and a["n_units"] == 80 and a["n_clusters"] == 8 and b["n_clusters"] == 80,` | clustered | stats.py (in-process) | kept-T4 |
| test_effects.py | 171 | `check(one["interval"] == S.percentile_bootstrap_ci(u, resamples=R)["interval"],` | clustered | stats.py (in-process) | kept-T4 |
| test_effects.py | 174 | `check(r["zeros"] == 2 and r["method"] == "cluster_bootstrap_ci" and r["n_clusters"] == 3,` | clustered | stats.py (in-process) | kept-T4 |
| test_effects.py | 181 | `check(r["method"] == "bca_ci (sensitivity only)" and "bias" in r and "acceleration" in r and` | sensitivity_and_edges | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_effects.py | 185 | `check(not named, f"entries naming BCa or a Newcombe interval as a method: {named}")` | sensitivity_and_edges | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_effects.py | 187 | `check(math.isnan(e["estimate"]) and e["n_units"] == 0 and e.get("reason"), f"no units: {e}")` | sensitivity_and_edges | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_effects.py | 189 | `check(z["estimate"] == 0.0 and z["zeros"] == 3 and z["interval"] == [0.0, 0.0], f"all zeros: {z}")` | sensitivity_and_edges | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_effects.py | 191 | `check(math.isnan(m["estimate"]) and m.get("reason"), f"b = c = 0: {m}")` | sensitivity_and_edges | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_effects.py | 193 | `check(math.isinf(m["estimate"]) and math.isinf(m["interval"][1]), f"c = 0: {m}")` | sensitivity_and_edges | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_effects.py | 195 | `check(m["estimate"] == 0.0 and m["interval"][0] == 0.0, f"b = 0: {m}")` | sensitivity_and_edges | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_effects.py | 197 | `check(c["undefined"] > 0, f"constant side resamples not counted: {c}")` | sensitivity_and_edges | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_effects.py | 199 | `check(math.isnan(i["estimate"]) and i.get("reason"), f"ICC(1) with one cluster: {i}")` | sensitivity_and_edges | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_effects.py | 201 | `check(neg["estimate"] < 0, f"negative ICC(1) truncated: {neg}")` | sensitivity_and_edges | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_effects.py | 205 | `check(p["resamples"].default == 10000 and p["seed"].default == 20261203 and p["level"].default == 0.95,` | sensitivity_and_edges | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_effects.py | 211 | `check(not bad, f"rows without the eight fields: {bad}")` | fields | stats.py (in-process) | kept-T4 |
| test_effects.py | 213 | `check(rb and all(isinstance(r["zeros"], int) for r in rb), "a rank-biserial row without its zero count")` | fields | stats.py (in-process) | kept-T4 |
| test_multiplicity.py | 76 | `check(freeze.read_text_lf(ROOT / freeze.REGISTRY) == text, "committed registry does not regenerate byte-identi` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 78 | `check(rec.get("sha256") == freeze.sha256_text(text), f"registry sha256 not recorded in frozen.json: {rec}")` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 79 | `check(freeze.check(ROOT) == [], f"freeze --check on the repository: {freeze.check(ROOT)}")` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 84 | `check(homes == [e.family] and e.family in e.moves, f"{e.id}: primary in {homes}, family {e.family}, "` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 87 | `check(not others, f"non-contrast entries with registry keys: {others}")` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 88 | `check(all(f.startswith(("E", "C")) for f in reg["families"]), "family id outside Cxx-Rn / Exx:exploratory")` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 94 | `check(freeze.check(r) == [], f"planted root does not check clean: {freeze.check(r)}")` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 101 | `check(any("never hand-edited" in p for p in probs), f"hand-edited registry not refused: {probs}")` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 103 | `check(run.returncode == 7 and "freeze_mismatch" in run.stdout, f"runner accepted an edited registry: "` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 113 | `check(any("no deviation entry" in p for p in probs), f"changed registry without deviation accepted: {probs}")` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 115 | `check(code == 7, f"freeze --write accepted a changed registry without deviation: {code} {msgs}")` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 119 | `check(freeze.check(r) == [], f"deviation naming the current hash not accepted: {freeze.check(r)}")` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 121 | `check(code == 0, f"freeze --write with a deviation entry refused: {msgs}")` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 127 | `check(code == 7 and "E98" in refused[what] and why in refused[what],` | part_registry | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 179 | `check(probs == [], f"{what}: refused {probs}")` | part_unregistered | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 181 | `check(any(want in p for p in probs), f"{what}: want '{want}', got {probs}")` | part_unregistered | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 182 | `check(freeze.result_p_problems({"outcome": "null", "primary": {"p_raw": None}}, census, reg) == [],` | part_unregistered | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 192 | `check(run.returncode == 5 and res.get("outcome") == "not_run" and "primary.details.p_value" in` | part_unregistered | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 228 | `check(code == 0, f"second entry of C94-R1 not frozen: {msgs}")` | part_claim_families | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 231 | `check(fam.get("members") == ["E94.primary", "E98.primary"], f"C94-R1 members: {fam}")` | part_claim_families | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 233 | `check([r["adjusted_p"] for r in adj] == [0.02, 0.04], f"two-entry family not adjusted with m = 2: {adj}")` | part_claim_families | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 236 | `check(missing[1] == {"id": "E98.primary", "p": 1.0, "run": False, "adjusted_p": 1.0, "rejected": False}` | part_claim_families | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 242 | `check(ex["correction"] == "bh" and ex["kind"] == "exploratory" and same(ex["rows"], *bh_brute(ps, 0.05)),` | part_claim_families | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 247 | `check([r["adjusted_p"] for r in h] == [0.03, 0.06, 0.06, 0.02] and [r["rejected"] for r in h] ==` | part_claim_families | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 254 | `check([r["rejected"] for r in b] == [True] * 4 + [False] * 11, f"BH 1995 example: {b}")` | part_claim_families | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 262 | `check(diffs == 0, f"{diffs} differences from the brute-force definitions")` | part_claim_families | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 269 | `check(defs == {"holm": ["scripts/experiments/stats.py"], "bh": ["scripts/experiments/stats.py"]},` | part_claim_families | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiplicity.py | 273 | `check(not re.search(r"\b(?:holm\|bh\|adjust_families)\s*\(", code), f"{src} calls Holm or BH")` | part_claim_families | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 88 | `check(st["n"] == 4 and abs(st["p_two_sided"] - 10 / 16) < 1e-12, f"sign_test drop {st}")` | check_tests | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 90 | `check(sp["positive"] == 4 and sp["negative"] == 3 and abs(sp["p_two_sided"] - 1.0) < 1e-12, f"sign_test pratt ` | check_tests | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 92 | `check(abs(pt["p_two_sided"] - 6 / 16) < 1e-12 and pt["exact"], f"permutation_test exact {pt}")` | check_tests | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 94 | `check(not big["exact"] and abs(big["p_two_sided"] - 1 / 1000) < 1e-12, f"permutation_test sampled {big}")` | check_tests | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 96 | `check(w["w_plus"] == 13.0 and w["w_minus"] == 5.0 and w["zeros"] == 2, f"pratt ranks {w}")` | check_tests | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 98 | `check(abs(w["p_greater"] - 4 / 16) < 1e-12, f"pratt exact p {w}")` | check_tests | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 100 | `check(d["w_plus"] == 7.0 and d["zeros"] == 2, f"default zero method unchanged {d}")` | check_tests | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 101 | `check([S.robustness_label(x) for x in (0.9, 0.8999, 0.5, 0.4999)] == ["robust", "mixed", "mixed", "fragile"],` | check_tests | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 113 | `check(code == 0, f"{name}: exit {code} {err}")` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 119 | `check(new == [f"{name}/multiverse-P1.json", f"{name}/multiverse-P1.svg"] and not changed,` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 125 | `check(s["label"] == case["expected_label"], f"{name}: label {s['label']} != {case['expected_label']}")` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 126 | `check(abs(s["same_sign_share"] - case["expected_same_sign_share"]) < 1e-12, f"{name}: share {s}")` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 127 | `check(s["n"] == case["expected_n"] and not curve["sampled"], f"{name}: n {s['n']}")` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 128 | `check(curve["frozen_estimate"] == case["frozen_estimate"] and curve["frozen_source"] == "result.json",` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 130 | `check(sum(x["preregistered"] for x in curve["specifications"]) == 1, f"{name}: one preregistered spec")` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 131 | `check(not any(k.startswith("p") and k != "primary" for k in curve) and "joint" not in json.dumps(s)` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 135 | `check(str(base) not in text and str(ROOT) not in text and ":\\\\" not in text, f"{name}: absolute path")` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 136 | `check((folder / "multiverse-P1.svg").read_text(encoding="utf-8").startswith("<svg "), f"{name}: svg")` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 138 | `check(s["label"] != "robust", "fragile labelled robust")` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 139 | `check(s["most_influential_dimension"] == "unknown", f"fragile: moving dimension {s}")` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 142 | `check(refs == ["ref_a", "ref_b"], f"reference recorded per specification {refs}")` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 146 | `check(code2 == 0 and tree(folder) == first, f"{name}: second run differs")` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 151 | `check(code == 0 and curve.get("summary", {}).get("label") == "fragile" and curve.get("frozen_source") == "decl` | check_labels | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 159 | `check(code == 0, f"large: exit {code} {err}")` | check_sampling | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 165 | `check(curve["sampled"] and curve["n_full"] == case["expected_n_full"] and len(specs) == case["expected_n"],` | check_sampling | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 167 | `check(sum(x["preregistered"] for x in specs) == 1, "large: preregistered specification kept")` | check_sampling | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 169 | `check(len(keys) == len(specs), "large: specifications repeated")` | check_sampling | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 175 | `check(code2 == 0 and (folder / "multiverse-P1.json").read_bytes() == a, "large: second run differs")` | check_sampling | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 180 | `check(kept == full and not sampled and len(full) == 6, "small factorial kept whole")` | check_sampling | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 186 | `check(sampled and len(kept) == 512 and {"a": "29", "b": "19"} in kept` | check_sampling | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 206 | `check(code == 2 and err.startswith("error:") and tree(base) == before, f"refusal {name}: exit {code} {err}")` | check_refusals | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 211 | `check(code == 2 and tree(base) == before and not (base / "elsewhere").exists(),` | check_refusals | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_multiverse.py | 232 | `check(r["n_units"] == 3 and r["estimate"] == 4.0, f"first_seed as registered {r}")` | check_d1 | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 235 | `check(r["estimate"] == -7.0, f"first_seed failures as failures {r}")  # median of (-7, -7, 4)` | check_d1 | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 237 | `check(r["estimate"] == 5.0, f"seed_mean unchanged {r}")  # median of (7, -1, 5)` | check_d1 | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 244 | `check(got["interval"] == [want[0], want[1]] and got["n_clusters"] == 8, f"cluster_percentile per unit {got}")` | check_d1 | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 248 | `check(got["interval"] == [want[0], want[1]] and got["n_clusters"] == 4, f"cluster_percentile clusters {got}")` | check_d1 | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 251 | `check(got["interval"] == [2.0, 2.0], f"cluster_percentile constant {got}")` | check_d1 | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 254 | `check(got["interval"] == [None, None] and "fewer than the validated 12" in got.get("interval_reason", "")` | check_d1 | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 260 | `check(S.validate_multiverse(dict(decl, min_clusters=12), single) == [], "D1 levels accepted")` | check_d1 | stats.py (in-process) | kept-T4 |
| test_multiverse.py | 261 | `check(any("min_clusters" in x for x in S.validate_multiverse(decl, single)), "min_clusters 0 refused")` | check_d1 | stats.py (in-process) | kept-T4 |
| test_null_wording.py | 70 | `check(got == sorted(want), f"{name}: rules {got}, want {want}")` | planted | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_null_wording.py | 79 | `check(r.returncode == 0 and "- Outcome: null" in md, f"E90 dry run: exit {r.returncode}")` | runner_and_cli | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_null_wording.py | 80 | `check(wording_problems(md) == [], f"runner null result.md fails the guard: {wording_problems(md)}")` | runner_and_cli | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_null_wording.py | 81 | `check("- Equivalence margin: +/-0.2" in md and "MDE at the achieved n" in md,` | runner_and_cli | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_null_wording.py | 83 | `check("wording guard" not in dev, "runner recorded a wording deviation for its own null result")` | runner_and_cli | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_null_wording.py | 94 | `check(c.returncode == want, f"evidence.py wording ({label}) exit {c.returncode}, want {want}: {c.stdout}")` | runner_and_cli | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_null_wording.py | 96 | `check("bad.md:" in c.stdout and "overclaim" in c.stdout, "violation output names file, line and rule")` | runner_and_cli | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_null_wording.py | 110 | `check(len(line) == 1 and "equivalent within +/-0.2" in line[0] and "90% interval" in line[0]` | equivalence_block | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_null_wording.py | 112 | `check(wording_problems(md) == [], f"rendered equivalence result fails the guard: {wording_problems(md)}")` | equivalence_block | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_null_wording.py | 126 | `check(code == want, f"freeze ({label}) exit {code}, want {want}: {msgs}")` | freeze_margin | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_null_wording.py | 128 | `check(any("equivalence margin" in m and "E98" in m for m in msgs), f"refusal names entry: {msgs}")` | freeze_margin | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_power.py | 40 | `check(abs(got - want) <= tol, f"{what}: {got:.5f} vs reference {want:.5f} (tolerance {tol:.5f})")` | close | stats.py (in-process) | kept-T4 |
| test_power.py | 61 | `check(pinned.read_bytes().decode("utf-8").replace("\r\n", "\n") == regenerated,` | reference_cases | stats.py (in-process) | kept-T4 |
| test_power.py | 71 | `check(stats._wilcoxon_critical(c["n"], c["alpha"]) == c["critical"],` | reference_cases | stats.py (in-process) | kept-T4 |
| test_power.py | 93 | `check(False, f"unknown reference kind {k}")` | reference_cases | stats.py (in-process) | kept-T4 |
| test_power.py | 103 | `check(stats.newcombe_halfwidth(50, 0.3, 50, 0.3) > stats.wilson_halfwidth(50, 0.3),` | reference_cases | stats.py (in-process) | kept-T4 |
| test_power.py | 105 | `check(stats.spearman_halfwidth(100, 0.5) < stats.spearman_halfwidth(24, 0.5),` | reference_cases | stats.py (in-process) | kept-T4 |
| test_power.py | 110 | `check("cluster_size" not in s, f"a Holm 'm = 17' is not read as a cluster size: {s}")` | reference_cases | stats.py (in-process) | kept-T4 |
| test_power.py | 113 | `check(s.get("cluster_size") == 5 and s.get("effective_n") == 50 and s.get("icc") == 0.3,` | reference_cases | stats.py (in-process) | kept-T4 |
| test_power.py | 128 | `check(defs.get(t) == ["scripts/experiments/stats.py"], f"{t} defined once, in stats.py (found {defs.get(t)})")` | no_second_tests | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_power.py | 133 | `check(call in power_src, f"the power section calls {call[:-1]}")` | no_second_tests | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_power.py | 134 | `check("random.seed(" not in power_src and "random.random(" not in power_src,` | no_second_tests | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_power.py | 179 | `check(r.returncode == 0, f"stats.py E90 ({label}) exit {r.returncode}: {r.stderr.strip()}")` | cli_and_freeze | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_power.py | 183 | `check(s.get("kind") == "wilcoxon_signed_rank" and s.get("n") == 24, f"sized entry read: {s}")` | cli_and_freeze | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_power.py | 184 | `check(s.get("power", 0) >= 0.8 and s.get("n_for_power") is not None and s.get("mde") is not None,` | cli_and_freeze | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_power.py | 186 | `check("mc_se" in s, "simulated power carries its Monte Carlo SE")` | cli_and_freeze | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_power.py | 188 | `check(f.returncode == want_rc, f"freeze --write ({label}) exit {f.returncode}, want {want_rc}: {f.stdout.strip` | cli_and_freeze | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_power.py | 190 | `check("precision-only" in f.stdout, "the refusal names the precision-only label")` | cli_and_freeze | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_tost.py | 102 | `check(near(r["p_lower"], ge) and near(r["p_upper"], le) and near(r["p_tost"], max(ge, le)),` | paired_location | stats.py (in-process) | kept-T4 |
| test_tost.py | 104 | `check(near(r["p_difference"], two), f"paired difference p {r['p_difference']} vs {two}")` | paired_location | stats.py (in-process) | kept-T4 |
| test_tost.py | 107 | `check(all(near(x, y) for x, y in zip(r[key], want)), f"HL {key} {r[key]} vs {want}")` | paired_location | stats.py (in-process) | kept-T4 |
| test_tost.py | 109 | `check(len(walsh) == 55 and near(r["estimate"], walsh[27]),` | paired_location | stats.py (in-process) | kept-T4 |
| test_tost.py | 111 | `check(r["hl_order"] == 11, f"n = 10, 90%: C = 11 (P(T+ <= 10) = 0.042 <= 0.05 < P(T+ <= 11)), got {r['hl_order` | paired_location | stats.py (in-process) | kept-T4 |
| test_tost.py | 123 | `check(near(got["p_lower"], pl, 1e-12) and near(got["p_upper"], pu, 1e-12), f"{kind} TOST p {got}")` | correlation | stats.py (in-process) | kept-T4 |
| test_tost.py | 124 | `check(near(got["interval90"][0], math.tanh(z - z90 * se), 1e-12)` | correlation | stats.py (in-process) | kept-T4 |
| test_tost.py | 126 | `check(near(got["p_difference"], 2 * (1 - N.cdf(abs(z) / se)), 1e-12), f"{kind} difference p")` | correlation | stats.py (in-process) | kept-T4 |
| test_tost.py | 135 | `check(all(near(x, y) for x, y in zip(got[key], want)), f"hybrid {key} {got[key]} vs {want}")` | proportions | stats.py (in-process) | kept-T4 |
| test_tost.py | 136 | `check(got["equivalent"] == (-m < got["interval90"][0] and got["interval90"][1] < m), "hybrid equivalence")` | proportions | stats.py (in-process) | kept-T4 |
| test_tost.py | 141 | `check(all(near(x, y) for x, y in zip(got[key], want)), f"paired score {key} {got[key]} vs {want}")` | proportions | stats.py (in-process) | kept-T4 |
| test_tost.py | 154 | `check(r["outcome"] == want, f"label {want}: got {r['outcome']}")` | labels | stats.py (in-process) | kept-T4 |
| test_tost.py | 155 | `check(all(k in r for k in FIELDS), f"label {want}: missing fields {[k for k in FIELDS if k not in r]}")` | labels | stats.py (in-process) | kept-T4 |
| test_tost.py | 156 | `check(cases["inconclusive"]["interval90"] == [-math.inf, math.inf], "n = 4: no exact 90% HL limit (infinite)")` | labels | stats.py (in-process) | kept-T4 |
| test_tost.py | 164 | `check(False, f"margin {bad!r} accepted")` | edges | stats.py (in-process) | kept-T4 |
| test_tost.py | 169 | `check(False, "correlation margin 1 accepted")` | edges | stats.py (in-process) | kept-T4 |
| test_tost.py | 174 | `check(math.isnan(got["estimate"]) and got["outcome"] == "inconclusive" and got.get("reason"),` | edges | stats.py (in-process) | kept-T4 |
| test_tost.py | 177 | `check(math.isnan(got["estimate"]) and got["outcome"] == "inconclusive", f"empty arm: {got}")` | edges | stats.py (in-process) | kept-T4 |
| test_tost.py | 178 | `check(S.equivalence_outcome(False, False, 0.2) == "inconclusive", "outcome rule")` | edges | stats.py (in-process) | kept-T4 |
| test_validation.py | 58 | `check(False, f"{mid}: no reference file")` | part_reference | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 62 | `check(not bad, f"{mid}: {bad[:3]}")` | part_reference | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 63 | `check(doc["id"] == mid and doc["tolerance"] in S.TOLERANCE, f"{mid}: id or tolerance class wrong")` | part_reference | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 65 | `check(sorted(p.stem for p in REF_DIR.glob("*.json")) == sorted(S.VALIDATED_METHODS),` | part_reference | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 72 | `check(not imported & package, f"stats_reference.py imports from scripts/experiments: {sorted(imported & packag` | part_reference | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 74 | `check(code == 0, f"reference files differ from a fresh stats_reference.py run: {out[-400:]}")` | part_reference | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 81 | `check(bool(S.check_reference(copy.deepcopy(planted))), "planted wrong fisher_exact value not caught")` | part_reference | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 84 | `check(doc["methods"]["fisher_exact"]["status"] == "failed", "planted wrong value did not mark fisher_exact fai` | part_reference | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 94 | `check(got.get(key) == row.get(key), f"validated_methods.json {mid}.{key} = {got.get(key)!r}, "` | part_reference | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 96 | `check(got.get("oracle") == row["function"], f"validated_methods.json {mid}.oracle is not {row['function']}")` | part_reference | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 97 | `check(set(fresh["methods"]) == set(S.VALIDATED_METHODS), "methods file ids differ from VALIDATED_METHODS")` | part_reference | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 98 | `check(all(r["status"] == "validated" for r in fresh["methods"].values()),` | part_reference | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 111 | `check(ok, f"{script} failed: {out[-400:]}")` | part_reference | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 119 | `check(design == (S.SIM_SEED, S.SIM_REPS, S.SIM_RESAMPLES, S.SIM_CLUSTER_SIZE, S.COVERAGE_TARGET),` | part_simulation | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 121 | `check(rec["workers"] <= 4, "more than 4 worker processes")` | part_simulation | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 123 | `check(sorted(cells) == sorted((c["statistic"], c["icc"], c["k"]) for c in S.sim_cells()),` | part_simulation | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 128 | `check(len(c["hits"]) == rec["replications"] and set(c["hits"]) <= {"0", "1"}, f"cell {cell}: hit string")` | part_simulation | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 131 | `check(got == c["hits"][:SAMPLE], f"cell {cell}: re-run hits {got} != recorded {c['hits'][:SAMPLE]}")` | part_simulation | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 134 | `check(wgot == rec["wilson_d4"]["hits"][:SAMPLE], f"Wilson D4 re-run hits {wgot} differ")` | part_simulation | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 136 | `check(abs(cov - c["coverage"]) < 1e-12 and abs(se - math.sqrt(cov * (1 - cov) / len(c["hits"]))) < 1e-12` | part_simulation | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 140 | `check(k == rec["min_clusters"], f"min_clusters {rec['min_clusters']} != recomputed {k}")` | part_simulation | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 143 | `check(abs(wc - w["coverage"]) < 1e-12, "Wilson D4 coverage does not follow from its hits")` | part_simulation | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 144 | `check(w["flag"] == ("miscalibrated" if wc < S.COVERAGE_TARGET else "calibrated"), "Wilson D4 flag wrong")` | part_simulation | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 145 | `check(w["flag"] == "miscalibrated", f"case-level Wilson on the D4 shape not flagged (coverage {wc:.3f})")` | part_simulation | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
| test_validation.py | 148 | `check(methods["methods"]["cluster_bootstrap_ci"].get("min_clusters") == k,` | part_simulation | pipeline (freeze.py/evidence.py/runner/stats.py CLI) | retires-with-MG-1084 (file kept whole under T4) |
