old: tests/r6/e01/test_e01.py assertions: 29 new: tests/r6/e01/test_e01.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND AND TARGET mg_evidence) (dry run: AND TARGET midigenesis_ws AND TARGET midigenesis_studio_core)

Subject: `mg_evidence entry analyze --entry E01` on recorded runs (tests/r6/e01/recorded: the old simulated studio's ten
scenarios as the E01 step list records them, in its call order; snapshot output hashes are the sha256 of the old test's
planted SMF bytes, and the `smf diff --what events` replies were made by the real studio on those planted SMF files),
constants through `entry describe`; the dry run is tests/r6/e01/test_e01_dry_run.cpp (map-lint NEW_SOURCE lists both
files). Counting rule (MG-966): every line of the old file with `expect(`, `assert ` or `check(` is one site, 29 on main
1b2de14e7. Old line numbers are those of main. Expected values are hand-written constants.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 53 | `def check(self, *a)` stub of the simulated studio (now: no assertion, fake studio removed) | sim | E01-053 | equivalent |
| 60 | `assert` the core-release arm runs midigenesis_studio_core (now: no assertion, fake studio removed; the step list picks the program per arm) | sim | E01-060 | equivalent |
| 80 | `assert` the cwd perturbation gets a working directory (now: no assertion, the process options are the step list's) | sim | E01-080 | equivalent |
| 82 | `assert` the space_path perturbation's input path has a space (now: no assertion, as 80) | sim | E01-082 | equivalent |
| 99 | bounded dry run: the planted analysis has each line to bound (now: each bound is an overridable constant) | dry | E01-099 | equivalent |
| 105 | bounded dry run: support (one build in every arm) | dry | E01-105 | exact |
| 110 | bounded dry run: estimate 1.0 and n_units 2 (now: estimate in E01-110, n_units in E01-B10) | dry | E01-110 | exact |
| 112 | bounded dry run: 10 realisations, RT-C20-1 not upheld | dry | E01-112 | exact |
| 118 | bounded dry run: each hash table has its header and 2 rows | dry | E01-118 | exact |
| 120 | bounded dry run: both studio hosts called | dry | E01-120 | exact |
| 122 | bounded dry run: never of record, manifest mode dry | dry | E01-122 | exact |
| 129 | E01 sizes: 24 songs, 3 seeds, 5 perturbations (now: from `entry describe`) | settings | E01-129 | exact |
| 130 | 26 engine fixtures in ENGINE_DIRS (now: ENGINE_DIRS from `entry describe`, files counted under --src) | settings | E01-130 | exact |
| 141 | US1-1 support, 2 units x 3 seeds identical: estimate 1.0, n_units 6 | identical | E01-141 | exact |
| 143 | a labelled hash table per configuration (compiler MSVC 19.51, 3 header lines + 6 rows) | identical | E01-143 | exact |
| 146 | check: no p, no interval, mde not_applicable | identical | E01-146 | exact |
| 149 | US2-1 RT-C20-1 not upheld over 30 realisations, the five perturbations sorted (now: the canonical object written out) | identical | E01-149 | exact |
| 151 | metric and fp-fast identities 1.0 | identical | E01-151 | exact |
| 155 | US1-2 core-release mismatch -> contrary, engine LEAD, first event index 3 at tick 96 | planted | E01-155 | exact |
| 158 | primary identity 5/6 | planted | E01-158 | exact |
| 160 | US1-2 repeat mismatch -> contrary, repeat identity 5 | planted | E01-160 | exact |
| 163 | US1-3 /fp:fast mismatch listed by engine, outcome from the two identity rates | planted | E01-163 | exact |
| 167 | no fp-fast-probe tree: ablation not_estimable, outcome still decided | planted | E01-167 | exact |
| 170 | US1-4 no snapshot command -> not_estimable with coverage | planted | E01-170 | exact |
| 173 | no core-release tree -> not_estimable naming core-release | planted | E01-173 | exact |
| 176 | crash excluded, listed, incomplete census (now: result exclusions, one coverage row not observed) | planted | E01-176 | equivalent |
| 180 | US2-2 RT-C20-1 upheld by one counterexample (locale), outcome support | planted | E01-180 | exact |
| 183 | metric-value difference counted (identical 5) | planted | E01-183 | exact |
| 188 | no network or process module imported by the analysis (now: T1 allow-list, governance.r7_test_oracle_allowlist; the analysis is C++ in mg_evidence; the describe check of the perturbation order stands in) | settings | E01-D01 | equivalent |

New checks without an old site: E01-F (fixture manifest), E01-B00, E01-B10, E01-O10.* (five refusals, call log), E01-K01
(condition 10), E01-R01 (condition 5, __raise), E01-R02 (registered mode refuses test overrides).

Residual baseline (docs/lab/round7/residual-python-baseline.md, e01, lines at the baseline's revision):
site 129: SONG_IDS unneeded: override file (each recorded case's test overrides set SONG_IDS; the units are the recorded steps.json units)
