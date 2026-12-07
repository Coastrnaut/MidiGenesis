# Tasks: RP-149 Red team C12

**Input**: Design documents from `specs/rp-149-c12-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md

Paths: `lit/` = `docs/lab/paper/evidence/literature/`; scratch = session scratchpad `redteam-c12/`.

## Phase 1: Setup

- [X] T001 Create scratch dir `redteam-c12/` and confirm the write-set (spec dir, lit/redteam-C12.json, lit/search-log-redteam-C12.jsonl, lit/screening-redteam-C12.csv, docs/pdf) for RP-149

## Phase 2: Foundational (blind phase start)

- [X] T002 Record blind inputs (C12 claim_text, revised_claim, reason text/revised_text; scope.md) in specs/rp-149-c12-redteam/spec.md §Blind inputs
- [X] T003 Write negations N1-N4 and claim-level negation in specs/rp-149-c12-redteam/spec.md §Negations
- [X] T004 Preregister >= 8 queries per reason (36 total, 8 Crossref repeats) in specs/rp-149-c12-redteam/spec.md §Preregistered queries before any search call

## Phase 3: User Story 1 - Blind opposing case per reason (P1)

**Goal**: strongest verified opposing case per reason without seeing C12 sources.
**Independent test**: each reason in lit/redteam-C12.json has negation, opposing_argument and >= 2 verified evidence entries (or a stated none).

- [X] T005 [US1] Run the 36 OpenAlex queries (per-page 10, pages 1-2) and 8 Crossref repeats (rows 15) with a scratch script; append each call to lit/search-log-redteam-C12.jsonl as `{"ts","rp":"RP-149","reason","source","query","hits","screened"}`
- [X] T006 [US1] Screen every returned hit (>= 15 per query) into lit/screening-redteam-C12.csv with `stance` in {opposes, supports, mixed, irrelevant} and `decision` in {include, exclude}; exclusion_reason empty iff include; unique on (work_key, reason)
- [X] T007 [US1] For each include candidate resolve identity in OpenAlex + Crossref/DataCite, download OA PDF to docs/pdf/, compute sha256
- [X] T008 [US1] Read locators in full text; record method, sample, result numbers, quote (< 15 words), direct, music_domain, bearing, limitations in scratch evidence notes
- [X] T009 [US1] Draft opposing_argument per reason (why/because tests) in scratch `redteam-c12/draft.json` before unblinding

## Phase 4: User Story 2 - Audit of the paper's selection (P1)

**Goal**: per-reason audit and verdict after unblinding. **Depends on**: T009.
**Independent test**: each reason has audit, verdict in {stands, narrow, concede, drop}, proposed_wording, must_answer.

- [X] T010 [US2] Read lit/C12.json in full, lit/review-round2-*.json (C12 parts), lit/review-round3-C12.json if present, docs/lab/paper/argument-nodes/C12.md and the C12 section of counterarguments.md
- [X] T011 [US2] Compare to red-team corpus: missed_contrary, cherry_picking, overstated_links, directness_disputes, base_rate_comment per reason
- [X] T012 [US2] Assign verdict and proposed_wording and must_answer per reason

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T013 [US3] Write claim_verdict, strongest_counterargument, proposed_claim_wording and base_rate into lit/redteam-C12.json (indent=1, UTF-8, LF)

## Phase 6: Polish

- [X] T014 Validate per specs/rp-149-c12-redteam/quickstart.md (parse JSON/JSONL/CSV, sha256 recompute, quote length, query counts)
- [X] T015 Confirm `git status --short` shows changes only in the allowed write-set; no git writes

## Dependencies

T001 → T002-T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013 → T014 → T015. Blindness forbids
starting US2 before T009. Parallel: T007 downloads can run concurrently (max 4 helper processes).

## Implementation strategy

MVP = US1 (blind opposing case); US2 and US3 complete the deliverable for RP-129.

## Implementation notes (RP-149)

- T005 deviation: OpenAlex daily budget on the shared key was exhausted (HTTP 429) before the first call; the 36
  preregistered queries ran on Crossref (top 15) and DataCite arXiv (prefix 10.48550, top 15) instead: 72 calls, plus
  4 logged supplementary C12-R3 calls (2 queries). Recorded in redteam-C12.json `deviations`.
- T006: 682 screened rows; T007-T008: 14 included works verified (sha256 recomputed, quotes checked against the PDF text).
- T009 blind draft kept in the session scratchpad (`redteam-c12/draft.json`) before Phase 2 reading.

## Phase 7: Convergence

- [X] T016 Record the Phase-2 inputs actually read (incl. lit/review-round2-C10-C11-C12-C14.json C12 entries) in docs/lab/paper/evidence/literature/redteam-C12.json per FR-007 (partial)
- [X] T017 Resolve OpenAlex identity for the 14 included works once the shared key's daily budget resets, and fill `openalex` in docs/lab/paper/evidence/literature/redteam-C12.json per FR-005 (done 2026-12-03: 14/14 resolved by DOI lookup with the authenticated key, title exact, no mismatch; calls logged in search-log-redteam-C12.jsonl)
- [X] T018 OpenAlex follow-up 2026-12-04 via the shared bearer-key client: 14 identities reconfirmed (no mismatch); base-rate rerun of the 36 preregistered queries on OpenAlex (per_page 10, pages 1-2, 72 calls, 696 unique hits screened by title) in openalex-rerun-2026-12-04.jsonl / -screening.csv; old vs new base rate recorded in lit/redteam-C12.json deviations and base_rate_comment; no verdict change
- [x] T019 C12-R4 full-text follow-up 2026-12-04: 8 OpenAlex-rerun R4 'opposes' leads read in OA full text (PDFs + sha256 in docs/lab/pdf/, gitignored); per-work stance/directness/anchor/finding in lit/redteam-C12.json reasons[3].openalex_fulltext_reads_2026_12_04; 8 rows appended to screening-redteam-C12.csv (origin noted, not in base_rate); full-text columns added to openalex-rerun-2026-12-04-screening.csv; 4 counted contrary entries added to lit/C12.json R4 (awaiting re-review); verdict concede and R4 wording unchanged
