old: tests/r6/e04/test_e04.py assertions: 28 new: tests/r6/e04/test_e04.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence) (dry run: if(TARGET midigenesis_ws))

Subject: `mg_evidence entry describe|step|analyze --entry E04` (subprocess), fed the recorded run folders of
tests/r6/e04/recorded/ (recorded through the runner's own Context on a planted root of development songs, 15 MB), and
the bounded real runs in tests/r6/e04/test_e04_dry_run.cpp. New source for map-lint:
`tests/r6/e04/test_e04.cpp;tests/r6/e04/test_e04_dry_run.cpp`. Counting rule (FR-003): every `c.expect(` and `assert` site.
Retired ids (kRetired in test_e04.cpp): the pure-function check of the old analysis (negative_targets), now inside
tools/evidence/entries/e04.cpp and read through the result, and the simulated studio's `check()` stub (E04-sim-057, no
assertion of its own; MG-980 T037). The mid-rank AUC helper against stats.auc_mann_whitney (old line 214) is the residual
oracle check E04-RES: tests/r6/e04/residual_e04.py, run by test_e04.cpp as `python -I` (MG-980 T028/T038, lead decision
2026-12-08).
Refusal cases are graded by stage (the catalog stage for a build without lab detect, E04-060).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 57 | `def check(self, *a)` stub of the simulated studio (now: no assertion, fake studio removed) | analysis | E04-sim-057 | equivalent |
| 128 | "E04 sizes: 24 songs x 7 transforms x 4 levels, mu 0.8 (new: describe)" | analysis | E04-001 | equivalent |
| 130 | "related-by-construction pairs copied with their source commit" | analysis | E04-002 | exact |
| 133 | "folds: 12 + 12 songs, disjoint, reproducible" | analysis | E04-021 | exact |
| 136 | "source (a) never the song itself; source (c) absent when missing (new: source (a) never the song itself from the recorded cases; the source (c) absent half of the old negative_targets helper is retired with it (E04-negative-targets))" | analysis | E04-013 | equivalent |
| 150 | "US1-1 found -> support" | analysis | E04-010 | exact |
| 152 | "MDE in recall units; raw p only" | analysis | E04-011 | exact |
| 153 | "cases.json: 672 cases, 336 negatives of sources a and b (MG-286 absent here)" | analysis | E04-012 | exact |
| 156 | "US2-2 source c not_estimable; source a primary view drops the related pairs" | analysis | E04-014 | exact |
| 159 | "US2-3 separating scores (14 missed cases tie at 0) -> AUC near 1" | analysis | E04-015 | exact |
| 161 | "calibrated threshold" | analysis | E04-016 | exact |
| 164 | "every per-song recall equal (1.0): limit p = 0, support" | analysis | E04-020 | exact |
| 168 | "US1-2 a missed type is named under the falsifier" | analysis | E04-030 | exact |
| 172 | "US1-2 contrary" | analysis | E04-032 | exact |
| 175 | "US1-3 no lab detect -> not_estimable (new: graded at the catalog stage)" | analysis | E04-060 | equivalent |
| 180 | "US2-1 / SC-003 related flag only in the sensitivity view and named" | analysis | E04-034 | exact |
| 185 | "a crash excludes that case only and is listed" | analysis | E04-036 | exact |
| 193 | "chore C36: refused plantings listed by song with transform, size and refusal code" | analysis | E04-040 | exact |
| 197 | "chore C36: the sensitivity counts the 2 refusals as misses over 672" | analysis | E04-042 | exact |
| 202 | "cases.json is unchanged in shape" | analysis | E04-044 | exact |
| 208 | "chore C36: without refusals the sensitivity equals the primary" | analysis | E04-017 | exact |
| 214 | "mid-rank AUC equals stats.auc_mann_whitney with ties (new: residual oracle check: the C++ motif AUC rows of the recorded found-noisy case, both views, against stats.auc_mann_whitney on the scores of its cases.json, ties at 0 present; tests/r6/e04/residual_e04.py)" | analysis | E04-RES | equivalent |
| 223 | "source (c) through the loader: 168 negatives, flagged rate measured" | analysis | E04-050 | exact |
| 228 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E04-180 | equivalent |
| 241 | "bounded real run: 8 cases, no crash or adapter exclusion" | analysis | E04-200 | exact |
| 243 | "bounded real run: primary over 2 songs" | analysis | E04-196 | exact |
| 258 | "planted dry run -> not_run: method_not_validated" | analysis | E04-206 | exact |
| 264 | "every entry method is validated in validated_methods.json (or MG-721 not merged):  ->" | analysis | E04-208 | exact |

## Residual sites (docs/lab/round7/residual-python-baseline.md, e04)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 123: RESAMPLES unneeded: the RESAMPLES test override (200) is passed to `entry analyze` (E04-R02 shows it refused in registered mode)
site 128: folds unneeded: the folds are describe constants and the recorded cases; E04-021 checks 12 + 12 disjoint, reproducible folds
site 129: folds unneeded: as site 128: E04-021 checks the folds through the result
site 131: negative_targets unneeded: retired pure-function check (kRetired E04-negative-targets): E04-013 checks the source (a) and (c) negatives on the recorded cases
site 184: auc_row: residual (R-oracle): tests/r6/e04/residual_e04.py `# site 184: auc_row` compares the C++ AUC rows with stats.auc_mann_whitney (E04-RES)
site 191: mg286_plans unneeded: the MG-286 plans of the chore C36 cases are recorded in the run folders (recorded/cases), so no loader is patched (E04-040, E04-042)
site 193: mg286_plans unneeded: restores the patch of site 191; nothing to restore with recorded run folders
site 208: BRIEFS, USE_TRANSFORMS, LEVELS unneeded: the bound of the chore C36 case is in its recorded run folder (E04-017)
site 220: BRIEFS, USE_TRANSFORMS, LEVELS unneeded: restores the registered sizes after site 208; E04-001 reads them from `entry describe` and E04-050 runs the loader case on its recorded folder

