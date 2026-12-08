# MG-979 assertion-map coverage at cac9854ca (T002 follow-up; a file check, no build)

Rule (MG-966): every line of the current old test_eNN.py with `expect(`, `assert ` or `check(` is a site. Listed: sites whose current line number is not in the map's old-line column. The maps cite the lines of the main revision each conversion read, so a listed line is either line drift (the map has a row for it under its earlier number; map rows >= sites) or a real gap (rows < sites). See the per-entry verdicts below.

```
e39 29 missing: [(111, 'c.expect(mod.RESAMPLES == 1999 and mod.LEVELS == {'), (124, 'c.expect(ctl["robust"]["label"] == "robust" and ctl["fragile"]["label"] == "frag'), (126, 'c.expect(ctl["fragile"]["most_influential_dimension"] == "zeros",'), (130, 'c.expect(res["outcome"] == "support" and per["E02"]["label"] == "robust" and per'), (132, 'c.expect(nr.get("E03") == "no raw table" and "differs from the source manifest" '), (135, 'c.expect(per["E10"]["label"] == "not_estimable" and per["E10"]["share"] is None,'), (137, 'c.expect(res["secondary"]["E05"]["skipped_dimensions"] == ["zeros"] and per["E05'), (140, 'c.expect(keys == {"E02.primary", "E03.primary", "E04.primary", "E05.primary", "E'), (144, 'c.expect(nr.get("E59", "").startswith("not representable: two-sample AUC (plante'), (148, 'c.expect(per["E63"]["label"] == "not_estimable" and per["E63"]["share"] is None,'), (151, 'c.expect(isinstance(z63, int) and not isinstance(z63, bool),'), (153, 'c.expect("substitute test level" in res["secondary"]["E50"].get("substitute_test'), (168, 'c.expect(z_med == 3, f"chore C29: 3 zero pairs under the preregistered seed medi'), (170, 'c.expect(all(k in s for k in ("significant_share", "median_effect", "effect_rang'), (175, 'c.expect(not p and "p_raw" not in res["primary"] and res["family"] is None and r'), (177, 'c.expect(tree(root / "docs/lab/engineering/rounds/round6/results") == sources,'), (180, 'c.expect({r["entry"]: r["holm_adjusted_p"] for r in beside["rows"]}.get("E02") ='), (183, 'c.expect(e02["frozen_p_raw"] == 0.01 and e02["frozen_estimate"] == 2.0,'), (185, 'c.expect((out / "curves" / "E02.json").is_file() and (out / "curves" / "E02.svg"'), (188, 'c.expect(res["outcome"] == "not_estimable" and res["reason"].startswith("void: c'), (194, 'c.expect(res["outcome"] == "not_estimable" and "no primary could be analysed" in')]
e48 23 missing: []
e49 33 missing: []
e50 30 missing: []
e56 27 missing: [(107, 'def check(self, *a):')]
e58 25 missing: [(81, 'def check(self, *a):')]
```

Map rows (map-lint.txt) vs sites: see map-lint.txt and the line above (second field).
## Verdicts

- e48, e49, e50: every site mapped (rows = sites).
- e39: 29 rows for 29 sites; the 21 listed lines are line drift (C29/C35 moved the old file after the map's revision).
- e56 (26 rows, 27 sites) and e58 (24 rows, 25 sites): the one unmapped site of each is the fake studio's `def check(self, *a)` stub (e56 old 107, e58 old 81), which the rule counts and e48 maps as `equivalent (fake studio removed)`. Open: add that one row to each map (a gap of one stub row each, no assertion lost); left for the lead's decision because it lowers no count of real assertions.

Follow-up 2026-12-08 (T036): the stub rows are added. e56 map 27 rows (declared 27, row old 107 -> E56-107) and e58 map 25 rows (declared 25, row old 81 -> E58-081), kind equivalent (fake studio removed); both ids were already in the programs' kRetired arrays (test_e56.cpp:261, test_e58.cpp:244), once each. Rows now equal the MG-966 site count for all six entries. map-lint.txt is not re-run in this no-run sweep; the combined gate round re-runs it.
