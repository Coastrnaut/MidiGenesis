# Tasks: Song clips into a saved Ableton Live set (study, MG-3543)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md. Documents only; no build or test run.
The owner's trial is not a task here: it is the owner's free choice and is recorded by the lead (spec FR-009).

## Phase 1: Setup

- [ ] T001 Read the ledger row, MG-295's spec (out-of-scope line), docs/guides/professional.md (Live and REAPER sections), cmake/owner/ableton_import.cmake, Round 8 amendment 001 and the private prototype report in full; note each fact used in specs/3543-mg-3543-song-clips-into-live-set/research.md

## Phase 3: User Story 1 - feasibility and cost (P1)

- [ ] T002 [US1] Confirm every finding row in specs/3543-mg-3543-song-clips-into-live-set/research.md carries [pub], [repo] or [proto], and "summary" where only a search summary was seen (FR-002, SC-001)
- [ ] T003 [US1] Confirm no sentence in the study claims Live behaviour as tested, and that the "only Live can prove" list and the risks table are present (FR-001, FR-003, SC-002)
- [ ] T004 [US1] Confirm the build sketch in research.md section 10 lists inputs, refusals, place, the gzip dependency question, tests without Live and the estimate marked as an estimate (FR-004)

## Phase 4: User Story 2 - optional trial and decision (P1)

- [ ] T005 [US2] Confirm specs/3543-mg-3543-song-clips-into-live-set/quickstart.md has at most 5 look-for items, no save, the optional status and a next step for each outcome (FR-005, FR-008, SC-003)

## Phase 5: User Story 3 - safe path (P2)

- [ ] T006 [US3] Confirm research.md sections 8 and 9 give the plain MIDI import answers with sources, the per-lane fallback and the REAPER comparison (FR-006, FR-010)

## Phase 6: Polish

- [ ] T007 Confirm `git diff --stat 207b7608f..HEAD` lists only files under specs/3543-mg-3543-song-clips-into-live-set/ (FR-007, SC-004), that no private file, song title or song data is committed (FR-002), and record the result in quickstart.md "## Result"

## Dependencies

T001 first; T002-T006 in any order; T007 last.

## Implementation strategy

US1 is the MVP (the study's answer); US2 gives the owner the decision path; US3 keeps today's route visible.
