# Tasks: transition information report (MG-1973)

**Input**: specs/1973-mg-1973-mgl-plan-and-diagnostics-system-interact/ (plan.md, spec.md, research.md, data-model.md, contracts/transitions-cli.md)

**Tests**: requested by the ledger acceptance.

**Feature CTest regex**: `^(mgl\.transition_report|cli\.mgl_transitions_(set|out_refused|json))$`; touched areas: the
MGL and CLI suites (src/mgl and src/cli change) and `ctest --preset agent-ninja-product` (tests/ and CMake change).

**Planted faults** (run once each, record the failing test in research.md, revert):
- F1: muted overrides counted as playing → `mgl.transition_report` case muted fails.
- F2: only the section before a change is looked at → case detect fails (the intro-to-verse change, whose riser is in the later section, is missed).
- F3: the CLI returns exit 1 when any song has none → `cli.mgl_transitions_set` fails.

## Phase 1: Setup

- [X] T001 [P] Create fixtures in tests/fixtures/mgl/mg1973/: with_riser.mgl (intro, verse, chorus; a track plays `riser_build` only in a verse override, so both changes intro-verse and verse-chorus carry it (spec User Story 1 scenario 1)), none_a.mgl and none_b.mgl (three sections, no transition engine), one_section.mgl, muted_riser.mgl (riser override muted), invalid.mgl (unknown engine); and a set/ subfolder with copies of with_riser, none_a, none_b for the 3-plan case (reader tick00, 2026-12-24: tests/fixtures/mgl/mg1973/ six files plus set/ with with_riser, none_a, none_b)
- [X] T002 Re-run the configure preset after adding src/mgl/transition_report.cpp (the src/mgl glob picks it up) (reader tick00, 2026-12-24: src/mgl/transition_report.cpp built; mgl.transition_report Passed in gate 2 test-product.log)

## Phase 2: Foundational

- [X] T003 Create include/midigenesis/mgl/transition_report.h and src/mgl/transition_report.cpp (Qt-free): `TransitionEntry transitionEntry(const std::string& file, std::string_view source, const gen::GeneratorRegistry&)` parsing with `mgl::parseAny`, validating with `mgl::checkPlan`, and building the entry ("none = checked && changes.size() > 0 && every change has no engine"); `Json transitionReportJson(const std::vector<TransitionEntry>&)` with schema `mg.transition_report/1` and summary {songs, with, without, notChecked} (reader tick00, 2026-12-24: include/midigenesis/mgl/transition_report.h, src/mgl/transition_report.cpp:138 JSON)
- [X] T004 Detection in src/mgl/transition_report.cpp: per section, a track plays the override engine (or the track ENGINE when the override sets none) unless the override is `mute`; section has a transition when any playing engine's registry category is `transition` (unknown ids: not a transition); change (A,B) lists engines of A and B, deduplicated, sorted (reader tick00, 2026-12-24: src/mgl/transition_report.cpp:18-33)

## Phase 3: User Story 1 - Songs with none reported as information (P1) MVP

**Independent test**: `mgl.transition_report`, `cli.mgl_transitions_set`

- [X] T005 [US1] tests/mgl/transition_report_check.cpp cases detect, none, one_section, muted, invalid per spec User Story 1 and Edge Cases; register `mgl.transition_report` in tests/mgl/CMakeLists.txt (TIMEOUT 300) with its honesty entry in tests/r6/end_user_paths/honesty-reasons.json (reader tick00, 2026-12-24: tests/mgl/CMakeLists.txt:958-959; mgl.transition_report Passed in gate 2; covered by the mg_core_tests.exe program entry, governance.r6_test_honesty Passed)
- [X] T006 [US1] Add `cmdTransitions` to src/cli/mgl_cli.cpp and dispatch `if (sub == "transitions")` next to validate/format (~line 1220); inputs files and folders (recursive `*.mgl`, `*.json`, sorted generic path), text lines per contracts/transitions-cli.md ending "(information)" for songs with none, summary line, `--json`; exit 0 except usage errors (exit 2); update the mgl usage text and its golden if pinned (reader tick00, 2026-12-24: src/cli/mgl_cli.cpp:985-1034, :1450, usage :115)
- [X] T007 [US1] CLI tests with the `mg_mgl_cli` helper in tests/mgl/CMakeLists.txt (where `lint_json` is defined; names become `cli.mgl_<name>`): `transitions_set` (set/ folder: exit 0, names none_a and none_b, summary "songs 3, with a transition 1, without 2, not checked 0") and `transitions_json` (schema string present) (reader tick00, 2026-12-24: cli.mgl_transitions_set and cli.mgl_transitions_json Passed in gate 2)

## Phase 4: User Story 2 - Read-only, frozen record untouched (P1)

**Independent test**: `cli.mgl_transitions_out_refused`, `mgl.transition_report` case readonly

- [X] T008 [US2] `--out <file>` in src/cli/mgl_cli.cpp: refuse with exit 2 when its canonical path equals an input's; otherwise write the report there (reader tick00, 2026-12-24: src/cli/mgl_cli.cpp:1016, :1031)
- [X] T009 [US2] Case readonly in tests/mgl/transition_report_check.cpp: SHA-256 of each mg1973 fixture before and after building the report are equal; CLI test `transitions_out_refused`; no test path names the E17 record (reader tick00, 2026-12-24: tests/mgl/transition_report_check.cpp:101; mgl.transition_report and cli.mgl_transitions_out_refused Passed in gate 2)

## Phase 5: Polish

- [X] T010 Timing check in the readonly case: 1,000 in-memory copies of with_riser.mgl report within 60 s (reader tick00, 2026-12-24: tests/mgl/transition_report_check.cpp:93-100; mgl.transition_report Passed in gate 2)
- [X] T011 Update the interface index if CLI commands are indexed (tests/governance/interface_index/interface_index.cmake) and the CLI reference doc that lists mgl subcommands (reader tick00, 2026-12-24: docs/mgl/README.md:170; mgl subcommands are not in interface-index.json, governance.interface_index Passed)
- [x] T012 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 5411 and 5412 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Run planted faults F1-F3, record in research.md, revert
- [X] T013 Run the feature regex and touched-area tests through the test token (reader tick00, 2026-12-24: all four feature-regex tests Passed in .autonomy/evidence/MG-1807/20261224T082002Z/test-product.log, 100% passed)

## Dependencies

T001-T004 first; US1 then US2 (both edit mgl_cli.cpp); Phase 5 last. T001 parallel with T003.

## Implementation strategy

US1 is the MVP; US2 adds the output file and proves the inputs stay unchanged. Planner placement is a proposed separate id.
