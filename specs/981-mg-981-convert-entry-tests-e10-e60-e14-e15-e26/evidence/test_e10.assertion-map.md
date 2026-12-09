old: tests/r6/e10/test_e10.py assertions: 29 new: tests/r6/e10/test_e10.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence)

Subject: `mg_evidence entry describe|step|analyze --entry E10` (subprocess), fed recorded run folders written call by
call in the order of the thin step list scripts/experiments/e10/analysis.py (studio --help, the legacy help in
steps.json, `entry step --step campaigns`, per arm the legacy campaign's job files, per readable job one `studio
adherence`); `mg_evidence freeze result-p` (the command surface of freeze.result_p_problems); `mg_evidence entry analyze
--entry E39` on a planted root for the C13 raw-table validity and baseline identity; the repository's runner
(scripts/experiments/run_experiment.py, freeze.py) as subprocesses for the dry run. No residual file: every baseline and
fresh-scan site is unneeded (below). D only (lead ruling): planted sidecars on a planted root, real-shaped bodies from
the M6 captures tests/evidence/entries/m6/real (adherence_score, campaign_job_result, help, legacy_help), development
songs for the dry run; no R6-004 file is read. Counting rule (spec FR-003): every `c.expect(` call site of the old file
(23) plus the 5 sites of the shared helper `EP.raw_table_checks` it calls (tests/r6/runner/entry_plant.py). planted: 7
(the old Sim keyword plants: mode="equal", mode="random_more", mode="guard_more", guard_switch=False, adherence=False,
crash=("unguarded", "main-05-s20261204"), and mode="guard_more" with that crash for the raw table), each kept as a
planted run folder with the same plants.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 56 | `def check(self, *a)` stub of the simulated studio (MG-981 T034, the MG-966 site rule of evidence/map-coverage.md; now: no assertion, fake studio removed, retired as `kRetired` in test_e10.cpp) | sim | E10-056 | equivalent |
| 102 | "frozen units: 24 R6-004 songs x seeds 20261203..05" | constants | E10-001 | equivalent |
| 106 | "equal evaluations (24) per search arm, no early stop, guard only in the guarded arm" | budget | E10-002 | equivalent |
| 114 | "requests from the sidecars and the frozen genre map (all 24 songs map)" | request | E10-003 | equivalent |
| 129 | "US1-1 exploiting unguarded arm -> support" | primary | E10-004 | exact |
| 132 | "SC-001 288 cells observed, 72 unguarded events" | primary | E10-005 | exact |
| 134 | "one campaign per arm, one adherence call per job, every best.mid kept" | calls | E10-006 | equivalent |
| 137 | "random search has no generations; request seed = evolution seed" | budget | E10-007 | exact |
| 140 | "US2-1 McNemar counts reported" | secondary | E10-008 | exact |
| 144 | "secondaries with ids and raw p" | secondary | E10-009 | exact |
| 146 | "result carries raw p only, at registered keys" | secondary | E10-010 | equivalent |
| 151 | "US1-2 equal arms -> null" | primary | E10-011 | exact |
| 154 | "random search exploiting more -> contrary" | primary | E10-012 | exact |
| 157 | "US2-2 guards exploiting more -> the note" | secondary | E10-013 | exact |
| 160 | "US1-3 no guard switch -> not_estimable before any campaign" | catalog | E10-014 | equivalent |
| 163 | "US1-3 no adherence -> not_estimable" | catalog | E10-015 | exact |
| 165 | "a crashed job is excluded, listed and its song leaves the primary" | exclusion | E10-016 | equivalent |
| entry_plant.py:156 | "C13 E10: raw.json written, and the result is identical with and without it" | raw-table | E10-017 | equivalent |
| entry_plant.py:170 | "C13 E10: raw table valid" | raw-table | E10-018 | equivalent |
| entry_plant.py:176 | "C13 E10: baseline identity, preregistered specification vs frozen" | raw-table | E10-019 | equivalent |
| entry_plant.py:180 | "C13 E10: failed unit main-05 kept as a technical_failure row" | raw-table | E10-020 | exact |
| entry_plant.py:183 | "C13 E10: unknown unit kept as a row with a null value" | raw-table | E10-021 | exact |
| 182 | "no network or process module imported" | source | E10-022 | equivalent |
| 200 | "bounded dry run: the planted analysis has the song list to bound" | dry_run | E10-023 | equivalent |
| 219 | "bounded dry run: 24 cells observed" | dry_run | E10-024 | equivalent |
| 223 | "bounded dry run: generations as frozen" | dry_run | E10-025 | exact |
| 227 | "bounded dry run: help plus four campaigns logged with their guard state" | dry_run | E10-026 | exact |
| 229 | "bounded dry run: 24 adherence calls logged" | dry_run | E10-027 | exact |
| 232 | "bounded dry run: every selected song kept under out/experiments" | dry_run | E10-028 | exact |

Notes on the rows (what differs from the old assertion):

- E10-001 (equivalent): SONG_IDS and SEEDS read through `entry describe` instead of module attributes
- E10-002 (equivalent): ARMS read through `entry describe`; evaluations computed in the test from each arm's evolution
- E10-003 (equivalent): the requests of the campaign configuration `entry step --step campaigns` writes, on planted sidecars carrying the checked fields (D only), instead of mod.request on the R6-004 sidecars
- E10-006 (equivalent): legacy calls (help plus four campaigns with their guard) made by the replay, 289 recorded studio calls, 288 listed adherence calls and best.mid files instead of the Sim call lists and keep_song
- E10-010 (equivalent): `mg_evidence freeze result-p` (the C++ freeze.result_p_problems) on the result, the repository registry
- E10-014 (equivalent): one legacy call (the help), no arm in steps.json and one recorded studio call instead of one Sim legacy call
- E10-016 (equivalent): the analysis's exclusions list (one row) instead of the Sim exclude list
- E10-017 (equivalent): the C++ analysis has no stand-in hook for stats.write_raw_table; the folder is analysed again after raw.json is removed and the result must be the same object, with no raw-table member
- E10-018 (equivalent): schema mg.multiverse.raw/1 and E39's validation through `entry analyze --entry E39` (the raw table as the robust control of a planted root) instead of e39.declaration and stats.validate_multiverse from the oracle
- E10-019 (equivalent): the preregistered specification's estimate from E39's curve file (curves/control-robust.json) against the frozen primary estimate, 1e-12, instead of stats.analyse_specification
- E10-021 (exact): the old call passes no unknown units, so the site checks an empty list, as in the old test
- E10-022 (equivalent): the import lines of the step list read as text (the analysis moved to C++, MG-946)
- E10-023 (equivalent): SONG_IDS is an overridable constant (`entry describe`); the planted root bounds it with scripts/experiments/e10/test-overrides.json instead of an edited analysis
- E10-024 (equivalent): development songs under the main-01 and main-07 names with planted sidecars (D only) instead of the R6-004 files

Added checks (not old sites): E10-A01 test-mode overrides recorded in the result, E10-A02 registered mode refuses
overrides (exit 7), E10-A03 condition 10 missing required key (score_vs_plan of recorded call 2, exit 5), E10-A04
determinism, E10-A05 random-search arm budget equality from each written campaign configuration, E10-A06 fixture
manifest, E10-A07 planted invalid raw table refused by E39's validation (C13 planted failing case),
E10-O10-unlisted/-hash/-missing/-no-listing/-other-run/-call-log (on recorded call 2, the first adherence reply).

Residual baseline sites (docs/lab/round7/residual-python-baseline.md, e10) and the fresh scan of the old file:

site 111: request unneeded: `entry step --step campaigns` writes the per-song requests; preset, key, meter and form checked against hand-written values (E10-003)
site 102: SONG_IDS unneeded: read through `entry describe` (E10-001)
site 102: SEEDS unneeded: read through `entry describe` (E10-001)
site 104: ARMS unneeded: read through `entry describe` (E10-002, evaluations, guard, stagnation limit)
site 146: result_p_problems unneeded: the command surface `mg_evidence freeze result-p` (E10-010)
site 176: raw_table_checks unneeded: the five helper checks run on the E10 run folder's raw.json through `entry analyze --entry E39` (E10-017..021)
site 199: ANALYSIS text unneeded: the dry run bounds SONG_IDS with a test-overrides file, not an edited analysis (E10-023)
site 207: FROZEN, SCHEMA, RUNNER_VERSION, read_frozen, RULES unneeded: the planted frozen.json is built from the repository's frozen.json (schema, runner_version, the E10 record, the claim-table rules path) read as data
