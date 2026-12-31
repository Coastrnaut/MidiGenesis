# Tasks: Machine-readable reason codes on song-flow launch refusals (MG-1379)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/song-launch-refusal.md

**Test regex (targeted run)**: `^(backlog\.cap_0093\.|cli\.studio_song_launch$|cli\.r6_studio_song$)`

New test name: `backlog.cap_0093.ac01_emit_reason_code_dry_run_refusal` (Qt CLI program `studio_song_reason_code`).
No new CLI command or MCP tool; one new output field (`reason_code`) on an existing command.

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1379-mg-1379-privacy-provider-studio-song-cli-system-present/RESUME.md (answered 2026-12-30: not needed, the state is in the commits)

## Phase 2: Foundational

- [ ] T002 Add a third parameter `const std::string& reasonCode = ""` to `launchPrerequisites` in src/cli/studio/studio_song_launch.h and update its comment: "`reason_code` present only when `status` is `refused`; equal to the envelope's `error.code`; non-empty"

## Phase 3: User Story 1 - refused launch carries a machine-readable code (P1)

**Independent test**: `backlog.cap_0093.ac01_emit_reason_code_dry_run_refusal`

- [ ] T003 [US1] In src/cli/studio/studio_song_launch.cpp write `reason_code = reasonCode` on the one `refused` item (consent or budget) only when `reasonCode` is non-empty; leave every `detail` text and the `ok`/`not_checked` items byte-identical
- [ ] T004 [US1] In src/cli/studio/studio_song.cpp (error result near line 583-585) pass `failure.code` to `launchPrerequisites` and set `er["fallback"]["reason_code"] = failure.code` only for `consent_required` and `budget_refused`; leave the `would_send` call (line ~558), the provider-failure path, the refused-plan path, dispatch, consent, budget and reservation code unchanged (no send, no reservation, no resend, no provider/key/offline switch)
- [ ] T005 [US1] Extend the `prerequisites` description in the output schema of src/cli/studio/studio_song.cpp (line ~950) with "a refused item also has reason_code, the error's code" and the `fallback` description if listed
- [ ] T006 [US1] Write tests/cli/studio/song/song_reason_code_check.cpp (harness as tests/cli/studio/song/song_launch_check.cpp: in process through `mg::wscli::run`, mock scripts only): (a) no consent, dry run: exit 8, consent `refused` with `reason_code == error.code == "studio.consent.required"`, budget `not_checked` without `reason_code`, `fallback.reason_code` equal; (b) consent, no budget session: exit 9, `studio.budget.no_session`; (c) consent, `studio budget set --session studio --max-output-tokens 1`: exit 9, `studio.budget.exhausted`, distinct from (b); (d) consent and admitting budget: `would_send`, no item has `reason_code`; (e) (a)-(c) again without `--dry-run`: same codes; (f) a planted copy of (b)'s result with `reason_code` removed is rejected by the same check function; every run: `calls` 0, no song branch, `usage.requests == 0` for the `studio` session in `studio budget show --json` (when a session exists); every `reason_code` is a dotted identifier of lower-case letters, digits, `_` and `.` only (FR-008); every `detail` and `fallback.reason` equals the MG-2870 text of the same run shape (strings in src/cli/studio/studio_song_launch.cpp, FR-004); prints `studio_song_reason_code: OK`
- [ ] T007 [US1] Register `mg_test_program(mg_qt_tests studio_song_reason_code cli/studio/song/song_reason_code_check.cpp)`, link `mg_core mg_ws_cli Qt6::Core`, `mg_apply_flags`, `add_test(NAME backlog.cap_0093.ac01_emit_reason_code_dry_run_refusal COMMAND mg_qt_tests studio_song_reason_code "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/studio_song_reason_code")` with `PASS_REGULAR_EXPRESSION "studio_song_reason_code: OK" TIMEOUT 600 ENVIRONMENT "${_mg_script_env}"` in tests/cli/CMakeLists.txt after the cli.studio_song_launch block (line ~1701)

## Phase 4: Polish

- [ ] T008 Leave tests/resources/generated/reference/cli/command-catalog.md for the lead to regenerate on main (cmake/regen_generated.cmake); note it in RESUME.md and the hand-back; add rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops the new test (answered 2026-12-30: the catalogue is regenerated in the last commit of the branch)
- [x] T009 Run the targeted regex through the test token (`-LE generated-staleness`), record results in RESUME.md, then remove specs/1379-mg-1379-privacy-provider-studio-song-cli-system-present/RESUME.md before hand-back (test log closeout/group-1-logs/t12-named-tests.log, 2026-12-31: green; there is no RESUME.md)

## Dependencies

T002 -> T003 -> T004 -> T005; T004 -> T006 -> T007 -> T009; T008 any time after T005.

## Parallel examples

- T005 (schema text) and T006 (test program) touch different files and can be written side by side once T004 is in.

## Implementation strategy

One story, one increment: helper change, call-site change, test.
