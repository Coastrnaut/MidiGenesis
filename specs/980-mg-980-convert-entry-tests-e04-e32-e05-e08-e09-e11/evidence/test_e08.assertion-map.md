old: tests/r6/e08/test_e08.py assertions: 19 new: tests/r6/e08/test_e08.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence) (dry run: if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core))

Subject: `mg_evidence entry describe|analyze --entry E08` (subprocess), fed the recorded run folders of
tests/r6/e08/recorded/ (8 cases recorded by the M6 harness tests/r6/r7/equiv_m6.py --entry E08 through the runner's
own Context on its planted root of development songs, recorded/roots/); the bounded real-binary runs in
tests/r6/e08/test_e08_dry_run.cpp through the repository's runner (scripts/experiments/run_experiment.py). New source for
map-lint: both files (`-DNEW_SOURCE=tests/r6/e08/test_e08.cpp;tests/r6/e08/test_e08_dry_run.cpp`). Counting rule (FR-003):
every `c.expect(` call site of the old file. planted: 5 (the old Sim keyword plants: lose, catalog, NoSetupSim,
half+refuse+miss, the 1000-history design), each kept as a recorded case (losses, missing-command, no-import, partial,
support-1000); the planted cases run 30 histories at non-registered seeds, support-1000 keeps the old exact numbers.
No residual file: every baseline site is converted. Retired ids (kRetired in test_e08.cpp): the `check()` stubs of the
old simulated store (E08-sim-052) and of the old real context (E08-sim-119), no assertion of their own (MG-980 T037), and
script() as a pure function (its reproducibility is E08-011 on `entry step --step history-scripts`, MG-980 T038).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 52 | `def check(self, *a)` stub of the simulated store (now: no assertion, fake studio removed) | sizes | E08-sim-052 | equivalent |
| 119 | `def check(self, *a)` stub of the old real context (now: no assertion; the bounded real runs are test_e08_dry_run.cpp) | sizes | E08-sim-119 | equivalent |
| 147 | "E08 sizes: 1000 histories, 20 calibration histories, p0 0.01, seeds 20261203 + h" (new: `entry describe` constants) | sizes | E08-001 | equivalent |
| 151 | "history script: reproducible; a merge only after a draft commit" (new: `entry step --step history-scripts` twice on the no-loss run folder at its non-registered seeds with 200 histories, the old count: byte-identical, every op in describe OPS, a merge only after a draft commit; E08-010 checks the same rules on the recorded steps.json) | scripts | E08-011 | equivalent |
| 165 | "US1-1 no loss -> support, p = 0.99^1000, rule of three 3/n" | primary | E08-020 | exact |
| 168 | "MDE below 0.01; raw p only" | primary | E08-021 | exact |
| 170 | "US2: 1000 real stops, all consistent, histories.json written" | secondary | E08-022 | exact |
| 172 | "stops spread over commit, branch commit and merge" | secondary | E08-023 | exact |
| 174 | "autosave and promote named as not scripted" | secondary | E08-024 | exact |
| 178 | "US1-2 planted losses -> contrary, listed" (new: h0003 and h0010 of 30 instead of h0007 and h0500 of 1000) | primary | E08-030 | equivalent |
| 182 | "US1-3 missing commands -> not_estimable" (new: one recorded call, the catalog) | catalog | E08-040 | equivalent |
| 184 | "a runner without workspace_import -> not_estimable" | catalog | E08-042 | exact |
| 188 | "US2-1/2 half-present write undetected and listed; refused reopen detected" (new: h0002, 28 real stops of 30) | partial | E08-044 | equivalent |
| 190 | "a refused reopen loses its accepted revisions (conservative); missed kills counted, not excluded" (new: missed kills {k 2, n 30}) | partial | E08-046 | equivalent |
| 196 | "no network or process module imported" (new: the import lines of the step list read as text; the analysis moved to C++, MG-945) | source | E08-180 | equivalent |
| 208 | "bounded real run: 6 histories observed" (test_e08_dry_run.cpp) | dry-run | E08-196 | exact |
| 210 | "bounded real run: no accepted revision lost" (test_e08_dry_run.cpp) | dry-run | E08-198 | exact |
| 221 | "planted dry run -> not_run: method_not_validated" (test_e08_dry_run.cpp) | dry-run | E08-206 | exact |
| 227 | "every entry method is validated in validated_methods.json" (test_e08_dry_run.cpp) | dry-run | E08-208 | exact |

New checks beyond the old file: E08-012 (no resend after a stop, from the recorded call roles), E08-025 (the 30-history
no-loss case is null at p = 0.99^30), E08-048 (crash, failed import and crashed reopen excluded and listed), E08-050
(incomplete calibration), E08-O10 (MG-909 refusals and call log), E08-K01 (missing required key), E08-R01/R02 (planted
raise, registered-mode override refusal), E08-190/202 (dry-run bounds overridable, never of record), E08-F (fixtures and
roots pinned).

## Residual sites (docs/lab/round7/residual-python-baseline.md, e08)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 144: RETRY_WAIT unneeded: the RETRY_WAIT test override (0.0) is passed to `entry analyze`
site 147: script unneeded: U-step: `entry step --step history-scripts` twice, byte-identical, ops and merge rule over 200 histories (E08-011); the recorded steps.json scripts (E08-010)
site 148: script unneeded: as site 147 (E08-011)
site 202: N_HISTORIES, N_CALIBRATION unneeded: the bounded dry run passes N_HISTORIES 6 and N_CALIBRATION 3 as test overrides (E08-190)
site 214: N_HISTORIES, N_CALIBRATION unneeded: restores site 202; overrides need no restore and E08-001 reads 1000 and 20 from `entry describe`
