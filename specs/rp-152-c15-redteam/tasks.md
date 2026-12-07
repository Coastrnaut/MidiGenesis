# Tasks: RP-152 Red team C15 (opposing literature review)

**Input**: Design documents from `specs/rp-152-c15-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md

**Tests**: no product tests; one validator script (quickstart step 2). Helper scripts live in the scratch dir
`<scratchpad>/redteam-c15/` (not committed).

## Phase 1: Setup

- [X] T001 Confirm blind inputs only were read (C15.json claim_text, revised_claim, reason text/revised_text; docs/lab/paper/scope.md) and record them for `blind_inputs` in specs/rp-152-c15-redteam/spec.md §Blind inputs
- [X] T002 Write search helper (OpenAlex works search, Bearer key header from openalex_key, never logged) in <scratchpad>/redteam-c15/oa_search.py

## Phase 2: Foundational

- [X] T003 Run all 37 preregistered queries (spec §Preregistered queries) via OpenAlex (per-page 10, two pages; on budget refusal fall back to Crossref/Europe PMC with the source logged), store raw top-20 results in <scratchpad>/redteam-c15/oa/, append one log line per call `{ts, rp, reason, source, query, hits, screened}` to docs/lab/paper/evidence/literature/search-log-redteam-C15.jsonl

## Phase 3: User Story 1 - Blind opposing case (P1)

**Goal**: negation + strongest verified opposing argument per reason, without reading the paper's sources.
**Independent test**: screening CSV complete; each reason has >=1 verified evidence item with sha256 and locator.

- [X] T004 [US1] Screen top 15 hits per query from titles/abstracts; write docs/lab/paper/evidence/literature/screening-redteam-C15.csv (`work_key,title,year,reason,stance(opposes|supports|mixed|irrelevant),decision(include|exclude),exclusion_reason`), unique on (work_key, reason)
- [X] T005 [US1] Resolve identity of each include candidate in OpenAlex + Crossref (DOI) or DataCite (arXiv DOI), logging identity calls to docs/lab/paper/evidence/literature/search-log-redteam-C15.jsonl
- [X] T006 [US1] Download OA full text to docs/pdf/ (new files only), compute sha256, extract text to <scratchpad>/redteam-c15/txt/
- [X] T007 [US1] Read locators; record method, sample, numeric result, quote (<15 words), direct, music_domain, bearing, limitations per evidence item in <scratchpad>/redteam-c15/evidence.json
- [X] T008 [US1] Write per-reason opposing argument (passes why/because tests; weighs surveys/replications above single cases per FR-010) in <scratchpad>/redteam-c15/blind_case.md before unblinding

## Phase 4: User Story 2 - Audit of the paper's selection (P1)

**Goal**: unblinded audit per reason.
**Independent test**: each reason has an audit block and an allowed verdict.

- [X] T009 [US2] Read docs/lab/paper/evidence/literature/C15.json in full (HEAD via `git show HEAD:docs/lab/paper/evidence/literature/C15.json` and the working copy; read-only, another agent is editing it), docs/lab/paper/evidence/literature/review-round2-*.json (C15 parts), docs/lab/paper/evidence/literature/review-round3-C15.json if present, docs/lab/paper/argument-nodes/C15.md and the C15 section of docs/lab/paper/counterarguments.md
- [X] T010 [US2] Compare against the red-team corpus: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment; verdict + proposed wording + must_answer per reason in <scratchpad>/redteam-c15/audit.json

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T011 [US3] Assemble docs/lab/paper/evidence/literature/redteam-C15.json (claim, rp, date, blind_inputs, preregistered_queries, base_rate from CSV counts, reasons[], claim_verdict, strongest_counterargument, proposed_claim_wording); indent=1, UTF-8, LF

## Phase 6: Polish

- [X] T012 Run validator <scratchpad>/redteam-c15/validate.py (schema keys, >=8 queries/reason, >=15 screened/query or all hits, base_rate = CSV counts, sha256 matches, quotes <15 words, verdict values) and fix failures
- [X] T013 Check `git status --short` shows only specs/rp-152-c15-redteam/ and the three red-team lit files changed by this feature; lit/C15.json not written; no git writes

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013.
US2 depends on US1 (blind case fixed before unblinding). US3 depends on US2.

## Parallel opportunities

Within T005/T006, identity lookups and downloads per work are independent (run sequentially to be polite to APIs).

## Implementation strategy

MVP = US1 (blind case). Then US2 audit, then US3 assembly and validation.

## Phase 7: Convergence

- [X] T014 Resolve OpenAlex work IDs for all 11 included evidence items once the OpenAlex daily budget resets (no funds added), add DataCite arXiv-DOI identity lookups for huang2018-musictransformer (arXiv 1809.04281) and lehmkuhl2025-piano (arXiv 2511.07268), log each call to docs/lab/paper/evidence/literature/search-log-redteam-C15.jsonl and fill the `openalex` fields in docs/lab/paper/evidence/literature/redteam-C15.json per FR-005 (done 2026-12-03: 11/11 resolved, title exact; both DataCite lookups confirm; 18 calls logged); re-checked 2026-12-04 by work id: 11/11 agree (Shih 2022 vs 2023 noted); the 11 OpenAlex-down screening rows and the 8 empty openalex fields in lit/C15.json now carry verified IDs
- [X] T015 Read the OA full text of the two opposing screening rows held back while OpenAlex was down (koops2018 W2890600644 R1, tomasevic2021 W3187543148 R2; PDFs in gitignored docs/lab/pdf/ with sha256) and decide inclusion per FR-005 in docs/lab/paper/evidence/literature/screening-redteam-C15.csv and docs/lab/paper/evidence/literature/redteam-C15.json (done 2026-12-04: both included, koops2018 indirect on R1, tomasevic2021 direct on R2; stances and base rates unchanged; verdicts unchanged; DeepBach author names in lit/C15.json checked against OpenAlex W2560316200, already correct UTF-8, no edit)
