# Tasks: Declared vs realised structure (RP-215)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-215-declared-realised-structure/`
**Tests**: none requested; quickstart counts and greps are the checks.
**Rules for every task**: outcome blind (no run folder, cells file, MidiGenesis-out content, lane-log result field or
rulings-2026-12-10.md); prune the holdout in any find/grep; no money, provider call, build, binary or token; no commit;
no edit to frozen, registered or lead-owned files. F = `docs/lab/research-review-audit/after-t6/rp215-declared-realised-structure.md`.

## Phase 1: Setup

- [X] T001 Create F with header (date EST, feature id, ledger acceptance verbatim, sources with commit, outcome-blind statement, the fixed-part / report-part rule) in `docs/lab/research-review-audit/after-t6/rp215-declared-realised-structure.md`

## Phase 2: Foundational

- [X] T002 Create the scope file `docs/lab/research-review-audit/after-t6/rp215-scope.tsv` (header song_id, stratum, plan_path, plan_hash, mid_path, mid_sha256, status) with the 4 album dev fixture rows and their blob hashes

## Phase 3: User Story 1 - Fixed before the run (P1)

**Independent test**: quickstart steps 1-3.

- [X] T003 [US1] Write the declared-form rule (SECTION order, type, bars, energy; repeated names and 0-bar sections handled) in F
- [X] T004 [US1] Write the realised-event model (per bar onsets, mean velocity, active tracks; tempo and meter map; boundary rule 30% density or track-set change) in F
- [X] T005 [US1] Write measures M1-M4 with formula, tolerance and pass condition, and the planted T-pass and T-fail realised-bar tables with expected values, and the E2E plan in F
- [X] T006 [US1] Write the MIDI-lane scope rule, the empty report tables (dev; MIDI frozen; MIDI optimised) and the deviation-note slot in F
- [ ] T007 [US1] Record the commit shas of F and the scope file in F and status.md once the research lead commits them (blocked: research lead commit)

## Phase 4: User Story 2 - Run and report after T6 (P2)

**Independent test**: report rows complete, protocol sha cited.

- [ ] T008 [US2] Add MIDI-lane rows to the scope file by the rule and commit before the run (blocked: T6 and MIDI lane close)
- [ ] T009 [US2] Run the planted cases, then the comparison on every scope row offline; write the run log path in F (blocked: T6, scoped brief)
- [ ] T010 [US2] Fill one report row per scope row; check rows = scope rows (blocked: T6 run)

## Phase 5: Polish

- [X] T011 Write `specs/rp-215-declared-realised-structure/status.md` (files, tasks done and blocked, checklist counts)
- [X] T012 Run quickstart steps that apply before the run (all except the after-run ones)

## Dependencies

T001 -> T002 -> US1 tasks (same file F: write in sequence) -> status and quickstart. The commit-sha task waits on the research lead. US2 tasks wait on T6 (and the named extra blockers) and run in order.

## Implementation strategy

MVP = US1 now (fixed material committed before any run); US2 after T6.

## Phase 6: Convergence

- [X] T013 Align the Scope row field names in `specs/rp-215-declared-realised-structure/data-model.md` with the header of `docs/lab/research-review-audit/after-t6/rp215-scope.tsv` (plan_hash, mid_sha256) per plan: data model (partial)
