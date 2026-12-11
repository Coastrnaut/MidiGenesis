# Tasks: Symbolic checks (RP-221)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-221-symbolic-checks/`
**Tests**: none requested; quickstart greps are the checks.
**Rules for every task**: outcome blind (no run folder, MidiGenesis-out content, cells file, lane-log result field or
rulings-2026-12-10.md); prune the holdout in any find/grep; 0 USD; no build, token, binary run, provider call or
commit; no checker code; no edit to frozen or registered files.
P = `docs/lab/research-review-audit/after-t6/rp-221-symbolic-checks.md`.

## Phase 1: Setup

- [X] T001 Create P with header (date EST, feature id, steer 844e3741f §8 item 12, steer12-6 §5 item 13 and OPP-21, status "protocol, not run", outcome-blind statement, blockers) in `docs/lab/research-review-audit/after-t6/rp-221-symbolic-checks.md`

## Phase 2: Foundational

- [X] T002 Write the rules section in P: symbolic or event-level only (FR-002), validity rule (FR-003), labels (`pass`, `fail (where)`, `not_applicable (not declared)`, `not_run (reason)`; check `valid` / `invalid` / `not_run (no executor)`), executor binding with output mapping (FR-006, FR-010), version rule (FR-004), claims allowed (FR-007), song-list rule

## Phase 3: User Story 1 - Check list fixed before any run (P1)

**Independent test**: quickstart steps 1-3 and 5.

- [X] T003 [US1] Write the check table S01-S12 (level, rule, declared input, overlap, executor slot with mapping) in P
- [X] T004 [US1] Write the 24 fixture definitions S01-P ... S12-F as exact event descriptions (480 ticks per quarter, 4/4, 120 bpm unless stated) in P
- [X] T005 [US1] Write the empty Report (list sha slot, binary sha256, fixture table with 0 rows, check status list, "songs: none until the lead's list", wording-check line) in P
- [X] T006 [US1] Write asks (released command list for binding, song list after T6) in `specs/rp-221-symbolic-checks/handoff.md`
- [ ] T007 [US1] Bind each check's executor and output mapping from the released binaries' documented commands (blocked: T6, released binaries)
- [ ] T008 [US1] Record P's commit sha in the Report once the research lead commits P after T007 (blocked: T007, research lead commit)

## Phase 4: User Story 2 - Prove each check, then apply it (P2)

- [ ] T009 [US2] Write the 24 fixture files, record hashes, fill fixture rows and each check's status (blocked: T008)
- [ ] T010 [US2] Fill song tables for valid checks, per build and lane (blocked: T009, lead's hashed song list)
- [ ] T011 [US2] Fill the wording-check line in P (blocked: T010)

## Phase 5: Polish

- [X] T012 Write `specs/rp-221-symbolic-checks/status.md`
- [X] T013 Run quickstart steps 1-5 on P

## Dependencies

T001 → T002 → T003-T005 (same file, in sequence) → T006 → T012 → T013. T007 → T008 → T009 → T010 → T011.

## Implementation strategy

MVP = US1 drafted now (outcome blind); binding, commit and US2 after T6 on released binaries.
