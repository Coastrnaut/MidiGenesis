# Tasks: Album continuity (RP-220)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-220-album-continuity/`
**Tests**: none requested; quickstart greps are the checks.
**Rules for every task**: outcome blind (no run folder, MidiGenesis-out content, cells file, lane-log result field or
rulings-2026-12-10.md; E31/E32 results only after they report and T6); prune the holdout in any find/grep; 0 USD; no
build, token, binary run, provider call or commit; no edit to frozen or registered files.
P = `docs/lab/research-review-audit/after-t6/rp-220-album-continuity.md`.

## Phase 1: Setup

- [X] T001 Create P with header (date EST, feature id, steer 844e3741f §8 item 11, origin rows IDEA-24 and row 23, status "protocol, not run", outcome-blind statement, blockers T6 / MG-1161 / E32 report) in `docs/lab/research-review-audit/after-t6/rp-220-album-continuity.md`

## Phase 2: Foundational

- [X] T002 Write the rules section in P: declared constraints only (FR-002), fixture first (FR-003), labels (`holds`, `violated (where)`, `not_applicable (not declared)`, `not_run (reason)`; measure `valid` / `invalid (fixture check failed)`), binary and schema versions (FR-010), version rule (FR-004), claims allowed (FR-006), album-output rule (lead's hashed list, one table per build and arm)

## Phase 3: User Story 1 - Measures fixed before any run (P1)

**Independent test**: quickstart steps 1, 2 and 4.

- [X] T003 [US1] Write the measure table A1-A6, H1 (origin, declared field, realised field, unit, rule, pass case, fail case) in P
- [X] T004 [US1] Write the fixture-case table FX-A1-P ... FX-H1-F (14 cases: planted property, expected label, sha slot) in P
- [X] T005 [US1] Write the empty Report (protocol-sha slot, binary sha256, schema version, fixture-check table with 0 rows, measure status list, album tables "none until the lead's list", H1 summary slot with Wilson interval, wording-check line) in P
- [X] T006 [US1] Write asks (planted fixture cases for MG-1161, released fields per measure, album-output list after T6, E32 frozen threshold reference) in `specs/rp-220-album-continuity/handoff.md`
- [ ] T007 [US1] Record P's commit sha in the Report once the research lead commits P (blocked: research lead commit)

## Phase 4: User Story 2 - Compute on fixtures, then named album outputs (P2)

- [ ] T008 [US2] Fill fixture-check rows for A1-A6 and set each measure's status (blocked: T6, MG-1161 fixtures with the 14 cases)
- [ ] T009 [US2] Fill fixture-check rows for H1 (blocked: E32 report and its frozen threshold)
- [ ] T010 [US2] Fill album tables for valid measures only, per build and arm (blocked: lead's hashed album-output list)
- [ ] T011 [US2] Fill the wording-check line (every sentence within the claims allowed) in P (blocked: T010)

## Phase 5: Polish

- [X] T012 Write `specs/rp-220-album-continuity/status.md`
- [X] T013 Run quickstart steps 1-4 on P

## Dependencies

T001 → T002 → T003-T005 (same file, in sequence) → T006 → T012 → T013. T007 after the lead's commit. T008/T009 →
T010 → T011.

## Implementation strategy

MVP = US1 now (outcome blind); US2 after T6, MG-1161 and E32.

## Phase 6: Convergence

- [X] T014 Add the rule "H1 is `not_run (E32 pending)` until E32 reports; other measures proceed" to §1 of `docs/lab/research-review-audit/after-t6/rp-220-album-continuity.md` per spec Edge Cases (partial)
