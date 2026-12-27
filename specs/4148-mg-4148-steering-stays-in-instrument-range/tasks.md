# Tasks: "Lower" and "higher" stay in the range of the instrument (MG-4148)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/steering-range.md](contracts/steering-range.md)

**Tests**: written before the code; the pinned notes come from the code before the change.

## Phase 1: Setup

- [X] T001 Register `backlog.mg_4148.*` (core checks) in tests/ai_actions.cmake with rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv, and the studio test in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Write the pin mode in tests/core_standalone/steering_range_check.cpp (a hash of the notes for lead with 10 choices x 5 seeds, and for unsteered violin, trumpet and clarinet x 5 seeds), run it on the code before the change and store the two hashes in the test (FR-003, FR-004, SC-003, SC-006)

## Phase 3: User Story 1 - A lower or higher version that the instrument can play (P1) MVP

**Goal**: no steered alternative is refused for its range. **Independent test**: `ctest -R backlog.mg_4148.ac01`

- [X] T003 [US1] Add mode `instruments` to tests/core_standalone/steering_range_check.cpp: violin, trumpet and clarinet, lower and higher, 5 seeds through the preview of the action: no refusal, a change or "not reached", every new note in the instrument's range (SC-001, SC-002, FR-001, FR-008)
- [X] T004 [US1] Add mode `tuned` to tests/core_standalone/steering_range_check.cpp: a Drop C guitar, "lower", 5 seeds: no refusal and at least one new note under E2 (40) (US1/3)
- [X] T005 [US1] Add mode `edges` to tests/core_standalone/steering_range_check.cpp: a violin at its lowest end says "not reached"; a program without an entry uses the role's range; notes above the instrument stay and the new ones are in the range; density only stays in the range; drums are unchanged (Edge Cases)
- [X] T006 [US1] Add the rule of the contract to src/generators/edit.cpp and use it for the first notes and the steering step when a choice is set (FR-001, FR-002, FR-005)

## Phase 4: User Story 2 - A refused alternative says why (P2)

**Goal**: the status line and the preview name the same reason. **Independent test**: `ctest -R backlog.mg_4148.ac02`

- [X] T007 [US2] Add mode `words` to tests/core_standalone/steering_range_check.cpp: the three sentences of the contract for previews with all, some and no refused alternatives, and the reason of a refused one next to one that changes (FR-006, FR-007, FR-009)
- [X] T008 [US2] Add tests/gui/test_mg4148_steering_range.cpp: slot `violinLower` (select, Regenerate, "lower", preview, Create candidate, approve) and slot `refusedSaysWhy` (the status line names the reason) in an offscreen studio window (SC-005, US1/1)
- [X] T009 [US2] Add `nothingText()` to ContextActionPreview in include/midigenesis/orchestration/contextual_actions.h and src/orchestration/contextual_actions.cpp and use it in src/gui/context_action_dialog.cpp (FR-006, FR-007)

## Phase 5: Polish

- [X] T010 Say in docs/guides/quickstart.md (step 9 and its reference) that steering keeps to the range of the instrument
- [X] T011 Run `backlog.mg_4148.*`, `backlog.r8_309.*`, `core.r6_mgl_version_corpus` and the regeneration tests (SC-004)
- [X] T012 Plant three faults (the role's range in the rule; the range only in the steering step; the old status sentence) and record which test catches each

## Dependencies

T001, T002 before everything; T003 to T005 before T006; T007 and T008 before T009; phase 5 last. Story 2 does not need story 1, except the
slot `violinLower`. No task is marked [P]: the core modes share one file.

## Implementation strategy

Story 1 alone is useful (MVP). One commit for each phase.

## Results

- Before the change (commit a9e63cf529): `ac01_playable_instruments`, `ac01_playable_edges` and `ac01_studio_violin_lower` fail with
  "pitch 48 (C3) is outside violin G3..G7 (55..103)"; `ac04_tuned_guitar` passes already, because MG-4131 is on the branch.
- T002: `mg_core_tests steering_range_check pin` at a9e63cf529 printed lead `0c4a180f…` and unsteered `7993ec38…`; both are in the test.
- After the change: `backlog.mg_4148.*` 7 of 7 pass, with the neighbours 89 of 89 (`backlog.r8_309.ac01`, `.ac02`, `core.regen_*`,
  `core.low_tuning_everywhere`, `core.opened_song`, `core.variant_jobs` and others). The committed plans give the same MIDI bytes:
  `core.r6_mgl_version_corpus`, `mgl.tuning_table.no_table_same_bytes`.

### Planted faults (T012, 2026-12-22, each on a build of its own, then restored and rebuilt)

| Fault | Tests that fail |
|---|---|
| The role's range in the rule | ac01_playable_instruments, ac01_playable_edges, ac01_studio_violin_lower |
| The range only in the steering step, the first notes in the role's range | ac01_playable_edges ("pitch 83 (B5) is outside trumpet") |
| The old status sentence | ac02_refusal_in_words, ac02_studio_refused_says_why |
