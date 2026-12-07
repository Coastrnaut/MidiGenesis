---

description: "Task list for RP-157 Red team C20"
---

# Tasks: RP-157 Red team C20

**Input**: Design documents from `specs/rp-157-c20-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md, quickstart.md

**Tests**: no code tests; validation per quickstart.md (parse, columns, sha256, quote length).

S = scratchpad `%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/redteam-c20/`

## Phase 1: Setup

- [X] T001 Confirm blind inputs only (C20.json claim_text, revised_claim, reasons[].text/revised_text; scope.md) are recorded in spec.md §Blind inputs in specs/rp-157-c20-redteam/spec.md
- [X] T002 Write the search runner S/search.py (one logged OpenAlex probe with bearer key, never printed; Crossref rows 20 and DataCite arXiv page size 10 per query; optional Europe PMC; appends SearchCall lines with `source` in {openalex, openalex-id, crossref, datacite-arxiv, europepmc, crossref-title, datacite-title} to docs/lab/paper/evidence/literature/search-log-redteam-C20.jsonl and raw hits to S/hits/)

## Phase 2: Foundational

- [X] T003 Run the OpenAlex probe; on 429 run all 44 preregistered queries (R1..R4 x 9, claim x 8) on Crossref + DataCite; every call logged with `{ts, rp, reason, source, query, hits, screened}` in docs/lab/paper/evidence/literature/search-log-redteam-C20.jsonl

## Phase 3: User Story 1 - Blind opposing case (P1)

**Goal**: strongest verified opposing argument per reason, built blind.
**Independent Test**: redteam-C20.json reasons[] carry negation, opposing_argument, verified evidence.

- [X] T004 [US1] Screen every hit (>= 15 per query, deduplicated per reason; Crossref 20 + DataCite up to 10) with stance in {opposes, supports, mixed, irrelevant} and decision in {include, exclude} ("exclusion_reason (empty iff include)") into docs/lab/paper/evidence/literature/screening-redteam-C20.csv; add logged targeted title lookups for well-known works beyond the top hits
- [X] T005 [US1] Resolve identity of included works in Crossref or DataCite plus OpenAlex singleton DOI lookup (stop at first 429), download OA PDFs to docs/pdf/, record sha256 ("cache_sha256 (64 hex, recomputable)")
- [X] T006 [US1] Read locators in the cached PDFs; record method, sample, result with numbers, quote ("quote (<15 words)"), direct, music_domain, bearing, limitations in S/evidence (assemble script)
- [X] T007 [US1] Draft negation and opposing_argument per reason (why?/because tests) from verified evidence only in S/draft-blind.json
- [X] T008 [US1] Compute base rates per reason and claim (screened, opposes, supports, mixed) from docs/lab/paper/evidence/literature/screening-redteam-C20.csv into S/base_rate.json

## Phase 4: User Story 2 - Audit of the paper's selection (P1)

**Goal**: unblind audit and verdicts. Depends on T007 (blind drafts frozen first).
**Independent Test**: each reason has audit, verdict, proposed_wording, must_answer.

- [X] T009 [US2] Read (never write) the current docs/lab/paper/evidence/literature/C20.json in full (record read time; concurrent Phase B agent), lit/review-round2-*.json and lit/review-round3-C20.json if present, other review files naming C20, docs/lab/paper/argument-nodes/C20.md, C20 section of docs/lab/paper/counterarguments.md
- [X] T010 [US2] Per reason: missed contrary works, cherry-picking, overstated links, directness disputes, base-rate comment; verdict in {stands, narrow, concede, drop}; proposed wording; must_answer in S/audit (assemble script)

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T011 [US3] Write claim_verdict, strongest_counterargument, proposed_claim_wording, search_deviation and assemble docs/lab/paper/evidence/literature/redteam-C20.json (indent=1, UTF-8, LF)

## Phase 6: Polish

- [X] T012 Validate per specs/rp-157-c20-redteam/quickstart.md: JSON/JSONL/CSV parse, columns, sha256 recomputation, quote < 15 words, >= 15 screened per query, write-set via git status (read-only), .specify/feature.json unchanged, lit/C20.json not written by this feature
- [X] T013 Record the search-source deviation outcome (probe result, number of calls per source, ranking-noise effect) in specs/rp-157-c20-redteam/research.md

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> (T008) -> T009 -> T010 -> T011 -> T012 -> T013. US2 must not start before T007 (blindness).

## Parallel opportunities

T005 downloads per work can run concurrently (max 4 helper processes); T008 can run alongside T009.

## Implementation strategy

MVP = US1 (blind case with verified evidence); then US2 audit; then US3 and validation.
