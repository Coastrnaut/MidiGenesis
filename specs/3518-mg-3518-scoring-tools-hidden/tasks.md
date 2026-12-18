# Tasks: Scoring tools are kept from the writer in a comparison (MG-3518)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/fullsong-comparison.md, quickstart.md
**Tests**: requested by the spec (SC-001..SC-004): mock fullsong runs and the records check.

## Phase 1: Setup

- [X] T001 Confirm the baseline: build agent-ninja-release and run `fullsong.fsa_*`, `fullsong.fsb_*` and `core.fullsong_records` on the unchanged branch (they pass), so later failures are this change's.

## Phase 2: Foundational

- [X] T002 Add `bool stoppedAtToolLimit = false;` to `WindowAttempt` in include/midigenesis/orchestration/full_song_workflow.h (data-model.md) and set it in src/orchestration/full_song_workflow.cpp to `lr.limitReached || lr.failure.code == "cli.max_turns"` beside `att.toolCalls` (research D5).

## Phase 3: User Story 1 - A comparison run offers the writer read-only tools only (P1)

**Goal**: `--comparison yes` gives every window only the five readers; the result records it.
**Independent test**: a mock tool_use run with `--comparison yes` sends only the five reader names and records `comparison: true` and `offered_tools`.

- [X] T003 [US1] Add `bool comparison = false;` to `FullsongOptions` and parse `--comparison yes|no` with the other yes/no options in tests/tools/real_validation.cpp; refuse (usage, exit 2) `yes` without `--variant tool_use` and with any of `--tool-subset`, `--request-bytes`, `--tool-result-bytes`, `--guard-families`, `--guard-families-sha256` (contract messages).
- [X] T004 [US1] Add `comparisonTools(registry, score, w, scope, planted)` in tests/tools/real_validation.cpp: the `windowTools` entries whose `identity.sideEffect == "read"`, in offer order, plus `window_check_draft` when planted.
- [X] T005 [US1] In tests/tools/real_validation.cpp set `o.windowToolSet` to `comparisonTools` in a comparison run (after the GEN block, which cannot be active), and use the same set in the dry-run request preview (`fullsongRequest`).
- [X] T006 [US1] In `fullsongSystemSuffix` (tests/tools/real_validation.cpp) do not add the tools-only sentence (study or owner text) in a comparison run; the shared sentence stays.
- [X] T007 [US1] Record `comparison` in every fullsong result and, in a comparison run, `offered_tools` as the comparison set names (tests/tools/real_validation.cpp).
- [X] T008 [US1] Add a comparison mock test to tests/qt/fs/fsa_route.cpp (new slot `comparison`, registered as `fullsong.fsa_comparison` in tests/qt/CMakeLists.txt): recorded requests name only the five readers, `comparison: true`, `offered_tools` equal to the five, check-draft suffix without the tools-only sentence; and add the three refusals to `strictOptions`.

## Phase 4: User Story 2 - A planted scoring tool stops the window before any send (P1)

**Goal**: any scoring or ranking tool in a comparison window's list fails it with `comparison.scoring_tool`, nothing sent.
**Independent test**: the planted mock run sends 0 requests and every provider window fails with that code.

- [X] T009 [US2] Add `comparisonRefused(tools)` in tests/tools/real_validation.cpp (rule: `identity.sideEffect != "read"`, name starts with `evaluate_` or `metrics_`, equals `window_check_draft`, or contains `rank`) and wrap `o.toolLoopRunner` last in a comparison run: a refused list returns a failed `ToolLoopResult` (`FailureKind::PolicyRefused`, code `comparison.scoring_tool`, message per contract, http 0) without calling the inner runner.
- [X] T010 [US2] Add mock script `comparison_planted` to `fullsongMockScripts()`; accept it only with `--mock yes --comparison yes` (usage otherwise); it makes `comparisonTools` append `window_check_draft` (tests/tools/real_validation.cpp).
- [X] T011 [US2] Extend the `comparison` slot in tests/qt/fs/fsa_route.cpp: the planted run (repairs 1) sends 0 adapter requests and every provider window's error is `comparison.scoring_tool`; the planted script without `--comparison yes` is a usage error.

## Phase 5: User Story 3 - Answers that stopped at the tool limit are marked (P2)

**Goal**: every window row has `stopped_at_tool_limit`.
**Independent test**: the records check plants attempts with and without the flag.

- [X] T012 [US3] In `windowOutcomesJson` (src/orchestration/fullsong_records.cpp) write `stopped_at_tool_limit` (count of attempts with `stoppedAtToolLimit`) after `tool_calls`.
- [X] T013 [US3] Extend tests/core_standalone/fullsong_records_check.cpp: an accepted window whose first attempt stopped at the limit gives `class: accepted`, `stopped_at_tool_limit: 1`; a window without and a native window give 0.
- [X] T014 [US3] In the `comparison` slot of tests/qt/fs/fsa_route.cpp (or the existing window_loop case) read `stopped_at_tool_limit >= 1` from the window_loop run's rows.

## Phase 6: Polish

- [X] T015 Build through the build token; run `fullsong.fsa_*`, `fullsong.fsb_*`, `fullsong.fsc_*`, `core.fullsong_records` and the product guards (`agent-ninja-product`, tests/ and CMake changed); record results here (SC-004, FR-008: the defaults-identity golden unchanged).
  Results 2026-12-18 (slot-3, Release, Ninja): baseline build at 25c2cb062 green. Targeted run: 25 of 25 passed
  (`fullsong.fsa_*` including the new `fullsong.fsa_comparison`, `fullsong.fsb_*`, `fullsong.fsc_*`; `fsc_qualify_local`
  skips as before; `core.fullsong_records`, `core.redaction_long_input`). Product guards (`agent-ninja-product`): 2395 of
  2395 passed. The defaults-identity golden file is unchanged (no diff under tests/fixtures/); its tests pass.

## Dependencies

T001 → T002 → (US1: T003..T008) → (US2: T009..T011, needs T004/T005) ; US3 (T012..T014) needs only T002. T015 last.

## Parallel examples

T012/T013 (orchestration and records check) can run beside T003..T007 (real_validation); they touch different files.

## Implementation strategy

MVP is US1 plus US2 (the ledger's AC-1); US3 (AC-2) is small and lands in the same branch.
