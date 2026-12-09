# Contract: residual dispositions per site (MG-981)

Kinds and sources as MG-980 contracts/residual-dispositions.md (B = baseline line at caac7aaba, S = scan line on the
worktree base). The list may grow at implement, never shrink.

## e10 (B 1 site)

| Site | Line | Kind |
|---|---|---|
| reads `SONG_IDS`, `SEEDS` | S 100 | R-describe |
| reads `ARMS` (evaluations, guard switch, stagnation limit) | S 103-106 | R-describe |
| `request` call (B) | S 111 (B 111) | U-step (`step campaigns` writes the per-song requests; preset, key, meter and form checked in C++ against hand-written values) |

## e60 (B 7 sites)

| Site | Line | Kind |
|---|---|---|
| `make_cases(["main-01"], 1)` call | S 93 (B 93) | U-fixture (T035, as evidence/rescan.md: the committed planted root tests/r6/e60/fixtures/root-dry; E60-A09 asks `entry step --step cases` that it is make_cases(["main-01"], 1); was R-surface) |
| `CASES` read, `make_cases()` equality | S 119, 120 (B 120) | U-step (`step cases` on the real cases.json) |
| reads `SONG_IDS`, `CLASSES` | S 124, 125 | R-describe |
| `SONG_IDS` set | S 127 (B 127) | U-override |
| `make_cases.__defaults__` set | S 128 | U-fixture (planted small root, R12) |
| `CASES` swap and write, restore | S 133-139 (B 134, 135, 139) | U-fixture (planted small root) |
| `make_cases()` call for a stale case id | S 163 (B 163) | U-fixture (case id read from the planted cases file) |

## e14 (B 5 sites; plus the `self.mod` alias)

| Site | Line | Kind |
|---|---|---|
| `self.mod.FAULT_OF_CODE` in the fake studio | S 82 | U-fixture (planted envelopes carry the codes) |
| reads `FAULTS` | S 108, 158 | R-describe |
| `observe` calls | S 114, 118 | U-fixture (R15; E14-028, E14-029) |
| `mock_script`, `schedule` calls (B) | S 121, 122, 159, 164 (B 133, 138, 140) | U-step (`step plan` writes schedules/e14-<fault>.json; 429 rate-limit status checked in C++) |
| reads `EXPECTED` | S 153, 154, 156 | U-fixture (T035, as evidence/rescan.md: describe has no EXPECTED; the frozen contract table specs/777-mg-777-e14-mocked-provider-fault-grid/contracts/e14-grid.md is the expected source, judged through the AC1 by_cell rows, E14-001..003; was R-describe) |
| `discover` calls (B) | S 166, 170, 252 (B 144, 224) | R-surface (catalog discovery) for 166/170; U-step for 252 (the runner's dry run discovers) |

## e15 (B 4 sites; plus the runner `RX` alias)

| Site | Line | Kind |
|---|---|---|
| `RX.subprocess.run` patch | S 105, 108, 112 | R-surface (R13) |
| `RX.POLLER_START_TRIES`, `RX.POLLER_RETRY_WAIT_S` reads | S 128 | R-surface (R13) |
| `RX.bound_rows`, `RX.poll_process` calls | S 66, 84, 94, 132, 136, 141, 153 | R-surface (R13) |
| `run_unit` call | S 163 | R-surface (R13) |
| `canary` calls (B) | S 238, 239 (B 162, 163) | R-surface (canary token format, 24 characters, deterministic per unit) |
| reads `DEVIATIONS` | S 259, 260 | R-describe |
| `discover` call (B) | S 335 (B 258) | U-step (the runner's dry run discovers) |
| `RX.exe`, `RX.qt_path_env` | S 298, 306, 307 | U-fixture (path helpers for the dry run; the C++ test locates binaries from `--dev-bin`) |

## e26 (B 14 sites)

| Site | Line | Kind |
|---|---|---|
| `control_check` call | B 71 | test-mode surface (R11 answered by T006; E26-001) |
| read `CONTROL` | S 72, 115, 119 | R-describe |
| `release_problems` call | B 74 | test-mode surface (E26-002) |
| `judge` calls | B 75, 90, 100, 106, 110, 116, 119, 124, 131, 137, 143 | test-mode surface (E26-003, 008..017) |
| `plant_control` call | B 122 | U-fixture (planted control file in the B arm folder) |

Baseline totals covered: e10 1, e60 7, e14 5, e15 4, e26 14 (31 sites); none is in neither place.

## Added by the T002 re-scan at cac9854ca

Rows added by the T002 re-scan at cac9854ca (`evidence/rescan.md`). R = scan line at cac9854ca (section 8.5 rule plus
the `mod2`, `self.mod` and `RX` aliases).

| Site | Line | Kind |
|---|---|---|
| e14: `RX.exe` in `has_ws` (added by the T002 re-scan at cac9854ca) | R 131 | U-fixture (path helper for the dry run; the C++ test locates the binaries from `--dev-bin`, test_e14.cpp:689) |
| e14: `RX.exe` in `build_catalog` (added by the T002 re-scan at cac9854ca) | R 141 | U-fixture (as above; the dry run's catalog call is recorded) |
| e14: `RX.qt_path_env` in `build_catalog` (added by the T002 re-scan at cac9854ca) | R 143 | U-fixture (as above) |
| e15: `RX.LINUX` read in `bound_seen` (added by the T002 re-scan at cac9854ca) | R 66 | R-surface (R13; residual_e15.py checks the Windows form only, Windows-only per amendments/001.md) |
| e15: `RX.bound_command` call in the start-failure patch (added by the T002 re-scan at cac9854ca) | R 141 | R-surface (R13; residual_e15.py:108 matches `powershell.exe`) |

## Decisions at T024, T025 and T035 (MG-981, 2026-12-08)

Lead decision 2026-12-08 (reversible), conservative where an oracle, registration or no-peek rule is involved: the only
residual file is tests/r6/e15/residual_e15.py (the R13 runner rows). Every other R-* row is a C++ check in the entry's
program, reading `mg_evidence entry describe` or the product surface with hand-written expected values taken from the
old test's literals; no residual_e10.py, residual_e60.py, residual_e14.py or residual_e26.py is written. Every
docs/lab/round7/residual-python-baseline.md site of the five entries (31) has a `site <line>: <name> unneeded:
<reason>` line in its assertion map (governance.r7_residual_python, tests/r6/runner/residual_python.cmake; checked by
reading, the check runs in the post-merge combined gate round).

| entry | row (kind) | C++ check | expected values |
|---|---|---|---|
| e10 | `SONG_IDS`, `SEEDS` S 100 (R-describe) | E10-001 (tests/r6/e10/test_e10.cpp) | 24 ids main-01..main-24, seeds 20261203..05 (old literals) |
| e10 | `ARMS` S 103-106 (R-describe) | E10-002 | evaluations start 1, random/unguarded/guarded 24, guard only in guarded, stagnation limit above generations |
| e60 | `SONG_IDS`, `CLASSES` S 124, 125 (R-describe) | E60-002 (counts) and E60-A08, added (tests/r6/e60/test_e60.cpp) | the old BOUNDS line's main-01, 04, ..., 22; the classes control, stale_conflict, stale_disjoint of the old refusal-code check |
| e60 | `make_cases(["main-01"], 1)` S 93 (now U-fixture) | E60-A09, added | `entry step --step cases` ok on tests/r6/e60/fixtures/root-dry with SONG_IDS ["main-01"], PER_CLASS 1; 3 cases |
| e14 | `FAULTS` S 108, 158 (R-describe) | E14-001 (grid size) and E14-A07, added (tests/r6/e14/test_e14.cpp) | the seven capture names of tests/r6/e14/fixtures (kFaults); policies none, rate_limit_only, resilient of the old cell literals |
| e14 | `discover` S 166, 170 (R-surface) | E14-006, E14-007 | the grid step's adapter `--retry-policy`; none for the info-only catalog |
| e14 | `EXPECTED` S 153-156 (now U-fixture) | E14-001..003 | the frozen contract table (21 cells, state and calls per cell) |
| e15 | `canary` S 238, 239 (R-surface) | E15-001 (tests/r6/e15/test_e15.cpp) | canaryOf: MGCANARY + 16 upper-case hex of sha256("20261203:<unit>"), 24 characters, unique |
| e15 | `DEVIATIONS` S 259, 260 (R-describe) | E15-012 | "preregistration deviation", "-State Bound", "svchost" |
| e15 | R13 rows (RX.subprocess.run, POLLER_START_TRIES/RETRY_WAIT_S, bound_rows, poll_process, run_unit, RX.LINUX, RX.bound_command) | E15-RES runs tests/r6/e15/residual_e15.py (its docstring names these rows) | the old test's conditions; the start-failure patch matches RX.bound_command(0)[:4] as the old test did (T035) |
| e26 | `CONTROL` S 72, 115, 119 (R-describe) | E26-001, E26-012, E26-014 (tests/r6/e26/test_e26.cpp) | describe CONTROL used as the planted token path, as the old test used mod.CONTROL; the old test has no literal for it, and a value taken from the C++ side would not be independent, so none is added |
| e26 | `control_check`, `release_problems`, `judge` (test-mode surface or R-surface) | E26-001..017 | test-mode surface: T006 found one (`entry analyze --entry E26 --mode dry` judges planted arms, tools/evidence/entries/e26.cpp:346, 362-436), so the "when no test-mode surface exists" R-surface rows do not apply and no residual_e26.py is written |

T025: residual_e15.py is wired into research.r6_e15 as check E15-RES (test_e15.cpp residualBlock); its 12 checks are
the map rows of the residual-poller and residual-retry groups. The other four entries have no residual file to wire;
their U-* rows are the map rows and `site ... unneeded` lines already in evidence/test_eNN.assertion-map.md.
