---

description: "Task list for RP-148 Red team C11"
---

# Tasks: RP-148 Red team C11

**Input**: Design documents from `specs/rp-148-c11-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md, quickstart.md

**Tests**: no code tests; validation per quickstart.md (parse, columns, sha256, quote length).

S = scratchpad `%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/redteam-c11/`

## Phase 1: Setup

- [X] T001 Confirm blind inputs only (C11.json claim_text, revised_claim, reasons[].text/revised_text; scope.md) and record them in spec.md §Blind inputs (done at specify) in specs/rp-148-c11-redteam/spec.md
- [X] T002 Write the search runner S/search.py (OpenAlex per-page 10, pages 1-2; Crossref rows 15 for (X) queries; bearer key read from openalex_key, never printed; appends SearchCall lines to docs/lab/paper/evidence/literature/search-log-redteam-C11.jsonl and raw hits to S/hits/)

## Phase 2: Foundational

- [X] T003 Run all 44 preregistered queries (R1..R4 x 9, claim x 8) plus 9 Crossref repeats; every call logged with `{ts, rp, reason, source, query, hits, screened}` in docs/lab/paper/evidence/literature/search-log-redteam-C11.jsonl

## Phase 3: User Story 1 - Blind opposing case (P1)

**Goal**: strongest verified opposing argument per reason, built blind.
**Independent Test**: redteam-C11.json reasons[] carry negation, opposing_argument, verified evidence.

- [X] T004 [US1] Screen every hit (>= 15 per query, deduplicated per reason) with stance in {opposes, supports, mixed, irrelevant} and decision in {include, exclude} (exclude rows carry a reason) into docs/lab/paper/evidence/literature/screening-redteam-C11.csv
- [X] T005 [US1] Resolve identity of included works in OpenAlex plus Crossref or DataCite (S/verify.py), download OA PDFs to docs/pdf/, record sha256
- [X] T006 [US1] Read locators in the cached PDFs; record method, sample, result with numbers, quote < 15 words, direct, music_domain, bearing, limitations in S/evidence.json
- [X] T007 [US1] Draft negation and opposing_argument per reason (why?/because tests) from verified evidence only in S/draft-blind.json
- [X] T008 [US1] Compute base rates per reason and claim (screened, opposes, supports, mixed) from docs/lab/paper/evidence/literature/screening-redteam-C11.csv

## Phase 4: User Story 2 - Audit of the paper's selection (P1)

**Goal**: unblind audit and verdicts. Depends on T007 (blind drafts frozen first).
**Independent Test**: each reason has audit, verdict, proposed_wording, must_answer.

- [X] T009 [US2] Read docs/lab/paper/evidence/literature/C11.json in full, lit/review-round2-*.json and lit/review-round3-C11.json if present, docs/lab/paper/argument-nodes/C11.md, C11 section of docs/lab/paper/counterarguments.md
- [X] T010 [US2] Per reason: missed contrary works, cherry-picking, overstated links, directness disputes, base-rate comment; verdict in {stands, narrow, concede, drop}; proposed wording; must_answer in S/audit.json

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T011 [US3] Write claim_verdict, strongest_counterargument, proposed_claim_wording and assemble docs/lab/paper/evidence/literature/redteam-C11.json (indent=1, UTF-8, LF)

## Phase 6: Polish

- [X] T012 Validate per quickstart.md: JSON/JSONL/CSV parse, columns, sha256 recomputation, quote < 15 words, >= 15 screened per query, write-set via git status (read-only), .specify/feature.json unchanged

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> (T008) -> T009 -> T010 -> T011 -> T012. US2 must not start before T007 (blindness).

## Parallel opportunities

T005 downloads per work can run concurrently (max 4 helper processes); T008 can run alongside T009.

## Implementation strategy

MVP = US1 (blind case with verified evidence); then US2 audit; then US3 and validation.

## Implementation notes (2026-12-03)

- Deviation in T002/T003: the authenticated OpenAlex quota returned HTTP 429 (reset ~8.6 h) before the first query, so
  every preregistered query ran on Crossref (rows 20) plus DataCite arXiv (page size 10); all 44 queries reached >= 15
  screened hits (117 logged calls in total). Canonical works missed by keyword search were added by logged title/DOI
  lookups (sources `datacite-title`, `datacite-doi`), marked in the screening file. The anonymous OpenAlex tier was used
  only for identity resolution (one DOI-filter call, one title search); the key was never printed or stored.
- Blind opposing drafts were frozen (scratchpad `redteam-c11/draft-blind.json`) before any C11 source was read (T007 before T009).
- SSRN works sit behind a bot check; they are recorded as abstract-only leads, never as verified evidence.
- Result: 917 screened rows, 18 included works (20 evidence entries; Reddy 2026 reused under R1, R2 and R4), verdicts
  R1 concede, R2 concede, R3 narrow, R4 concede, claim narrow.

## OpenAlex re-run (2026-12-03)

- [X] T013 Redo the two anonymous identity calls with the bearer key (DOI filter now over all 25 evidence DOIs: 18 returned, every recorded ID matched; title search for Who&When: not in top 10), resolve Who&When by works/doi to W6948524426, add openalex_note to all 20 evidence entries and update search_note in lit/redteam-C11.json; 3 calls logged in lit/search-log-redteam-C11.jsonl
- [X] T014 OpenAlex reconfirmation 2026-12-04 via the shared bearer-key client: DOI filter over the 18 distinct evidence DOIs (17 returned, all IDs match), works/doi for 2505.00212 (W6948524426), Who&When title search still not in top 10; noted in lit/redteam-C11.json search_note; no verdict change
