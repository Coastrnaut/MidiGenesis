old: tests/r6/e07/test_e07.py assertions: 34 new: tests/r6/e07/test_e07.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND AND TARGET mg_evidence) (dry run: AND TARGET midigenesis_ws AND TARGET midigenesis_studio_core)

Subject: `mg_evidence entry analyze --entry E07` on recorded runs (tests/r6/e07/recorded: the old simulated studio's
seven scenarios run through the repository's E07 step list and recorded as the runner records calls; the
`smf diff --what notes [--drop-report]` replies were made by the real studio on the SMF files and drop reports the old
simulated studio wrote; the recorded-corpus scenario's plan choice is the R6-220 loader's on the old synthetic corpus),
constants through `entry describe`; the dry run is tests/r6/e07/test_e07_dry_run.cpp (map-lint NEW_SOURCE lists both
files). Counting rule (MG-966): every line of the old file with `expect(`, `assert ` or `check(` is one site, 34 on main
1b2de14e7. Old line numbers are those of main. Expected values are hand-written constants.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 84 | `def check(self, *a)` of the simulated studio (now: no assertion, fake studio removed) | sim | E07-084 | equivalent |
| 91 | `assert` release config and midigenesis_ws program (now: no assertion, fake studio removed) | sim | E07-091 | equivalent |
| 96 | `assert` export uses `--format package` (now: no assertion, the call options are the step list's) | sim | E07-096 | equivalent |
| 106 | `assert` the re-import snapshots full_composition.mid (now: no assertion, as 96) | sim | E07-106 | equivalent |
| 155 | bounded dry run: the planted analysis has each line to bound (now: each bound is an overridable constant) | dry | E07-155 | equivalent |
| 163 | bounded dry run: both units observed, a census verdict (support or contrary) | dry | E07-163 | exact |
| 167 | bounded dry run: 2 units with notes | dry | E07-167 | exact |
| 169 | bounded dry run: decompile not_estimable | dry | E07-169 | exact |
| 170 | bounded dry run: recorded sources absent -> recorded part not_estimable with the sources | dry | E07-170 | exact |
| 173 | bounded dry run: units.json and roundtrip-paths.json written (one site in a loop; now one check of both files) | dry | E07-173 | exact |
| 175 | bounded dry run: deviations.md names RP-169 U1 | dry | E07-175 | exact |
| 177 | only the release studio host is called | dry | E07-177 | exact |
| 179 | never of record: manifest mode dry | dry | E07-179 | exact |
| 186 | E07 sizes: 24 songs, seed 20261203 (now: from `entry describe`) | settings | E07-186 | exact |
| 187 | 26 engine fixtures in ENGINE_DIRS (now: ENGINE_DIRS from `entry describe`, files counted under --src) | settings | E07-187 | exact |
| 188 | DEVIATIONS names RP-169 U1 (now: from `entry describe`) | settings | E07-188 | exact |
| 199 | US1-1 support, estimate 1.0, 2 units, 6 notes exact | identical | E07-199 | exact |
| 201 | US1-1 no unreported difference, tempo and metre identical 2 of 2 | identical | E07-201 | exact |
| 204 | check: no p, no interval, mde not_applicable | identical | E07-204 | exact |
| 206 | units.json (both units) and roundtrip-paths.json written (now: the analysis's written list and units.json) | identical | E07-206 | equivalent |
| 208 | RT-C19-2 not_estimable with its reason | identical | E07-208 | exact |
| 212 | US1-2 lost note covered by an SMF drop item -> reported, support, 5/6 | planted | E07-212 | exact |
| 218 | US1-3 note, tempo and metre differences with only a MusicXML item -> 3 unreported on main-01, contrary | planted | E07-218 | exact |
| 221 | US1-3 tempo identity 1 of 2 | planted | E07-221 | exact |
| 223 | US1-4 no export command -> not_estimable with coverage | planted | E07-223 | exact |
| 227 | crash excluded, listed, incomplete census (now: result exclusions, one coverage row not observed) | planted | E07-227 | equivalent |
| 232 | RT-C08-2 upheld on a duration-only difference (method 1: 2, method 2: 0) | planted | E07-232 | exact |
| 235 | US2-2 no decompile command -> decompile path not_estimable, outcome unaffected | planted | E07-235 | exact |
| 240 | US2-3 recorded sources absent -> not_estimable with the sources; no cell synthesised (now: no recorded call names a local-llm plan) | identical | E07-240 | equivalent |
| 246 | US2-1 two accepted, failed cell counted not scored, mismatched plan excluded | recorded | E07-246 | exact |
| 249 | US2-1 X8 plan listed first with its recorded label | recorded | E07-249 | exact |
| 253 | US2-1 per-path counts, Claude and local never pooled | recorded | E07-253 | exact |
| 256 | recorded plans never decide the census outcome (support, 2 units) | recorded | E07-256 | exact |
| 262 | no network or process module imported by the analysis (now: T1 allow-list, governance.r7_test_oracle_allowlist; the analysis is C++ in mg_evidence; the describe check of its deviations stands in) | settings | E07-D01 | equivalent |

New checks without an old site: E07-F (fixture manifest), E07-B00, E07-O10.* (five refusals, call log), E07-K01
(condition 10), E07-R01 (condition 5, __raise), E07-R02 (registered mode refuses test overrides).

Residual baseline (docs/lab/round7/residual-python-baseline.md, e07, lines at the baseline's revision):
site 187: SONG_IDS unneeded: override file (each recorded case's test overrides set SONG_IDS; the units are the recorded steps.json units)
