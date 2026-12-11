# Tasks: Research Python readability (docs/lab tools) (RP-225)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md
**Tests**: none requested; quickstart.md checks. Output folder `O` = `docs/lab/research-review-audit/rp-225/`.

## Phase 1: Setup

- [X] T001 Create `O/` and list tracked `.py` files under `docs/lab` (holdout excluded) at the research/paper head

## Phase 2: Foundational

- [X] T002 Read the port list from the Round 8 plan text (R8F33..R8F36 on `round8/refactor`) per research.md D1 and the registration list `docs/lab/research-review-audit/rp-189/registration-paths.txt`

## Phase 3: User Story 1 - census with eligibility (P1)

**Independent test**: quickstart steps 1-2.

- [X] T003 [US1] Scan every file with a throwaway read-only script in the session scratch folder (`python -I`; not committed): lines, functions, regex call lines, long and branchy functions (research.md D4), sha256 prefix pins (D2), code readers (D3), RP-189 class and action
- [X] T004 [US1] Write `O/census.tsv` with the data-model columns; eligibility by "first match wins": engineering-owned, port-list, frozen-or-registered, hash-pinned, code-reader, parse-failed, else eligible

## Phase 4: User Story 2 - checklist and findings (P2)

**Independent test**: quickstart steps 3-4.

- [X] T005 [P] [US2] Write `O/checklist.md` with the FR-004 checks
- [X] T006 [US2] For each eligible script, find whether a README, runbook, protocol or check list names it as a step (research.md D5) and write its findings and planned change (or "leave as is, retires") in `O/README.md`

## Phase 5: User Story 3 - equivalence plan (P3)

- [X] T007 [US3] For each planned edit in `O/README.md`, name the fixture or planted input, the `python -I` command and the byte comparison; scripts with no fixed seed, clock or path input get "findings only"

## Phase 6: Edits (blocked)

- [ ] T008 BLOCKED (this run's no-edit rule while RP-223 and RP-235 agents edit docs; then each script's study end for scripts in use): make each planned edit, one script per change, with before/after byte comparison and a checklist pass
- [ ] T009 BLOCKED (engineering R8F35 census, no MG id yet): replace this feature's port list with the Round 8 census and re-run T004

## Phase 7: Polish

- [X] T010 Write the census method in words and the counts by eligibility in `O/README.md`; run quickstart.md and record results in `specs/rp-225-research-python-readability/status.md`
- [X] T011 Hand outputs to the research lead for commit (agent does not commit)

## Dependencies

T001 → T002 → T003 → T004 → T006 → T007 → T010 → T011; T005 any time after T002. T008, T009 wait on blockers.

## Parallel opportunities

T005 beside T003-T004.

## Implementation strategy

MVP = US1 (census). US2 and US3 make any later edit safe and reviewable.
