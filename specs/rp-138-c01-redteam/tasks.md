# Tasks: RP-138 Red team C01

**Input**: Design documents from `specs/rp-138-c01-redteam/` (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)
**Tests**: none requested (research-only); validation is the quickstart checks.

Lit dir = `docs/lab/paper/evidence/literature/`. Scratch = `%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/redteam-c01/`.

## Phase 1: Setup

- [X] T001 Confirm the preregistered queries and negations are in specs/rp-138-c01-redteam/spec.md before any search call (first log ts later than spec write)
- [X] T002 Write a stdlib search helper in the scratch directory that calls OpenAlex (`/works?search=`, per_page 15, bearer header from `openalex_key`, key never printed) and Crossref (User-Agent `MidiGenesis-research/0.1`), saves raw results to scratch, and appends `{ts, rp:"RP-138", reason, source, query, hits, screened}` lines to docs/lab/paper/evidence/literature/search-log-redteam-C01.jsonl

## Phase 2: Foundational

- [X] T003 Run all 34 preregistered OpenAlex queries plus the 8 Crossref cross-checks (first two per reason) and log them in docs/lab/paper/evidence/literature/search-log-redteam-C01.jsonl
- [X] T004 Screen the top 15 hits per query (title + abstract) and write docs/lab/paper/evidence/literature/screening-redteam-C01.csv with header `work_key,title,year,reason,stance,decision,exclusion_reason`, stance in `opposes|supports|mixed|irrelevant`, decision in `include|exclude`, unique on (work_key, reason)

## Phase 3: User Story 1 - Blind opposing case (P1)

**Goal**: verified opposing evidence and argument per reason. **Independent test**: each reason has negation, opposing_argument and >=2 verified evidence entries or a stated shortfall.

- [X] T005 [P] [US1] R1: resolve identity (OpenAlex + Crossref/DataCite), download OA PDFs to docs/pdf/, record sha256, read locators, extract method/sample/result with numbers and quote <15 words for included works
- [X] T006 [P] [US1] R2: same verification for included works
- [X] T007 [P] [US1] R3: same verification for included works
- [X] T008 [P] [US1] R4: same verification for included works
- [X] T009 [US1] Draft opposing_argument per reason (because/why tests, representativeness weighting per FR-008) in scratch draft before Phase 2 reading

## Phase 4: User Story 2 - Audit of C01's selection (P1)

**Goal**: unblinded audit and verdicts. **Independent test**: each reason has audit, verdict, proposed_wording, must_answer.

- [X] T010 [US2] Read docs/lab/paper/evidence/literature/C01.json in full, lit/review-round2-*.json, lit/review-round3-C01.json if present, docs/lab/paper/argument-nodes/C01.md and the C01 section of counterarguments.md
- [X] T011 [US2] Classify each red-team include as cited by C01 / screened out by C01 / missed; list cherry-picked, overstated and directness-disputed links per reason
- [X] T012 [US2] Give verdict (stands|narrow|concede|drop), proposed wording and must_answer per reason, plus claim verdict, strongest counterargument and proposed claim wording

## Phase 5: User Story 3 - Base rate (P2)

- [X] T013 [US3] Compute base_rate per reason from the screening CSV `{screened, opposes, supports, mixed}` and write the base_rate_comment against C01's support-to-contrary ratio

## Phase 6: Polish

- [X] T014 Assemble docs/lab/paper/evidence/literature/redteam-C01.json (UTF-8, indent=1, LF) per contracts/redteam-output.md
- [X] T015 Run quickstart.md checks 1-7 (parse, counts, sha256, quote length, verdict fields, git scope) and fix any failure

## Dependencies

T001 → T002 → T003 → T004 → T005..T008 (parallel) → T009 → T010 → T011 → T012; T013 after T004; T014 after T012 and T013; T015 last.

## Parallel example

T005-T008 touch disjoint PDFs and reason sections and can run side by side.

## Implementation strategy

MVP = US1 (blind case) for all four reasons; then the audit (US2) and base rate (US3); assemble and validate.

## Phase 7: Convergence

- [X] T016 Write the blind negations of the reworded C01-R3 (prose brief to checkable targets) and C01-R4 (realiser gap per field) (inputs: claim_text, revised_claim, R3/R4 text/revised_text in lit/C01.json and scope.md only) and >= 8 preregistered queries per reason into specs/rp-138-c01-redteam/r3r4-supplement.md before the first query is run per FR-001, US1/AC1 (partial)
- [X] T017 Run every preregistered R3/R4 query (OpenAlex primary; Crossref, DataCite, arXiv API or Europe PMC when OpenAlex returns 429, recorded in the log), log each call to the NEW docs/lab/paper/evidence/literature/search-log-redteam-C01-R3R4.jsonl, screen the top 15 hits per query into the NEW docs/lab/paper/evidence/literature/screening-redteam-C01-R3R4.csv and compute the R3/R4 base rates per FR-002, FR-003, SC-001, SC-002 (partial)
- [X] T018 Verify each included R3/R4 work (identity, OA PDF in docs/pdf with sha256, locator read, numbers, quote < 15 words, direct, music_domain) and draft the R3/R4 opposing arguments with a timestamp before reading any C01 R3/R4 links per FR-004, FR-005, FR-008, US1/AC2 (partial)
- [X] T019 Unblind: read the C01-R3/R4 links, contrary entries, notes, argument_note, the C01 node, the C01 counterarguments section, review files and first-round redteam-C01.json; audit the R3/R4 selection and give a verdict, proposed wording, must_answer per reason and a claim-level comment per FR-006, FR-009, US2 (partial)
- [X] T020 Write the NEW docs/lab/paper/evidence/literature/redteam-C01-R3R4.json (R3 and R4 only plus claim-level comment; indent=1, UTF-8, LF), validate JSON/JSONL/CSV parsing, quote lengths and sha256, and confirm that no first-round file changed per FR-007, SC-003, SC-004 (partial)
