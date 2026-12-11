# Tasks: Metamorphic residue (RP-213)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-213-metamorphic-residue/`
**Tests**: none requested; quickstart counts and greps are the checks.
**Rules for every task**: outcome blind (no run folder, cells file, MidiGenesis-out content, lane-log result field or
rulings-2026-12-10.md); prune the holdout in any find/grep; no money, provider call, build, binary or token; no commit;
no edit to frozen, registered or lead-owned files. F = `docs/lab/research-review-audit/after-t6/rp213-metamorphic-residue.md`.

## Phase 1: Setup

- [X] T001 Create F with header (date EST, feature id, ledger acceptance verbatim, sources with commit, outcome-blind statement, the fixed-part / report-part rule) in `docs/lab/research-review-audit/after-t6/rp213-metamorphic-residue.md`

## Phase 2: Foundational

- [X] T002 Record the 4 album dev fixtures with blob hashes (`git ls-tree HEAD tests/fixtures/album/`) and the E41 relation list (quoted names only, experiments-r6.md read only) in the "Inputs" section of F

## Phase 3: User Story 1 - Fixed before the run (P1)

**Independent test**: quickstart steps 1-3.

- [X] T003 [US1] Write the relation table R01..R12 and NC1 (id, transform, component rule, expectation, planted pass input, planted violating control, E41 difference) in F
- [X] T004 [US1] Write the expectation table by component class (pitch, interval, rhythm, structure, dynamics metrics; engines; analyzers) and the stricter-expectation rule in F
- [X] T005 [US1] Write the component enumeration rule (every component in the catalog at the release-candidate sha; those absent from the E41 list marked "new"), case counts (4 fixtures x seeds 7001-7003; 200 generated cases per relation and component class) and the detectable rate 3/200 in F
- [X] T006 [US1] Write the empty Report section (one row per relation: cases, violations, not applicable, technical failures, control flagged, counterexamples) and the deviation-note slot in F
- [ ] T007 [US1] Record F's commit sha in F and status.md once the research lead commits it (blocked: research lead commit)

## Phase 4: User Story 2 - Run and report after T6 (P2)

**Independent test**: report rows complete, protocol sha cited.

- [ ] T008 [US2] Enumerate the components at the release-candidate sha and commit the list before the first case (blocked: T6)
- [ ] T009 [US2] Run every relation x component case offline on the copied released binary and write the run log path in F (blocked: T6, scoped brief)
- [ ] T010 [US2] Fill the Report: every violation with counterexample, void controls, technical failures, not-applicable counts (blocked: T6 run)

## Phase 5: Polish

- [X] T011 Write `specs/rp-213-metamorphic-residue/status.md` (files, tasks done and blocked, checklist counts)
- [X] T012 Run quickstart steps that apply before the run (all except the after-run ones)

## Dependencies

T001 -> T002 -> US1 tasks (same file F: write in sequence) -> status and quickstart. The commit-sha task waits on the research lead. US2 tasks wait on T6 (and the named extra blockers) and run in order.

## Implementation strategy

MVP = US1 now (fixed material committed before any run); US2 after T6.
