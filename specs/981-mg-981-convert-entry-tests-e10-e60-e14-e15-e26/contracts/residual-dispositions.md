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
| `make_cases(["main-01"], 1)` call | S 93 (B 93) | R-surface (case generator text for one workspace) |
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
| `observe` calls | S 114, 118 | U-fixture (R15) or R-surface |
| `mock_script`, `schedule` calls (B) | S 121, 122, 159, 164 (B 133, 138, 140) | U-step (`step plan` writes schedules/e14-<fault>.json; 429 rate-limit status checked in C++) |
| reads `EXPECTED` | S 153, 154, 156 | R-describe |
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
| `control_check` call | B 71 | test-mode surface or R-surface (R11) |
| read `CONTROL` | S 72, 115, 119 | R-describe |
| `release_problems` call | B 74 | test-mode surface or R-surface |
| `judge` calls | B 75, 90, 100, 106, 110, 116, 119, 124, 131, 137, 143 | test-mode surface or R-surface |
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
