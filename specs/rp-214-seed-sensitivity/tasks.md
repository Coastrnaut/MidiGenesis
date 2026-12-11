# Tasks: Seed sensitivity (RP-214)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-214-seed-sensitivity/`
**Tests**: none requested; quickstart counts and greps are the checks.
**Rules for every task**: outcome blind (no run folder, cells file, MidiGenesis-out content, lane-log result field or
rulings-2026-12-10.md); prune the holdout in any find/grep; no money, provider call, build, binary or token; no commit;
no edit to frozen, registered or lead-owned files. F = `docs/lab/research-review-audit/after-t6/rp214-seed-sensitivity.md`.

## Phase 1: Setup

- [X] T001 Create F with header (date EST, feature id, ledger acceptance verbatim, sources with commit, outcome-blind statement, the fixed-part / report-part rule) in `docs/lab/research-review-audit/after-t6/rp214-seed-sensitivity.md`

## Phase 2: Foundational

- [X] T002 Record the dev stratum plans (4 album fixtures, blob hashes) and the E09 seed-family note (read only) in the "Inputs" section of F

## Phase 3: User Story 1 - Fixed before the run (P1)

**Independent test**: quickstart steps 1-3.

- [X] T003 [US1] Write the seed list 7101..7110, the varied factor (compile seed only) and the per-stratum binary rule in F
- [X] T004 [US1] Write the spread statistic (per-plan sample SD, n - 1, at least 5 values; stratum median, P90 nearest rank, zero-spread count) and the 12-metric list in F
- [X] T005 [US1] Write the MIDI-lane plan-scope rule (kept .mgl in the lane index at its committed sha, split by build; list committed before the run) and the no-pooling wording rule in F
- [X] T006 [US1] Write three empty report tables (dev, MIDI frozen, MIDI optimised; 12 metric rows each) and the failure table in F
- [ ] T007 [US1] Record F's commit sha in F and status.md once the research lead commits it (blocked: research lead commit)

## Phase 4: User Story 2 - Run and report after T6 (P2)

**Independent test**: report rows complete, protocol sha cited.

- [ ] T008 [US2] Add the MIDI-lane plan rows by the rule and commit them before the first compile (blocked: T6 and MIDI lane close)
- [ ] T009 [US2] Recompile each plan at each seed offline with its stratum binary; write the run log path in F (blocked: T6, scoped brief)
- [ ] T010 [US2] Fill the three tables and the failure table; add the wording check line (no pooled numbers) (blocked: T6 run)

## Phase 5: Polish

- [X] T011 Write `specs/rp-214-seed-sensitivity/status.md` (files, tasks done and blocked, checklist counts)
- [X] T012 Run quickstart steps that apply before the run (all except the after-run ones)

## Dependencies

T001 -> T002 -> US1 tasks (same file F: write in sequence) -> status and quickstart. The commit-sha task waits on the research lead. US2 tasks wait on T6 (and the named extra blockers) and run in order.

## Implementation strategy

MVP = US1 now (fixed material committed before any run); US2 after T6.
