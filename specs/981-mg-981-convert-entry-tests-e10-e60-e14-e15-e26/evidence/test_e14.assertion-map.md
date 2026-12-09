old: tests/r6/e14/test_e14.py assertions: 36 new: tests/r6/e14/test_e14.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence)

Subject: `mg_evidence entry describe|step|analyze --entry E14` (subprocess), fed recorded run folders written call by
call in the order of the thin step list scripts/experiments/e14/analysis.py (the catalog `--help`, `entry step --step
grid`, the mock scripts written to schedules/, per cell the provider request once plus REPEATS times, a crash ending the
cell); the repository's runner (scripts/experiments/run_experiment.py, freeze.py) as subprocesses for the dry run. No
residual file: every baseline and fresh-scan site is unneeded (below). Real-shaped reply bodies: the chore C21 captures
tests/r6/e14/fixtures/provider-send-mock-<fault>.json (byte-unchanged, D), read in place as the real reply of each
fault|none cell and, with only the planted fields changed, as the planted studio's reply for every other request. The
frozen contract table is parsed from specs/777-mg-777-e14-mocked-provider-fault-grid/contracts/e14-grid.md as the old
contract_table() parsed it. Counting rule (spec FR-003): every `c.expect(` call site (34) and `assert` statement (1, the
old Sim) of the old file; ids follow the old execution order (the Sim assert first fires inside the first run(); the
dry-run sites 262/265 and 267 are alternative branches, so a run records either E14-032 and E14-033 or E14-034).
planted: 9 (the old Sim keyword plants: form={"rate_limited|resilient": False}, label="timeout|none", resend=True,
state="refusal|resilient", resend="timeout|none", flaky="server_error|rate_limit_only", drop_key="terminal_state",
crash="truncated_stream|none", commands=[nopol]), each kept as a planted run folder with the same plants.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 62 | `def check(self, *a)` stub of the simulated studio (MG-981 T034, the MG-966 site rule of evidence/map-coverage.md; now: no assertion, fake studio removed, retired as `kRetired` in test_e14.cpp) | sim | E14-062 | equivalent |
| 155 | "SC-001 21 cells" | contract | E14-001 | equivalent |
| 156 | "FR-003 the analysis table equals the frozen contract" | contract | E14-002 | equivalent |
| 158 | "every expected row is labelled mock with exit 0 (ok) or 10 (failed)" | contract | E14-003 | equivalent |
| 164 | "R6-032 schedule for {fault}" | schedule | E14-004 | equivalent |
| 166 | "429 is the rate-limit status" | schedule | E14-005 | equivalent |
| 168 | "a provider command with a policy option is found" | discover | E14-006 | equivalent |
| 172 | "a catalog without a provider command gives none" | discover | E14-007 | equivalent |
| 72 | assert program == "midigenesis_ws" and config == "release" | host | E14-008 | equivalent |
| 181 | "AC1 support" | AC1 | E14-009 | exact |
| 183 | "AC1 0 and 0" | AC1 | E14-010 | exact |
| 184 | "census: no interval, no p" | AC1 | E14-011 | exact |
| 186 | "FR-001 21 cells x (1 + 10 repeats) + catalog" | AC1 | E14-012 | equivalent |
| 187 | "FR-001 repeats reported separately, n = 21" | AC1 | E14-013 | exact |
| 189 | "FR-007 every observation labelled mock" | AC1 | E14-014 | exact |
| 190 | "budget left reserved" | AC1 | E14-015 | exact |
| 191 | "RT-C12-2 stated as not observable" | AC1 | E14-016 | exact |
| 193 | "the result states that resilient and rate_limit_only are identical by design" | AC1 | E14-017 | exact |
| 197 | "RT-C12-2 share and verdict" | rt-c12-2 | E14-018 | exact |
| 205 | "AC2 planted {word} violation named" (label, resend, state) | AC2 | E14-019 | exact |
| 208 | "a non-mock label is a silent switch" | AC2 | E14-020 | exact |
| 210 | "an uncertain request sent twice is an automatic resend" | AC2 | E14-021 | exact |
| 213 | "a second call in a timeout cell is an automatic resend" | AC2 | E14-022 | exact |
| 219 | "AC3 determinism reported separately" | AC3 | E14-023 | exact |
| 224 | "AC5 missing field -> unobservable" | AC5 | E14-024 | exact |
| 229 | "crash excluded, counted and listed" | exclusion | E14-025 | equivalent |
| 236 | "no policy parameter -> not_estimable" | discover | E14-026 | exact |
| 113 | "condition 9: the real run manifest ({fault}) carries every key E14 reads" | real | E14-027 | exact |
| 117 | "chore C21: real {fault} output -> exit 10, failed:{fault}, 1 call, mock, settled" | real | E14-028 | equivalent |
| 121 | "chore C21: without the --out manifest only the state is known ({fault})" | real | E14-029 | equivalent |
| 124 | "chore C21: the mock spec is an mg.mock_script carrying the R6-032 schedule" | real | E14-030 | equivalent |
| 245 | "no network or process module imported" | source | E14-031 | equivalent |
| 262 | "AC4 catalog without a usable provider command ({want}) -> not_estimable, 21 cells" | dry_run | E14-032 | equivalent |
| 265 | "AC4 the catalog is the only studio call" | dry_run | E14-033 | exact |
| 267 | "AC4 provider command ... the grid is measured" | dry_run | E14-034 | equivalent |
| 271 | "FR-009 no prompt or reply text" | dry_run | E14-035 | exact |

Notes on the rows (what differs from the old assertion):

- E14-001 (equivalent): the contract table parsed here as before; the analysis's 21 cells are FAULTS x POLICIES read through `entry describe` instead of len(mod.EXPECTED)
- E14-002 (equivalent): every contract cell appears in the AC1 by_cell rows with the contract's state and calls and documented true (the analysis judged it against its own expected table) instead of comparing mod.EXPECTED
- E14-003 (equivalent): every AC1 by_cell row is labelled mock with exit 0 (state ok) or 10, documented, instead of the mod.EXPECTED rows
- E14-004 (equivalent): the schedule inside each mock script `entry step --step grid` returns (scripts.<fault>.faults) instead of mod.schedule(fault); the same keys, values and per-class allowed keys
- E14-005 (equivalent): http_status of the rate_limited mock script's schedule (grid step) instead of mod.schedule
- E14-006 (equivalent): the grid step's adapter on a recorded catalog reply with the old PROVIDER_CMD instead of mod.discover
- E14-007 (equivalent): the grid step on a recorded catalog with the old info-only command: adapter null and check provider_command, instead of mod.discover returning None
- E14-008 (equivalent): every recorded listing line names program midigenesis_ws and configuration release
- E14-012 (equivalent): 232 recorded studio calls and listing lines, and determinism.repeats_per_cell 10 in the result, instead of the Sim call list
- E14-025 (equivalent): the analysis's exclusions list (at least one row) instead of the Sim exclude list
- E14-028 (equivalent): one run (REPEATS overridden to 0) whose fault|none cells answer the real capture with its kept run manifest (inputs/, sha256 in steps.json); each fault|none by_cell row has exit 10, failed:<fault>, 1 call, label mock and budget_reserved 0 (a row exists only for an observed cell, so missing is empty), instead of mod.observe
- E14-029 (equivalent): the same with the bare real envelope (no kept manifest): each fault|none cell is unobservable:provider_class (the state is known, the label is not), and the capture's envelope carries no provider_calls, instead of mod.observe without the manifest
- E14-030 (equivalent): the timeout mock script from the grid step instead of mod.mock_script("timeout")
- E14-031 (equivalent): the import lines of the step list read as text (the analysis moved to C++, MG-947)
- E14-032 (equivalent): the usable-provider decision of this build's catalog is the grid step on the dry run's own recorded catalog call instead of mod.discover(build_catalog(dev_bin))
- E14-034 (equivalent): as E14-032, the measured branch

Added checks (not old sites): E14-A01 test-mode override REPEATS recorded in the result (1 repeat: 43 calls, support),
E14-A02 registered mode refuses overrides (exit 7), E14-A03 condition 10 (steps.json without its cell list once an adapter
is found: exit 5 naming key and file), E14-A04 determinism, E14-A05 a changed kept run manifest is a
kept_file.hash_mismatch technical failure read as absent, E14-A06 fixture manifest,
E14-O10-unlisted/-hash/-missing/-no-listing/-other-run/-call-log (on recorded call 2, the first provider request, cell
timeout|none).
MG-981 T024 addition: E14-A07 FAULTS and POLICIES through `entry describe` against the hand-written names (the seven
pinned capture names, the three policies of the old cell literals); EXPECTED is no describe constant, so the expected
table stays judged through the AC1 by_cell rows against the frozen contract table (E14-001..003).

Residual baseline sites (docs/lab/round7/residual-python-baseline.md, e14) and the fresh scan of the old file:

site 133: schedule unneeded: the schedule inside each mock script the grid step returns (E14-004)
site 138: schedule unneeded: the rate_limited mock script's schedule from the grid step (E14-005)
site 140: discover unneeded: the grid step's adapter on a recorded catalog with the old PROVIDER_CMD (E14-006)
site 144: discover unneeded: the grid step on a recorded info-only catalog (E14-007)
site 224: discover unneeded: the grid step on the dry run's recorded catalog call (E14-032, E14-034)
site 84: FAULT_OF_CODE unneeded: read through `entry describe` and inverted for the planted studio
site 110: FAULTS unneeded: the seven fault names of the pinned captures (E14-027..029)
site 116: observe unneeded: the analysis observes the real capture in a recorded run folder with its kept manifest (E14-028)
site 120: observe unneeded: the same without the kept manifest (E14-029)
site 123: mock_script unneeded: the timeout mock script from the grid step (E14-030)
site 124: schedule unneeded: the schedule inside that mock script (E14-030)
site 155: EXPECTED unneeded: FAULTS and POLICIES through `entry describe`; the expected table judged through the AC1 by_cell rows (E14-001..003)
