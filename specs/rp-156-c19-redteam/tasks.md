# Tasks: RP-156 Red team C19

**Input**: Design documents from `specs/rp-156-c19-redteam/` (spec.md, plan.md, research.md, data-model.md,
contracts/redteam-output.md, quickstart.md)
**Tests**: no code tests; validation is the quickstart checks (parse, counts, sha256, quote length).

## Phase 1: Setup

- [X] T001 Create scratch dirs `redteam-c19/raw` and `redteam-c19/scripts` in the session scratchpad (outside the repo)
- [X] T002 Record the OpenAlex 429 deviation and Crossref + DataCite substitution in specs/rp-156-c19-redteam/research.md (D1)

## Phase 2: Foundational (blind case before any search)

- [X] T003 Write the four negations and claim-level negation from blind inputs only in specs/rp-156-c19-redteam/spec.md §Negations
- [X] T004 Preregister >= 8 queries per reason (9 each) in specs/rp-156-c19-redteam/spec.md §Preregistered queries before any search call

## Phase 3: User Story 1 - Blind opposing case per reason (P1)

**Goal**: opposing case per reason from verified evidence. **Independent test**: quickstart steps 2-4.

- [X] T005 [US1] Run all 36 queries on Crossref (rows 20) and DataCite-arXiv (15) and append each call `{"ts","rp":"RP-156","reason","source","query","hits","screened"}` to docs/lab/paper/evidence/literature/search-log-redteam-C19.jsonl
- [X] T006 [US1] Screen every returned hit (off-topic pre-pass, then manual stance) into docs/lab/paper/evidence/literature/screening-redteam-C19.csv with header `work_key,title,year,reason,stance,decision,exclusion_reason`; unique on (work_key, reason); every exclude has a reason
- [X] T007 [P] [US1] Download OA PDFs of candidate includes for R1 and R2 to docs/pdf/ and record sha256
- [X] T008 [P] [US1] Download OA PDFs of candidate includes for R3 and R4 to docs/pdf/ and record sha256
- [X] T009 [US1] Read locators, extract method/sample/result with numbers, quote (<15 words), direct, music_domain per included work (scratch notes in redteam-c19/)
- [X] T010 [US1] Draft negation + opposing argument per reason (why/because tests) for docs/lab/paper/evidence/literature/redteam-C19.json

## Phase 4: User Story 2 - Audit of the paper's selection (P1, after T010)

**Goal**: unblinded audit per reason. **Independent test**: every reason has audit, verdict, wording, must_answer.

- [X] T011 [US2] Read docs/lab/paper/evidence/literature/C19.json in full, lit/review-*C19*.json (round2, rereview, round3 if present), argument-nodes/C19.md and the C19 section of counterarguments.md
- [X] T012 [US2] Per reason: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict (stands|narrow|concede|drop), proposed_wording, must_answer in docs/lab/paper/evidence/literature/redteam-C19.json

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T013 [US3] Write claim_verdict, strongest_counterargument, proposed_claim_wording, base_rate (equal to CSV counts) into docs/lab/paper/evidence/literature/redteam-C19.json (indent=1, UTF-8, LF)

## Phase 6: Polish

- [X] T014 Run quickstart checks 1-4 (specs/rp-156-c19-redteam/quickstart.md) and fix any failure
- [X] T015 Confirm `git status --short` shows changes only in the write-set; no git writes

## Dependencies

T001-T004 → T005 → T006 → (T007 ‖ T008) → T009 → T010 → T011 → T012 → T013 → T014 → T015.
Phase 2 blindness: nothing from C19 links/notes/node/reviews is read before T011.

## Parallel examples

- T007 and T008 (different reasons, different PDFs).

## Implementation strategy

MVP = US1 (blind opposing case with verified evidence); then US2 audit; then US3 claim verdict.

## Phase 7: Convergence

- [X] T016 Verify a second opposing or mixed R4 work (screened OA candidate doi:10.1016/j.crbeha.2022.100080), add it to docs/lab/paper/evidence/literature/redteam-C19.json R4 evidence and set its screening row to include, or record an explicit none-found statement, per SC-003 (partial)
