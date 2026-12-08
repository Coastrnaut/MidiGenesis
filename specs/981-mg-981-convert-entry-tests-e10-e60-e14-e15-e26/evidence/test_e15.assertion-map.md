old: tests/r6/e15/test_e15.py assertions: 39 new: tests/r6/e15/test_e15.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence) (dry-run shards: if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core))

Subject: `mg_evidence entry describe|step|analyze --entry E15` (subprocess), fed the recorded run folders of
tests/r6/e15/recorded/ (10 cases recorded by the MG-948 harness through the runner's own Context; bin_dir recorded as
@BIN@), and the AC3 real-entry dry run in tests/r6/e15/test_e15_dry_run.cpp (research.r6_e15_entry_1..4, `--part K`).
New source for map-lint: `tests/r6/e15/test_e15.cpp;tests/r6/e15/test_e15_dry_run.cpp`. Counting rule (FR-003): every
`c.expect(` call site, plus (MG-981 T034, the MG-966 rule of evidence/map-coverage.md: every line with `expect(`,
`assert ` or `check(`) the simulated studio's stub and call-shape assert, retired as `kRetired` in test_e15.cpp.
planted: 9 (the old Sim keyword plants endpoint_unit, bound_unit, leak_unit, flow=False with an endpoint, echo, no_categories, poll_error, flow=False, mock=False), each kept as a recorded case. Residual (R-runner):
the runner's endpoint poller and its C16 start retry measure live child processes of the runner itself, not an entry
analysis, so they stay in tests/r6/e15/residual_e15.py (12 checks, run by research.r6_e15 as check E15-RES; ran once
standalone on this branch: `r6_e15_residual: OK (12 checks)`). MG-981 T035: its C16 start-failure patch matches a Bound-sweep start
as the old test did, by the first four argv items of `RX.bound_command(0)` (it matched `cmd[0] == "powershell.exe"`
before). MG-981 T036: each residual check has an id (P-endpoints, P-interval, P-state, P-cmdlets, P-bound, P-quiet;
R-rows, R-raise, R-unit) that `--mutate` inverts; research.r6_e15 passes it on from `--residual-mutate` (mutation runs
only), so the residual-poller and residual-retry groups have new-side mutation cases (evidence/test_e15.mutations.txt).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 75 | "SC-001 the poller sees the planted TCP and UDP endpoints" | residual-poller | E15-RES | exact |
| 77 | "100 ms polling holds" | residual-poller | E15-RES | exact |
| 79 | "TCP state recorded" | residual-poller | E15-RES | exact |
| 81 | "the cmdlets list the same ports" | residual-poller | E15-RES | exact |
| 92 | "the Bound sweep sees a bound-only socket, 1000 ms" | residual-poller | E15-RES | exact |
| 97 | "a quiet child owns nothing" | residual-poller | E15-RES | exact |
| 139 | "C16 n failed starts: retried, the clean rows kept" | residual-retry | E15-RES | exact |
| 144 | "C16 three failed starts raise OSError" (no raise) | residual-retry | E15-RES | exact |
| 146 | "C16 three failed starts raise OSError" (the message) | residual-retry | E15-RES | exact |
| 167 | "C16 the unit row status and attempts after n failed starts" (through the step list's run_unit) | residual-retry | E15-RES | exact |
| 225 | `def check(self, *a)` stub of the simulated studio (line at cac9854ca; now: no assertion, fake studio removed) | sim | E15-225 | equivalent |
| 235 | `assert program == "midigenesis_ws" and poll is (args != ["--help"])` call shape of the simulated studio (line at cac9854ca; now: no assertion, fake studio removed; the replies are recorded run folders) | sim | E15-235 | equivalent |
| 241 | "canaries unique per unit and derived from seed and unit" (new: `entry step --step plan` plus an independent sha256) | design | E15-001 | equivalent |
| 251 | "AC1 support" | design | E15-002 | exact |
| 253 | "2 songs x info + 2 flow + 2 mock: 7 calls" (new: the recorded call listing) | design | E15-003 | equivalent |
| 254 | "census: no interval, no p" | design | E15-004 | exact |
| 256 | "the interval limit is stated" | design | E15-005 | exact |
| 257 | "network counters reported" | design | E15-006 | exact |
| 258 | "payload category census on mock runs" | design | E15-007 | exact |
| 260 | "the polling method note goes to deviations.md" (new: the plan step's log line) | design | E15-011 | equivalent |
| 261 | "the method note (100 ms tables, 1 s Bound sweep, DNS through svchost) is declared for deviations.md" (new: describe) | design | E15-012 | equivalent |
| 264 | "the result states the DNS limit" | design | E15-013 | exact |
| 265 | "Bound sweep and import diagnostic reported" | design | E15-014 | exact |
| 269 | "AC2 endpoint named" | planted | E15-020 | exact |
| 272 | "bound-only socket" | planted | E15-022 | exact |
| 276 | "US3 egress named" | planted | E15-024 | exact |
| 279 | "contrary even when flow and mock units are not observed" | planted | E15-026 | exact |
| 281 | "canary in the envelope is transcript content" | planted | E15-028 | exact |
| 285 | "unreported payload categories -> not_estimable" | planted | E15-030 | exact |
| 288 | "unreadable tables -> poller_unavailable" | planted | E15-032 | exact |
| 291 | "AC3 missing commands: 4 rows" | planted | E15-034 | exact |
| 294 | "FR-008 no brief or song text in the result" | planted | E15-036 | exact |
| 367 | "AC3 coverage follows the catalog" (dry run) | dry-run | E15-D01 | exact |
| 375 | "arm A measured on 1 song x n commands with 0 endpoints" (dry run) | dry-run | E15-D02 | exact |
| 379 | "every product call polled (100 ms tables and the Bound sweep)" (dry run) | dry-run | E15-D03 | exact |
| 382 | "no studio CLI process owned an endpoint" (dry run) | dry-run | E15-D04 | exact |
| 384 | "FR-008 on the real run" (dry run) | dry-run | E15-D05 | exact |
| 386 | "method note in deviations.md" (dry run) | dry-run | E15-D06 | exact |
| 389 | "import-table diagnostic line for the studio CLI" (dry run) | dry-run | E15-D07 | exact |

New checks beyond the old file: E15-015 (the import diagnostic reads the build's binaries), E15-038 (a catalog without
the provider flag), E15-180 (no network or process module in the step list), E15-O10, E15-K01, E15-R01/R02, E15-F,
E15-D00 (four dev songs and briefs to plant).

## Residual sites (docs/lab/round7/residual-python-baseline.md, e15)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 162: canary unneeded: the test recomputes the canary independently (canaryOf in test_e15.cpp) and checks the plans' briefs carry it
site 163: canary unneeded: as site 162: distinct per unit, reproducible, MGCANARY prefix, 24 characters
site 258: discover unneeded: the arms come from the recorded run folders; the payload census runs on them (E15-007); the poller residuals stay in residual_e15.py
