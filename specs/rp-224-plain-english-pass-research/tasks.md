# Tasks: Plain-English pass on research living docs (RP-224)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md
**Tests**: none requested; quickstart.md checks. Output folder `O` = `docs/lab/research-review-audit/rp-224/`.

## Phase 1: Setup

- [X] T001 Create `O/` and confirm the 11 target paths of RP-189 merge map section 3 exist at the research/paper head

## Phase 2: Foundational

- [X] T002 Write `O/checklist.md`: the plain-English checklist, at least 7 numbered yes/no checks covering FR-002 (terms defined at first use; no regex outside quoted frozen text; no unexplained abbreviation; sentences "at most 30 words" outside quotes, tables and references; one idea per paragraph; commands as named commands; numbers and claims unchanged)

## Phase 3: User Story 1 - measuring stick and baseline (P1)

**Independent test**: quickstart steps 1-2.

- [X] T003 [US1] Measure the 11 target docs with a throwaway read-only scan in the session scratch folder (research.md D3-D5; never committed) and write `O/baseline.tsv` with the data-model fields (header line names the commit)
- [X] T004 [US1] Hand-check a sample of abbreviation and regex-like hits (at least 10 per kind) and record the false-hit rate in `O/README.md`

## Phase 4: User Story 2 - review forms (P2)

**Independent test**: quickstart step 3.

- [X] T005 [P] [US2] Write `O/review-form.md`: reader-review part (doc, commit, reviewer, eligibility statement "did not edit this doc in RP-224", one line per checklist item, PASS/FAIL, reasons) and diff-review part (number list old to new, changed-claim list with strength note, PASS/FAIL)

## Phase 5: User Story 3 - glossary proposal and wave order (P3)

**Independent test**: quickstart steps 4-5.

- [X] T006 [P] [US3] Write `O/glossary-proposal.md`: research terms most used in the targets (from T003) with one or two sentence plain definitions, docs using each, two-meaning flags; marked input to MG-1169
- [X] T007 [US3] Write `O/README.md`: purpose, owner words, how to use the files, the 11 targets with blockers (RP-223 last wave, RP-235, MG-1169), and the state model of data-model.md

## Phase 6: Rewrite per doc (blocked)

- [ ] T008 BLOCKED (RP-223 last wave per doc, RP-235): rewrite each of T1..T11 against `O/checklist.md`, one doc per change
- [ ] T009 BLOCKED (T008): non-writer reader review PASS per doc, recorded with `O/review-form.md`
- [ ] T010 BLOCKED (T008): diff review per doc with 0 changed numbers or claims
- [ ] T011 BLOCKED (engineering MG-1169: no spec or named owner yet): glossary terms land in the one shared glossary and the target docs link to it

## Phase 7: Polish

- [X] T012 Run quickstart.md and record results in `specs/rp-224-plain-english-pass-research/status.md`
- [X] T013 Hand outputs to the research lead for commit (agent does not commit)

## Dependencies

T001 → T002 → T003 → T004; T005 and T006 after T003 (T006 uses its term counts); T007 last of the new files; T008..T011
wait on their blockers; T012, T013 at the end.

## Parallel opportunities

T005 and T006 (different files).

## Implementation strategy

MVP = US1 (checklist and baseline). US2 and US3 make the later rewrite reviewable. The rewrite phase starts per doc as
blockers clear.

## Phase 8: Convergence

- [ ] T014 BLOCKED (with T008: RP-223 last wave per doc, RP-235): during each rewrite keep verbatim owner words, frozen-record quotes and literature quotes byte-identical, and list them in the Part B diff review per FR-009 (partial)
