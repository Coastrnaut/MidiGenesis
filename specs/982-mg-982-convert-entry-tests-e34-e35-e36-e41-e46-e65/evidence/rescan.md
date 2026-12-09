# MG-982 T002: re-scan of the old tests at the merge-base (cac9854ca)

Files scanned: `tests/r6/e34/test_e34.py`, `e35`, `e36`, `e41`, `e46`, `e65` (`test_eNN.py`) as committed at cac9854ca
(the branch tree equals it). Every file changed since the baseline commit caac7aaba of
`docs/lab/round7/residual-python-baseline.md`; current lines (now) are given, with the scan lines (S) of the
dispositions file where they differ.

## Rule used

Round 7 plan section 8.5 (`docs/lab/engineering/rounds/round7/round7-plan.md`): every `mod.<name>` occurrence that sets a
module attribute, calls an `analysis.py` function other than `analyze`, or reads a module attribute (setup reads
included, as the 8.5 counts show), with the `MOD`, `mod2` and `self.mod` aliases, plus, for this feature, every read of
the `analysis.py` text (`ANALYSIS.read_text`, and the planted-copy edits built from it). Method: a Python `ast` walk
(Attribute nodes on an alias name; Store = set, call target = call, otherwise read, marked `assert` inside `c.expect` or
`setup`), one row per (line, name), a grep for `ANALYSIS`, `analysis.py`, `text.replace`, and a reading of each file for
other aliases (`load().<name>`). `oracle_runner.load()` (the runner, not `analysis.py`; e34 104, e36 179, e41 143) is
listed for information only.

Counts (per line and name, `mod` sites; 8.5 table in brackets): e34 0 set/call + 2 reads (0 + 2), 1 text read; e35
0 + 2 (0 + 2), 2 text reads (one with an edit); e36 0 + 2 (0 + 2), 1 text read; e41 0 + 3 (0 + 3), 2 text reads (one
with an edit) and 1 `load().SUITES` read beyond the rule; e46 0 + 12 (0 + 12), 2 text reads (one with edits); e65
1 + 3 (1 + 3), 2 text reads (one with edits).

Dispositions: `contracts/residual-dispositions.md` (rows by entry; "new" = appended by this re-scan). Maps:
`evidence/test_eNN.assertion-map.md`.

## e34

| now | name | kind | disposition row | replacement found | verdict |
|---|---|---|---|---|---|
| 92, 93 | `ARMS` | read assert | S 89, 90, R-describe | E34-001, test_e34.cpp:294-300 (describe ARMS) | justified |
| 160 | `ANALYSIS.read_text` (import parse) | text read | S 157-159, R-source | tests/r6/e34/residual_e34.py:22-27, run as E34-028 (test_e34.cpp:493) | justified |

## e35

| now | name | kind | disposition row | replacement found | verdict |
|---|---|---|---|---|---|
| 113 | `PER_TOOL`, `PATHS` | read assert | S 111, R-describe | E35-01, test_e35.cpp:119-122 | justified |
| 84-86 | `ANALYSIS.read_text`, `text.count("PER_TOOL = 200")` assertion, `text.replace(... "PER_TOOL = 2")` | text read and planted-copy edit | S 82-83, U-override (`overrides/bounded.json`) | no override file exists (tests/r6/e35 has e35.cmake, test_e35.cpp, test_e35.py, test_e35_entry.py only); the site still runs in the old Python as research.r6_e35_dry_run (tests/r6/e35/e35.cmake:18-21) | not justified yet (tasks.md T015 open) |
| 207 | `ANALYSIS.read_text` (import parse) | text read | S 180-182, R-source | C++ text check E35-OFFLINE (`offlineBlock`, test_e35.cpp:233; tests/harness/entry_run.h:428) | justified (R-source done in C++, no residual file) |

## e36

| now | name | kind | disposition row | replacement found | verdict |
|---|---|---|---|---|---|
| 171 | `SEEDS` | read assert | S 169, R-describe | E36-01, test_e36.cpp:185-188 | justified |
| 243 | `DEVIATIONS` | read assert | S 241, R-describe | E36-01 (size 3) | justified |
| 238 | `ANALYSIS.read_text` (import parse) | text read | S 236-238, R-source | E36-OFFLINE (test_e36.cpp:294) | justified (in C++) |

The old dry run (line 143, `EP.EntryRoot("E36")`) edits nothing; it still runs as research.r6_e36_dry_run.

## e41

| now | name | kind | disposition row | replacement found | verdict |
|---|---|---|---|---|---|
| 134 | `CASES`, `SEED` | read assert | S 128, R-describe | test_e41.cpp:175-177 and :329-332 (describe) | justified |
| 186 | `DEVIATIONS` | read assert | S 180, R-describe | E41-017, test_e41.cpp:439 | justified |
| 107-110 | `ANALYSIS.read_text`, `text.count("CASES = 1000")` assertion, `text.replace(... "CASES = 3")` | text read and planted-copy edit | S 101-102, U-override | `scripts/experiments/e41/test-overrides.json` `{"CASES": 3}` in the planted root (test_e41.cpp:515; E41-018 checks CASES overridable, :510) | justified |
| 109 | `load().SUITES` | read setup (another alias: a fresh module load) | **new** (appended) | describe SUITES, test_e41.cpp:513-514 | justified |
| 181 | `ANALYSIS.read_text` (import parse) | text read | S 175-177, R-source | E41-016, test_e41.cpp:434-438 | justified (in C++) |

## e46

| now | name | kind | disposition row | replacement found | verdict |
|---|---|---|---|---|---|
| 36, 37, 42 | `BARS`, `TRACKS`, `STAGES` (report builder) | read setup | S 34, 35, 40, U-fixture | planted reports built in test_e46.cpp (kStages :29, grid in the report builder :52-62) | justified |
| 117 | `BARS`, `TRACKS`, `ITERATIONS`, `WARMUP`, `CENSUSES` | read assert | S 115, R-describe | E46-01, test_e46.cpp:104-110 | justified |
| 139 | `LOAD` | read assert | S 137, R-describe | E46-06 (test_e46.cpp:135) compares with the hand-written text "single-process timings taken without load control" (equal to describe LOAD) | justified as a check; R-describe kind not met (a copy, not a describe read) |
| 146 | `STAGES` | read assert | S 144, R-describe | E46-09 over `kStages` (test_e46.cpp:29, :150-154), equal to describe STAGES | as line 139 |
| 150 | `NOT_MEASURABLE` | read assert | S 148, R-describe | E46-11 over a hand-written key list (test_e46.cpp:157-160), equal to describe NOT_MEASURABLE's keys | as line 139 |
| 185 | `DEVIATIONS` | read assert | S 183, R-describe | E46-02 (describe DEVIATIONS, test_e46.cpp:107) | justified |
| 89-93 | `ANALYSIS.read_text`, `text.count(old)` assertion, `text.replace` for the BOUNDS of lines 84-85: GRID, ITERATIONS | text read and planted-copy edits | S 87-89, U-override (`overrides/smoke.json`) | no override file exists; the site still runs in the old Python as research.r6_e46_dry_run (tests/r6/e46/e46.cmake:18-21) | not justified yet (T015 open) |
| 89-93 | the same edits of BARS and TRACKS (BOUNDS line 85) | planted-copy edits | **new** (appended; the existing row names "grid, iterations, warmup", but the old BOUNDS edit GRID, ITERATIONS, BARS and TRACKS and never WARMUP) | as above (BARS, TRACKS are overridable in describe) | not justified yet (T015 open) |
| 180 | `ANALYSIS.read_text` (import parse) | text read | S 178-180, R-source | E46-OFFLINE (test_e46.cpp:222) | justified (in C++) |

## e65

| now | name | kind | disposition row | map line | replacement found | verdict |
|---|---|---|---|---|---|---|
| 120 | `BRIEFS`, `PRESETS_EXPECTED`, `SEED` | read assert | S 118, R-describe | - | E65-01, test_e65.cpp:96-100 | justified |
| 121 | `BRIEFS` | set | S 119 (B 119), U-fixture if `entry analyze` accepts the plan, else R-surface | 34 | the override `{"BRIEFS":["main-01","main-02"]}` (kOverrides, test_e65.cpp:27, :94) plus the two-brief cells plan (:69-73); BRIEFS is overridable (tools/evidence/entries/e65.cpp:40) | justified |
| 91-95 | `ANALYSIS.read_text`, `text.count(old)` assertion, `text.replace` for BRIEFS and `presets[...][:1]` | text read and planted-copy edits | S 89-91, R-source (the row says "BRIEFS not overridable", which is no longer true) | no `residual_e65.py`; the site still runs in the old Python as research.r6_e65_dry_run (tests/r6/e65/e65.cmake:18-21). Both edits now have declared overrides (BRIEFS and PRESET_LIMIT, e65.cpp:40, :45) | not justified yet (T015 open) |
| 169 | `ANALYSIS.read_text` (import parse) | text read | S 167-169, R-source | E65-OFFLINE (test_e65.cpp:162) | - | justified (in C++) |

## Baseline sites (docs/lab/round7/residual-python-baseline.md)

| entry | baseline line -> now | name | map line | named replacement exists |
|---|---|---|---|---|
| e65 | 119 -> 121 | BRIEFS set | test_e65.assertion-map.md:34 | yes: kOverrides test_e65.cpp:27, overridesFile :94; describe BRIEFS overridable |

e34, e35, e36, e41 and e46 have no baseline site.

## Summary

New sites appended to contracts/residual-dispositions.md ("added by the T002 re-scan at cac9854ca"):
- e41 line 109: `load().SUITES` read in the bounded dry run (R-describe; test_e41.cpp:513-514).
- e46 lines 84-85/89-93: the planted-copy edits of BARS and TRACKS (U-override, pending T015).

Not justified (open with tasks.md T015, the dry runs of E35, E46 and E65 are still the old Python tests):
- e35 84-86: planted-copy edit of `PER_TOOL = 200` (no `overrides/bounded.json`).
- e46 89-93: planted-copy edits of GRID, ITERATIONS, BARS, TRACKS (no `overrides/smoke.json`).
- e65 91-95: planted-copy edits of BRIEFS and the preset cut (no residual file; both now overridable).

Kind not met but the property is checked: e46 139, 146, 150 (hand-written copies of LOAD, STAGES and NOT_MEASURABLE,
equal to the describe values, instead of describe reads). The R-source import checks of e35, e36, e41, e46 and e65 are
C++ text checks, not residual Python (only e34 keeps `residual_e34.py`).
