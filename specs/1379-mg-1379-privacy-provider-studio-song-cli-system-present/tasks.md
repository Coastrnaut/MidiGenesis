# Tasks: Machine-readable reason codes on song-flow launch refusals (MG-1379)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/song-launch-refusal.md

**Test regex (targeted run)**: `^(backlog\.cap_0093\.|cli\.studio_song_launch$|cli\.r6_studio_song$)`

New test name: `backlog.cap_0093.ac01_emit_reason_code_dry_run_refusal` (Qt CLI program `studio_song_reason_code`).
No new CLI command or MCP tool; one new output field (`reason_code`) on an existing command.

## Phase 1: Setup

- [x] T001 No RESUME.md: the commits and this list hold the state

## Phase 2: Foundational

- [x] T002 Add a third parameter `const std::string& reasonCode = ""` to `launchPrerequisites` in src/cli/studio/studio_song_launch.h and update its comment: "`reason_code` present only when `status` is `refused`; equal to the envelope's `error.code`; non-empty"

## Phase 3: User Story 1 - refused launch carries a machine-readable code (P1)

**Independent test**: `backlog.cap_0093.ac01_emit_reason_code_dry_run_refusal`

- [x] T003 [US1] src/cli/studio/studio_song_launch.cpp writes `reason_code` on the one `refused` item (consent or budget) when a code is given; `ok` and `not_checked` items never have one. Two details have a second wording: the brief item of a launch refused before a draft exists ("the brief was read; nothing was saved"), and the consent item when the consent record can't be read ("the consent record cannot be read")
- [x] T004 [US1] src/cli/studio/studio_song.cpp: a new flow that will ask a provider for its plan checks consent and budget before its draft exists (the same check and error as the send), so a refusal leaves no draft branch, flow record or saved brief. That refusal, and one at the send, give the error's code to `launchPrerequisites` and to `fallback.reason_code`. What is refused, sent, reserved or switched stays as it was
- [x] T005 [US1] Extend the `prerequisites` description in the output schema of src/cli/studio/studio_song.cpp (line ~950) with "a refused item also has reason_code, the error's code" and the `fallback` description if listed
- [x] T006 [US1] tests/cli/studio/song/song_reason_code_check.cpp (in process, mock scripts only): no consent (exit 8, `studio.consent.required`), no budget session (exit 9, `studio.budget.no_session`), budget used up (exit 9, `studio.budget.exhausted`), each with and without `--dry-run`: the refused item and `fallback` carry the envelope's code, no other item has one, every detail is the expected sentence, 0 calls, no song branch, and `studio budget show` answers the same before and after. After a refusal, consent and a budget let the same command start. A consent record that can't be read gives its own code. The admitting run has no code. A result whose refused item has prose only is rejected by the same check. Prints `studio_song_reason_code: OK`
- [x] T007 [US1] Register `mg_test_program(mg_qt_tests studio_song_reason_code cli/studio/song/song_reason_code_check.cpp)`, link `mg_core mg_ws_cli Qt6::Core`, `mg_apply_flags`, `add_test(NAME backlog.cap_0093.ac01_emit_reason_code_dry_run_refusal COMMAND mg_qt_tests studio_song_reason_code "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/studio_song_reason_code")` with `PASS_REGULAR_EXPRESSION "studio_song_reason_code: OK" TIMEOUT 600 ENVIRONMENT "${_mg_script_env}"` in tests/cli/CMakeLists.txt after the cli.studio_song_launch block (line ~1701)

## Phase 4: Polish

- [x] T008 The command catalogue is regenerated in the lists commit of the branch (a484c3e220); core-step-dropped-tests.tsv needs no row
- [x] T009 Run the targeted regex through the test token (`-LE generated-staleness`), record results in RESUME.md, then remove specs/1379-mg-1379-privacy-provider-studio-song-cli-system-present/RESUME.md before hand-back (test log closeout/group-1-logs/t12-named-tests.log, 2026-12-31: green; there is no RESUME.md)

## Dependencies

T002 -> T003 -> T004 -> T005; T004 -> T006 -> T007 -> T009; T008 any time after T005.

## Parallel examples

- T005 (schema text) and T006 (test program) touch different files and can be written side by side once T004 is in.

## Implementation strategy

One story, one increment: helper change, call-site change, test.
