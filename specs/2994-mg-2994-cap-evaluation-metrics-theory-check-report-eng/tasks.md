---
description: "Task list for MG-2994 theory check report"
---

# Tasks: MG-2994 Theory check report

**Input**: `specs/2994-mg-2994-cap-evaluation-metrics-theory-check-report-eng/` (plan.md, spec.md, data-model.md, contracts/check-report.md)

**Tests**: requested. **Feature CTest regex**: `^backlog\.mg_2994\.ac01_(report_named_located|planted)$` (covers AC-1..AC-6: CX015-0035, CX015-0151, CX015-0197, CX015-0201, CX015-0203, CX015-0221) | **Regression regex**: `^(cli\.r6_theory_|cli\.studio_theory_|core\.r6_studio_catalog_|governance\.interface_index)`

**Planted faults**: six mutated copies of a good report: one entry without `definitions_version`; one entry with `located_notes: []`; one located note without its track; the rule list without `vl.unresolved_seventh` while the check marked it not applicable; one cadence entry without its kind; one without its reading. Each must fail the validator.

## Phase 1: Setup

- [x] T001 Create `include/midigenesis/theory/check_report.h` declaring `Json checkReport(const Json& checkResult, const Composition* song)` and `src/theory/check_report.cpp` with the fixed convention table (vl.* -> theory-definitions.md sections 3-10, `vl.dim_to_perfect_fifth` -> theory-definitions-v2.md V11, `cad.type` -> section 11, `metric.voice.*` -> "voice.* formulas version 1")

## Phase 2: User Story 1 - each finding says rule, version and notes (P1)

- [x] T002 [US1] Entries in `src/theory/check_report.cpp`: family (definitions | metric | cadence); scope from `evidence.scope` ("sourced" | "convention"), "metric" for metric findings, "classification" for cadence; definitions_version from the hash (v1 or v2), metric: formula version and `definitions_sha256: null`
- [x] T003 [US1] Located notes in `src/theory/check_report.cpp`: from `voices`/`tracks` and `evidence.from/to` (role from/to) or the single pitch and tick (role at); no pitch -> one note per voice, pitch null, pitch_name "pitch not recorded"; bar and beat from the tick and the song meter (note lists: the list's meter); local sharp spelling, 60 = "C4"
- [x] T004 [US1] Wire `--report` in `src/cli/studio/studio_theory.cpp`: `check.flags = {"details", "report"}` (line 844), `j["report"] = theory::checkReport(j, song)` after line 339, catalog params/output schema entries at lines 722-743

## Phase 3: User Story 2 - rules that cannot apply are marked (P1)

- [x] T005 [US2] Rule lines in `src/theory/check_report.cpp`: one per selected rule from `rule_outcomes` ("findings | classified | clean | not_applicable | refused"); not-applicable reasons and causes from each family's `not_applicable` list, tick-level entries with bar and beat; refusals[] with family, code and message
- [x] **text changed 12-31, to be read again** T006 [US2] Write `tests/r6/theory/cli/theory_report_cli.cmake` (include `theory_cli_common.cmake`): mode `report` (main-01 song, the dev fixture with a parallel fifth, a note list without a chord map; FR-002 fields on every entry; one rule line per selected rule; `--rules vl.parallel_fifths` lists one rule; result without `--report` equals the result with it minus `report`); mode `planted` per the planted faults; report under 50 ms per song (timestamps around the call)
- [x] **text changed 12-31, to be read again** T007 [US2] Register `backlog.mg_2994.ac01_report_named_located` and `backlog.mg_2994.ac01_planted` in `tests/cli/CMakeLists.txt` after line 1213 (PASS "theory_report: OK report", "theory_report: OK planted \\(6 rejected\\)"), TIMEOUT 300, Qt PATH environment as the MG-2700 tests

## Phase 4: Polish

- [x] T008 Regenerate `tests/resources/generated/reference/cli/command-catalog.md` (`cmake -DCLASS=catalogs "-DREASON=MG-2994 --report" -P cmake/goldens_update.cmake`) and `tests/resources/generated/reference/interfaces/interface-index.json` (interface index `MODE=write`) (gate 4c review 2026-12-25: command-catalog.md:17184 and interface-index.json:7671 carry --report and mg.theory.check_report/1; governance.interface_index passed in gate 4c)
- [x] T009 Run the feature and regression regexes plus `ctest --preset agent-ninja-product`; record results in `specs/2994-mg-2994-cap-evaluation-metrics-theory-check-report-eng/evidence/results.md` (gate 4c review 2026-12-25: every feature and regression test passed in gate 4c's product run (the agent-ninja-product scope); written to evidence/results.md)

## Dependencies

T001 -> T002 -> T003 -> T004; T005 after T001; T006/T007 after T004 and T005; T008 after T004; T009 last.

## Parallel examples

T005 (rule lines) beside T002-T003 (entries) in separate functions; T006 can be written while T004 is built.

## Implementation strategy

One branch, about 2.5 h; the studio theory view display is a separate studio window split.

## Phase 5: cadence kind and reading (built 2026-12-31 on feat/night-group-4)

d020c10710 is on main as abb5ab6e3d; nothing of it is repeated here.

- [x] T010 [US1] tests/r6/theory/cli/theory_report_cli.cmake, mode report: the list of reading, tick and kind of main-01's cadence entries
  equals the one read from the check's two cadence reports. Wrong programs it catches: the two readings mixed up; one reading left out;
  a fixed kind. Mode planted: an entry without its kind and one without its reading are refused (6 rejected).
- [x] T011 [US1] `checkReport` in src/theory/check_report.cpp.
- [x] T012 Run the feature and regression regexes in a build. Way in: `studio theory check --report`. No golden changes (no golden holds a
  report); generated lists to renew: none (the catalogue describes `report` without its fields).

T010 and T011 are in the code; no gate has run them yet, and they stay open until an outside reader has read them. After the first run a line was
added to mode report: `notes_input` names no reading (not built).

First run 2026-12-31 (logs C:/GIT/MidiGenesis-tmp/group-logs/g4p1/): test-1.log green. The user path now asks for exactly seven parallel fifths and one cadence (PAC, chord_map); before, its song
had no cadence, so its cadence check could not fail (test-3.log).
