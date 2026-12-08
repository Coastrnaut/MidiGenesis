---

description: "Task list for RP-147 Red team C10"
---

# Tasks: RP-147 Red team C10

**Input**: Design documents from `specs/rp-147-c10-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md, quickstart.md

**Tests**: no code tests; validation per quickstart.md (parse, columns, sha256, quote length).

S = scratchpad `%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/redteam-c10/`

## Phase 1: Setup

- [X] T001 Confirm blind inputs only (C10.json claim_text, revised_claim, reasons[].text/revised_text; scope.md) and record them in spec.md §Blind inputs (done at specify) in specs/rp-147-c10-redteam/spec.md
- [X] T002 Write the search runner S/search.py (OpenAlex per-page 10, pages 1-2; Crossref rows 15 for (X) queries; bearer key read from openalex_key, never printed; appends SearchCall lines to docs/lab/paper/evidence/literature/search-log-redteam-C10.jsonl and raw hits to S/hits/)

## Phase 2: Foundational

- [X] T003 Run all 44 preregistered queries (R1..R4 x 9, claim x 8) plus 9 Crossref repeats; every call logged with `{ts, rp, reason, source, query, hits, screened}` in docs/lab/paper/evidence/literature/search-log-redteam-C10.jsonl

## Phase 3: User Story 1 - Blind opposing case (P1)

**Goal**: strongest verified opposing argument per reason, built blind.
**Independent Test**: redteam-C10.json reasons[] carry negation, opposing_argument, verified evidence.

- [X] T004 [US1] Screen every hit (>= 15 per query, deduplicated per reason) with stance in {opposes, supports, mixed, irrelevant} and decision in {include, exclude} (exclude rows carry a reason) into docs/lab/paper/evidence/literature/screening-redteam-C10.csv
- [X] T005 [US1] Resolve identity of included works in OpenAlex plus Crossref or DataCite (S/verify.py), download OA PDFs to docs/pdf/, record sha256
- [X] T006 [US1] Read locators in the cached PDFs; record method, sample, result with numbers, quote < 15 words, direct, music_domain, bearing, limitations in S/evidence.json
- [X] T007 [US1] Draft negation and opposing_argument per reason (why?/because tests) from verified evidence only in S/draft-blind.json
- [X] T008 [US1] Compute base rates per reason and claim (screened, opposes, supports, mixed) from docs/lab/paper/evidence/literature/screening-redteam-C10.csv

## Phase 4: User Story 2 - Audit of the paper's selection (P1)

**Goal**: unblind audit and verdicts. Depends on T007 (blind drafts frozen first).
**Independent Test**: each reason has audit, verdict, proposed_wording, must_answer.

- [X] T009 [US2] Read docs/lab/paper/evidence/literature/C10.json in full, lit/review-round2-*.json and lit/review-round3-C10.json if present, docs/lab/paper/argument-nodes/C10.md, C10 section of docs/lab/paper/counterarguments.md
- [X] T010 [US2] Per reason: missed contrary works, cherry-picking, overstated links, directness disputes, base-rate comment; verdict in {stands, narrow, concede, drop}; proposed wording; must_answer in S/audit.json

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T011 [US3] Write claim_verdict, strongest_counterargument, proposed_claim_wording and assemble docs/lab/paper/evidence/literature/redteam-C10.json (indent=1, UTF-8, LF)

## Phase 6: Polish

- [X] T012 Validate per quickstart.md: JSON/JSONL/CSV parse, columns, sha256 recomputation, quote < 15 words, >= 15 screened per query, write-set via git status (read-only), .specify/feature.json unchanged

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> (T008) -> T009 -> T010 -> T011 -> T012. US2 must not start before T007 (blindness).

## Parallel opportunities

T005 downloads per work can run concurrently (max 4 helper processes); T008 can run alongside T009.

## Implementation strategy

MVP = US1 (blind case with verified evidence); then US2 audit; then US3 and validation.

## Phase 7: Convergence

- [X] T013 Cross-reference the search-source deviation (OpenAlex 429; preregistered queries run on Crossref rows 20 + DataCite arXiv; identity via OpenAlex singleton DOI lookups) for T002/T003 in research.md and the search_deviation field of docs/lab/paper/evidence/literature/redteam-C10.json per plan: sources (partial) (OpenAlex rerun 2026-12-04: all preregistered queries rerun unchanged, logged in openalex-rerun-2026-12-04.jsonl in this spec folder; low overlap with the Crossref set, new hits not stance-coded, base rates and verdicts unchanged; see redteam JSON)

## Phase 8: Convergence

- [X] T014 Record in research.md that the round-5 re-review (review-round5-C10.json closure.new_red_team_needed false) found no reason replaced or materially reworded since RP-147, so no new red team is needed; redteam-C10.json unchanged, in specs/rp-147-c10-redteam/research.md per review-round5-C10.json closure (missing)

## Phase 9: OpenAlex rerun coding (2026-12-04)

- [x] T015 Stance-code the 796 OpenAlex-rerun works not in the Crossref/DataCite screening (title + abstract via 16 batched openalex_id calls), append rows to docs/lab/paper/evidence/literature/screening-redteam-C10.csv and the rerun call lines to search-log-redteam-C10.jsonl, and record base_rate_openalex_only_2026_12_04 beside the unchanged base_rate in redteam-C10.json (done: opposes R1 17/179, R2 21/174, R3 12/174, R4 21/180, claim 16/159; 10 opposes-direct works flagged for full-text reading; verdicts unchanged)
- [x] T016 Full-text follow-up 2026-12-04 of the 10 OpenAlex-rerun works coded opposes and direct: 8 checked (W4399640955 and W4415795387 skipped as the conceded Staab finding; EchoLeak already a counted C10-R3 contrary), 7 read in open full text with PDFs and sha256 in gitignored docs/lab/pdf/ (1 OpenAlex id-filter request, 8/8 identities agree); per-work stance, directness, anchor, finding and quote in docs/lab/paper/evidence/literature/redteam-C10.json openalex_fulltext_reads_2026_12_04; the 8 screening-redteam-C10.csv rows updated with the title-only coding kept in the note; 3 counted contrary entries added to lit/C10.json (Tracking Conversations under R1, AgentDoxx under R2, Illusion of Local Privacy under R4; awaiting re-review) with RT1-10, RT2-11, RT3-11, RT4-12 responses; verdicts unchanged; one R4 revised_text qualifier proposed to the lead (not applied)
