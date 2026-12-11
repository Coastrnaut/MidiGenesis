# Tasks: Context-aware regeneration (RP-216)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-216-context-aware-regeneration/`
**Tests**: none requested; quickstart counts and greps are the checks.
**Rules for every task**: outcome blind (no run folder, cells file, MidiGenesis-out content, lane-log result field or
rulings-2026-12-10.md); prune the holdout in any find/grep; no money, provider call, build, binary or token; no commit;
no edit to frozen, registered or lead-owned files. F = `docs/lab/research-review-audit/after-t6/rp216-context-aware-regeneration.md`.

## Phase 1: Setup

- [X] T001 Create F with header (date EST, feature id, ledger acceptance verbatim, sources with commit, outcome-blind statement, the fixed-part / report-part rule) in `docs/lab/research-review-audit/after-t6/rp216-context-aware-regeneration.md`

## Phase 2: Foundational

- [X] T002 Record the 4 album dev fixtures with blob hashes and the exclusions (0 RC1 records, 0 MIDI-lane songs, 0 400 USD study briefs) in the "Inputs" section of F

## Phase 3: User Story 1 - Fixed before the run (P1)

**Independent test**: quickstart steps 1-3.

- [X] T003 [US1] Write the 24 regions (fixture, track, bar range; bass and one engine harmony track, three region types; lead tracks locked) in F
- [X] T004 [US1] Write the arms A and B, seeds 7201..7205 and the pairing rule in F
- [X] T005 [US1] Write measures P1-P3, D_lock and S1-S3 with formula, direction and planted clean and broken joins in F
- [X] T006 [US1] Write the paired descriptive analysis, failure classes, the MG-1061/1062 binding-note slot and the empty report table in F
- [ ] T007 [US1] Record F's commit sha in F and status.md once the research lead commits it (blocked: research lead commit)

## Phase 4: User Story 2 - Run and report after T6 (P2)

**Independent test**: report rows complete, protocol sha cited.

- [ ] T008 [US2] Write the binding note (landed command and field names of MG-1061/1062) before the run (blocked: MG-1061/1062 land)
- [ ] T009 [US2] Run both arms on all 120 pairs offline on the copied released binary; write the run log path in F (blocked: T6, MG-1061/1062, scoped brief)
- [ ] T010 [US2] Fill every measure row and the failure and incomplete-pair counts (blocked: T6 run)

## Phase 5: Polish

- [X] T011 Write `specs/rp-216-context-aware-regeneration/status.md` (files, tasks done and blocked, checklist counts)
- [X] T012 Run quickstart steps that apply before the run (all except the after-run ones)

## Dependencies

T001 -> T002 -> US1 tasks (same file F: write in sequence) -> status and quickstart. The commit-sha task waits on the research lead. US2 tasks wait on T6 (and the named extra blockers) and run in order.

## Implementation strategy

MVP = US1 now (fixed material committed before any run); US2 after T6.
