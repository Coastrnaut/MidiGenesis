# MG-981 T002: re-scan of the old tests at the merge-base (cac9854ca)

Files scanned: `tests/r6/e10/test_e10.py`, `e60`, `e14`, `e15`, `e26` (`test_eNN.py`) as committed at cac9854ca (the
branch tree equals it). Every file changed since the baseline commit caac7aaba of
`docs/lab/round7/residual-python-baseline.md`; baseline lines (B) and current lines (now) are both given.

## Rule used

Round 7 plan section 8.5 (`docs/lab/engineering/rounds/round7/round7-plan.md`): every `mod.<name>` occurrence that sets a
module attribute, calls an `analysis.py` function other than `analyze`, or reads a module attribute (setup reads
included, as the 8.5 counts show), with the `MOD`, `mod2` and `self.mod` aliases, plus, for this feature, the runner
alias `RX` (`import run_experiment as RX`). Method: a Python `ast` walk (Attribute nodes on an alias name; Store = set,
call target = call, otherwise read, marked `assert` inside `c.expect` or `setup`), one row per (line, name); then a
reading of each file for `getattr`/`setattr`, other aliases and `analysis.py` text edits (listed for information).

`mod2` (e60 line 183) only rebinds a loaded module and passes it to `bounded_dry_run(c, dev_bin, mod)`, whose sites are
the `mod` rows at line 95. `self.mod` occurs only in e14 (line 84).

Counts (per line and name): e10 1 call + 5 reads (8.5 table: 1 + 7, counted per occurrence); e60 8 set/call + 6 reads
(7 + 7); e14 9 `mod` calls + 6 reads, plus 3 `RX` calls (5 + 6, without `RX`); e15 4 `mod` calls + 2 reads, plus `RX`:
11 calls, 2 sets, 4 reads (4 + 3 without `RX`); e26 14 calls + 3 reads (14 + 3).

Dispositions: `contracts/residual-dispositions.md` (rows by entry; "new" = appended by this re-scan). Maps:
`evidence/test_eNN.assertion-map.md` (map line = line number of its `site <n>: ... unneeded` line).

## e10

| now | name | kind | disposition row | map line | replacement found | verdict |
|---|---|---|---|---|---|---|
| 102 | `SONG_IDS`, `SEEDS` | read assert | S 100, R-describe | 75, 76 | E10-001, test_e10.cpp:326-334 (describe) | justified |
| 105 | `ARMS` | read setup | S 103-106, R-describe | 77 | E10-002, test_e10.cpp:339-349 | justified |
| 107, 108 | `ARMS` | read assert | same row | 77 | as above | justified |
| 113 | `request` | call | S 111 (B 111), U-step | 74 | `entry step --step campaigns` (test_e10.cpp:199, :207, :363), E10-003 (:376) | justified |

Informational (outside the rule): lines 199-201 edit a planted copy of `analysis.py` (SONG_IDS bound) for the dry run;
map line 80: the converted dry run uses a test-overrides file, E10-023 (test_e10.cpp:608, SONG_IDS overridable).
Line 179 parses the import list (E10-022, :541-546).

## e60

| now | name | kind | disposition row | map line | replacement found | verdict |
|---|---|---|---|---|---|---|
| 95 | `make_cases(["main-01"], 1)` | call | S 93 (B 93), R-surface | 67 | committed planted root `tests/r6/e60/fixtures/root-dry` (the old output); no residual check | justified (implemented as U-fixture, not R-surface) |
| 121 | `CASES` | read setup | S 119, U-step | 74 | `entry step --step cases` on the registered cases.json (test_e60.cpp:165, :195, :298) | justified |
| 122 | `make_cases` | call assert | S 120 (B 120), U-step | 68 | E60-001 (test_e60.cpp:300) | justified |
| 126 | `CLASSES`, `SONG_IDS` | read assert | S 124/125, R-describe | 75, 76 | E60-002 (test_e60.cpp:302-318) | justified |
| 127 | `SONG_IDS` | read setup | same row | 75 | as above | justified |
| 129 | `SONG_IDS` | set | S 127 (B 127), U-override | 69 | override `{"SONG_IDS": [...], "PER_CLASS": 2}` (test_e60.cpp:38); describe SONG_IDS overridable | justified |
| 130 | `make_cases.__defaults__` | set | S 128, U-fixture | 77 | `tests/r6/e60/fixtures/root-small` plus the override (PER_CLASS is overridable in describe, not as research R12 assumed) | justified |
| 135 | `CASES` | read setup (save) | S 133-139, U-fixture | 70 | root-small | justified |
| 136 | `CASES` | set | S 133-139 (B 134), U-fixture | 70 | root-small passed as the steps.json root | justified |
| 137 | `CASES` (read), `make_cases` (call) | read, call | S 133-139 (B 135), U-fixture | 71 | as above | justified |
| 141 | `CASES` | set (restore) | S 133-139 (B 139), U-fixture | 72 | nothing to restore | justified |
| 165 | `make_cases` | call | S 163 (B 163), U-fixture | 73 | case id read from the planted cases file | justified |

Informational: lines 91-96 edit a planted copy of `analysis.py` (SONG_IDS, PER_CLASS) for the dry run; both constants
are overridable and the converted dry run passes them as overrides (test_e60.cpp:518-527). Line 178 import parse
(E60-017, :428-433).

## e14

| now | name | kind | disposition row | map line | replacement found | verdict |
|---|---|---|---|---|---|---|
| 84 | `self.mod.FAULT_OF_CODE` | read setup | S 82, U-fixture | 90 | describe FAULT_OF_CODE inverted for the planted studio (test_e14.cpp:334-336) | justified |
| 110 | `FAULTS` | read setup | S 108, R-describe | 91 | the pinned captures `tests/r6/e14/fixtures/provider-send-mock-*.json`; describe FAULTS (test_e14.cpp:350) | justified |
| 116, 120 | `observe` | call | S 114, 118, U-fixture | 92, 93 | E14-028, E14-029 (test_e14.cpp:598, :611) | justified |
| 123 | `mock_script` | call | S 121, U-step | 94 | `entry step --step grid` mock scripts, E14-030 (:619) | justified |
| 124 | `schedule` | call assert | S 122, U-step | 95 | E14-030 | justified |
| 131 | `RX.exe` | call (in `has_ws`) | **new** (appended) | - | test_e14.cpp:689 (`a.hasDevBin()` and `devBin / exe("midigenesis_ws")`) | justified |
| 141 | `RX.exe` | call (in `build_catalog`) | **new** (appended) | - | the dry run's recorded catalog call; test_e14.cpp:689-699 | justified |
| 143 | `RX.qt_path_env` | call | **new** (appended) | - | the C++ dry run starts the runner, which sets the Qt path itself | justified |
| 155, 156, 158 | `EXPECTED` | read assert | S 153, 154, 156, R-describe | 96 | describe has no EXPECTED: E14-001..003 compare the frozen contract table (test_e14.cpp:347-353) and describe FAULTS x POLICIES with the analysis's by_cell rows | justified (R-describe kind not met: no describe constant to read) |
| 160 | `FAULTS` | read setup | S 158, R-describe | - | describe FAULTS (test_e14.cpp:350) | justified |
| 161 | `schedule` | call | S 159 (B 133), U-step | 85 | E14-004 (test_e14.cpp:407) | justified |
| 166 | `schedule` | call assert | S 164 (B 138), U-step | 86 | E14-005 (:409) | justified |
| 168 | `discover` | call assert | S 166 (B 140), R-surface | 87 | E14-006 (:411), the grid step on a recorded catalog | justified |
| 172 | `discover` | call assert | S 170 (B 144), R-surface | 88 | E14-007 (:420) | justified |
| 254 | `discover` | call | S 252 (B 224), U-step | 89 | E14-032, E14-034 (:722, :728) | justified |

Informational: line 242 import parse (E14-031, test_e14.cpp:622-627).

## e15

| now | name | kind | disposition row | map line | replacement found | verdict |
|---|---|---|---|---|---|---|
| 66 | `RX.LINUX` | read (in `bound_seen`) | **new** (appended) | - | tests/r6/e15/residual_e15.py:85 checks the Windows form `127.0.0.1:<port>` only; E15 tests are Windows-only by amendments/001.md (lsof not ported) | justified |
| 91, 109, 119 | `RX.poll_process` | call | S 66, 84, 94, R-surface (R13) | - | residual_e15.py:62, :79, :89 | justified |
| 131 | `RX.subprocess` | read (save) | S 105-112, R-surface (R13) | - | residual_e15.py:98 | justified |
| 134, 138 | `RX.subprocess.run` | set (patch, restore) | S 105, 108, 112, R-surface (R13) | - | residual_e15.py:101, :105 | justified |
| 141 | `RX.bound_command` | call | **new** (appended) | - | residual_e15.py:108 matches `cmd[0] == "powershell.exe"` instead of the first four argv items of `bound_command(0)` | justified (weaker match, Windows-only) |
| 153 | `RX.POLLER_START_TRIES`, `RX.POLLER_RETRY_WAIT_S` | read | S 128, R-surface (R13) | - | residual_e15.py:129 | justified |
| 158, 162, 167 | `RX.bound_rows` | call | S 132, 136, 141, R-surface (R13) | - | residual_e15.py:133, :137, :142 | justified |
| 179 | `RX.poll_process` | call | S 153, R-surface (R13) | - | residual_e15.py:155 | justified |
| 189 | `run_unit` | call | S 163, R-surface (R13) | - | residual_e15.py:150-166 (the step list's `run_unit` on the real poller) | justified |
| 264 | `canary` (two calls) | call | S 238 (B 162, 162), R-surface | 62 | `canaryOf` recomputed in test_e15.cpp:45, checked :81-84 | justified |
| 265 | `canary` | call assert | S 239 (B 163), R-surface | 63 | as above | justified |
| 285, 286 | `DEVIATIONS` | read assert | S 259, 260, R-describe | - | test_e15.cpp:52-53 (describe) | justified |
| 324, 332 | `RX.exe` | call | S 298, 306, U-fixture | - | test_e15_dry_run.cpp:44 (`--dev-bin` required) | justified |
| 333 | `RX.qt_path_env` | call | S 307, U-fixture | - | as above | justified |
| 384 | `discover` | call | S 335 (B 258), U-step | 64 | E15-007 (test_e15.cpp:104) | justified |

Informational: line 20 imports `run_experiment as RX` at module level (the `RX` rows above).

## e26

| now | name | kind | disposition row | map line | replacement found | verdict |
|---|---|---|---|---|---|---|
| 73 | `control_check` | call | B 71, test-mode surface or R-surface (R11) | 36 | test-mode surface: `entry analyze --entry E26 --mode dry` on steps.json with `context.dry_run` false judges planted arms (e26.cpp:346-436); E26-001 (test_e26.cpp:181) | justified |
| 74 | `CONTROL` | read assert | S 72, R-describe | - | test_e26.cpp:171 (describe CONTROL) | justified |
| 76 | `release_problems` | call assert | B 74 | 37 | E26-002 (test_e26.cpp:183) | justified |
| 77, 92, 102, 108, 112, 118, 121, 126, 133, 139, 145 | `judge` | call | B 75, 90, 100, 106, 110, 116, 119, 124, 131, 137, 143 | 38-49 | E26-003, 008, 009, 010, 011, 012, 013, 014, 015, 016, 017 (test_e26.cpp:189-282) | justified |
| 117, 121 | `CONTROL` | read setup | S 115, 119, R-describe | - | describe CONTROL; impure and missed control cases E26-012, E26-013 | justified |
| 124 | `plant_control` | call | B 122, U-fixture | 45 | the test plants the token into the arm folder, E26-014 (:254) | justified |

Informational: line 152 import parse (E26-018, test_e26.cpp:284-288).

## Baseline sites (docs/lab/round7/residual-python-baseline.md, 31 sites)

| entry | baseline line -> now | name | map line | named replacement exists |
|---|---|---|---|---|
| e10 | 111 -> 113 | request | 74 | yes: E10-003 test_e10.cpp:376 |
| e60 | 93 -> 95 | make_cases | 67 | yes: fixtures/root-dry |
| e60 | 120 -> 122 | make_cases | 68 | yes: E60-001 test_e60.cpp:300 |
| e60 | 127 -> 129 | SONG_IDS | 69 | yes: override test_e60.cpp:38 |
| e60 | 134 -> 136, 135 -> 137, 139 -> 141 | CASES | 70, 71, 72 | yes: fixtures/root-small |
| e60 | 163 -> 165 | make_cases | 73 | yes |
| e14 | 133 -> 161, 138 -> 166 | schedule | 85, 86 | yes: E14-004 :407, E14-005 :409 |
| e14 | 140 -> 168, 144 -> 172 | discover | 87, 88 | yes: E14-006 :411, E14-007 :420 |
| e14 | 224 -> 254 | discover | 89 | yes: E14-032 :722, E14-034 :728 |
| e15 | 162, 162 -> 264; 163 -> 265 | canary | 62, 63 | yes: canaryOf test_e15.cpp:45, :81-84 |
| e15 | 258 -> 384 | discover | 64 | yes: E15-007 test_e15.cpp:104 |
| e26 | 71 -> 73 | control_check | 36 | yes: E26-001 :181 |
| e26 | 74 -> 76 | release_problems | 37 | yes: E26-002 :183 |
| e26 | 75, 90, 100, 106, 110, 116, 119, 124, 131, 137, 143 | judge | 38-44, 46-49 | yes: E26-003..017 |
| e26 | 122 -> 124 | plant_control | 45 | yes: E26-014 :254 |

Every baseline site has a map line and every id the maps name exists in the programs (grep of `"E1x-NNN"`).

## Summary

New sites appended to contracts/residual-dispositions.md ("added by the T002 re-scan at cac9854ca"):
- e14 line 131: `RX.exe` (in `has_ws`), U-fixture.
- e14 line 141: `RX.exe` (in `build_catalog`), U-fixture.
- e14 line 143: `RX.qt_path_env`, U-fixture.
- e15 line 66: `RX.LINUX` (in `bound_seen`), R-surface (R13), Windows only per amendments/001.md.
- e15 line 141: `RX.bound_command`, R-surface (R13).

Not justified: none.

Notes (kind not met, property checked): e60 95 (R-surface done as a planted fixture); e14 155-158 (R-describe, but
describe has no EXPECTED: the frozen contract table is the source); e15 141 (the residual matches only `powershell.exe`,
weaker than the old four-item argv prefix).
