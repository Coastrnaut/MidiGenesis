# Tasks: Numbers are read the same on systems that use a decimal comma

**Input**: `specs/4012-mg-4012-numeric-locale-fixed/` (spec, plan, research, data-model, contracts/plain-decimal.md, quickstart)

**Tests**: requested (FR-009). **Rule**: no build or test before the lead names a slot; a box is ticked only from a named log
under `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4012/`. Linux steps run in the Linux CI job or on a Linux machine named in the log.

## Phase 1: Setup

- [ ] T001 Build `mg_core`, `midigenesis_ws` and the test targets of the base through the build token (`-j 5`); log `mg-4012/build-base.log`
- [ ] T002 Ledger's first clause: on Linux with de_DE.UTF-8, run `midigenesis_ws compose --tempo 92.5` and `factory plan --cap-usd-eq 10 --cell-worst-usd-eq 1.90` on the base; record the stored tempo and the pinned worst case; log `mg-4012/ac1-before-fix.log` (if 92.5 is kept, AC-1 is refuted for the CLI and the call is kept as the guard; AC-6 stands)

## Phase 2: Foundational

- [ ] T003 Write tests/core/test_plain_decimal.cpp (`core.plain_decimal`, registered in tests/core's CMakeLists with SKIP_RETURN_CODE 77): accepted "10", "1.90", "0.50", "92.5"; refused "1,90", "1.90x", " 1.9", "1.9.0", ".5", "5.", "-1", ""; the same after setting a comma locale inside the process (de_DE.UTF-8, fr_FR.UTF-8, German_Germany.1252); none settable → print "not run: no comma locale" and return 77
- [ ] T004 Add src/core/plain_number.h/.cpp: `readPlainDecimal(std::string_view, double&)` per data-model.md ("one or more digits, then at most one point followed by one or more digits; read to the last character; no sign, space or comma"), with `std::from_chars`; `useCNumberFormat()` = `std::setlocale(LC_NUMERIC, "C")` only; add both files to mg_core's source list
- [ ] T005 Run T003; log `mg-4012/plain-decimal.log`; plant 06 (the end not checked in the reader): red on "1.90x"; green after revert; logs `mg-4012/plant-06-red.log`, `plant-06-green.log`

## Phase 3: User Story 1 - the cap is pinned as written (P1) 🎯 MVP

- [ ] T006 [US1] Write tests/cli/numeric_locale.cmake (`cli.numeric_locale`, registered in tests/cli/CMakeLists.txt with `-DWS=$<TARGET_FILE:midigenesis_ws>`, SKIP_RETURN_CODE 77): finds a comma locale with `locale -a`; none → "not run: no comma locale" and 77, or failure when `MG_REQUIRE_COMMA_LOCALE=1`; on Windows registered to skip with the same line. Factory cases: `factory plan --cap-usd-eq 10 --cell-worst-usd-eq 1.90` pins 10 and 1.9 in run.json and allows 5 cells; 0.50 → 0.5; "1.90x" and "1,90" refused with today's message, no run.json; a run.json pinned earlier reads back unchanged (US1 AS1-AS4)
- [ ] T007 [US1] In src/ai/factory/factory_run.cpp:568 replace `std::strtod` with `readPlainDecimal` (the character check stays); in src/cli/factory_batch_cli.cpp:97 `percent` uses it
- [ ] T008 [US1] Move the other money and limit reads, each keeping its message and range: src/cli/lifecycle_cli.cpp:153-155, :185-186; tools/evidence/spend_stream.cpp:185; tools/evidence/lane_switch.cpp:264; tools/evidence/poll/poll_main.cpp:440, :482
- [ ] T009 [US1] Plant 05 (factory_run back to strtod): red in the CI comma-locale run (pinned 1); green after revert; logs `mg-4012/plant-05-red.log`, `plant-05-green.log`

## Phase 4: User Story 2 - a decimal tempo keeps its decimals (P1)

- [ ] T010 [US2] Add to tests/cli/numeric_locale.cmake: `compose --tempo 92.5` and a brief with "92.5 bpm" in its prompt text each store 648649 microseconds per quarter note (US2 AS1-AS2)
- [ ] T011 [US2] Call `useCNumberFormat()` on the line after the application object in src/cli_ws/main.cpp (both objects), src/cli_ws/mcp_main.cpp, src/gui/main.cpp, src/visualhost/main.cpp and tests/tools/real_validation_main.cpp; --tempo at src/cli_ws/ws_cli.cpp:2424 read with `readPlainDecimal` (message "--tempo must lie in 40..200 BPM" kept); :2394 ignores an unreadable value as today
- [ ] T012 [US2] Plant 01 (the call removed): AC-1 and AC-5 red in the comma-locale run; green after revert; logs `mg-4012/plant-01-red.log`, `plant-01-green.log`

## Phase 5: User Story 3 - every program fixes the format (P2)

- [ ] T013 [US3] Add the row `governance.numeric_locale_calls` to the source check in tools/repo_check: the six files call `useCNumberFormat()` on the line after the application object; any file under src or tests/tools/real_validation_main.cpp that makes one without it is red
- [ ] T014 [US3] Add to tests/cli/numeric_locale.cmake: the over-limit tempo line prints "210.5 BPM"; the interface language unchanged (LC_MESSAGES of the comma locale still reported); one fixed plan's MIDI hash equal under C and the comma locale; MGL and MusicXML bytes compared as a guard (US3 AS2-AS4)
- [ ] T015 [US3] In .github/workflows/linux-ci.yml shard job: a step "Make the comma locale (MG-4012)" before "Test Release (offscreen)" that makes de_DE.UTF-8, and `MG_REQUIRE_COMMA_LOCALE: "1"` on the test step
- [ ] T016 [US3] Plants 02 (the call before the object), 03 (the locale set again after the call), 04 (all locale settings set instead of LC_NUMERIC): each red on its test (AC-2, AC-3, AC-4); green after revert; logs `mg-4012/plant-0N-red.log`, `plant-0N-green.log`

## Phase 6: Polish

- [ ] T017 Windows sameness: the area tests of factory, CLI and studio plus `ctest --preset agent-ninja-product` through the test token; `cli.numeric_locale` listed as Skipped by name; logs `mg-4012/targeted.log`, `mg-4012/product.log`
- [ ] T018 Run /speckit-converge through the Skill tool (no new person-visible text; say so in converge.md)
- [ ] T019 Renew the generated lists (tests/test-audit.tsv) in a separate last commit; log `mg-4012/lists.log`

## Dependencies

T001 → T002 → T003 (red: no reader) → T004 → T005 → US1 (T006 red → T007-T009) → US2 (T010 red → T011-T012) → US3
(T013-T016) → T017-T019. The comma-locale plants (01, 03, 05) are shown red in the Linux CI run of the part's branch or on a
Linux machine; their logs name where.

## Parallel opportunities

T003 and T006 are separate files; T008's files are disjoint from T007's.

## Implementation strategy

MVP: the reader and AC-6 (US1), which protects money even before the call lands; then the call (US2) and the guards (US3).
