# Tasks: MG-2206 One-bar diff request with base revision and stale refusal

**Input**: Design documents from `specs/2206-mg-2206-rs-003-residual-base-revision-and-stale-refusal-exist-a-mg-1/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/bar-diff-request.md

**Tests**: requested by the spec (CTest `core.bar_diff_request`, planted faults).

## Phase 1: Setup

- [X] T001 Declare `BarDiffInput`, `BarDiffRequest`, `changedBars`, `buildBarDiffRequest`, `checkBarDiffBase`, `sendBarDiff` per contracts/bar-diff-request.md in include/midigenesis/ai/bar_diff_request.h
- [X] T002 Register `bar_diff_request_check` (runner mg_core_tests, links mg_core) and CTest `core.bar_diff_request` with PASS_REGULAR_EXPRESSION "bar_diff_request_check: OK" in tests/regen_scope.cmake

## Phase 2: Foundational

- [X] T003 Implement `changedBars` (notes by onset bar: start, duration, pitch, velocity, articulation, locked; controller events by tick; shared tracks only, matched by stable track id; 1-based, ascending, unique) in src/ai/bar_diff_request.cpp

## Phase 3: User Story 1 - interior one-bar diff (P1) MVP

**Goal**: the request after a bar-6 edit carries bars 5-7 only and the base revision id.
**Independent test**: marker fixture, recording mock provider, oracle across every request field.

- [X] T004 [US1] Write the 12-bar marker fixture (Lead durations 7000+10*b, Bass 8000+10*b, private Pad) and the all-fields oracle (system, turns, tool calls, tool results, content blocks, tools, output schema, grammar) in tests/core_standalone/bar_diff_request_check.cpp
- [X] T005 [US1] Implement `buildBarDiffRequest`: refusals `ai.bar_diff.no_base`, `ai.bar_diff.no_change`, `ai.bar_diff.not_one_bar`, `ai.bar_diff.private_only`, `ai.bar_diff.stale`; window context via `buildScopedContext` on the edited song; `changed_bar_before` via a second scoped context of the changed bar on the base song; payload kind `mg.bar_diff/1`; compact deterministic text; one user turn in src/ai/bar_diff_request.cpp
- [X] T006 [US1] Test the interior case: markers of bars 5, 6 (before and after) and 7 present, the 9 others absent, base revision named, determinism (two builds byte-equal), private Pad markers absent, in tests/core_standalone/bar_diff_request_check.cpp
- [X] T007 [US1] Planted fault: copy the request and put the full-song scoped context into a tool result and a content block; the oracle must report foreign bars, in tests/core_standalone/bar_diff_request_check.cpp

## Phase 4: User Story 2 - clamped edges (P1)

- [X] T008 [US2] Test the first-bar case (window 1-2, before_available false) and the last-bar case (window 11-12, after_available false) and a one-bar song, in tests/core_standalone/bar_diff_request_check.cpp

## Phase 5: User Story 3 - stale refusal before send (P2)

- [X] T009 [US3] Implement `checkBarDiffBase` and `sendBarDiff` (check first, never call the provider on a stale base) in src/ai/bar_diff_request.cpp
- [X] T010 [US3] Test: build against A, send with head B refused `ai.bar_diff.stale` with 0 mock calls; head A sends exactly the built request; build with head B refused; multi-bar, no-change, private-only and empty-base refusals, in tests/core_standalone/bar_diff_request_check.cpp

## Phase 6: Polish

- [X] T011 Re-configure the preset, build mg_core_tests through the token, run `^core\.bar_diff_request$` and `^governance\.(interface_index|r6_test_honesty)$`; regenerate the interface index if the new schema literal `mg.bar_diff/1` requires it (tests/resources/generated/reference/interfaces/interface-index.json)

## Dependencies

T001 -> T003 -> T005 -> T006/T007/T008 ; T009 -> T010 ; T002 before any test run ; T011 last.
US1 is the MVP; US2 and US3 reuse the same builder.

## Parallel

T002 and T004 touch different files and can be written beside T003.
