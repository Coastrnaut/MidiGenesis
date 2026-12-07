# Tasks: RP-143 Red team C06

**Input**: specs/rp-143-c06-redteam/ (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)
Scratch: `%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/redteam-c06` (S below). Lit dir: docs/lab/paper/evidence/literature (L below).

## Phase 1: Setup

- [X] T001 Create scratch dir S and empty L/search-log-redteam-C06.jsonl and L/screening-redteam-C06.csv (header `work_key,title,year,reason,stance,decision,exclusion_reason`)
- [X] T002 Write search runner S/search.py (OpenAlex bearer header from openalex_key, never printed; per-page 10, pages 1-2; Crossref UA MidiGenesis-research/0.1, rows 15; appends SearchCall lines `{"ts","rp":"RP-143","reason","source","query","hits","screened"}` to L/search-log-redteam-C06.jsonl; saves hits with abstracts to S/hits/)

## Phase 2: Foundational (blind)

- [X] T003 Confirm blind inputs only (C06 claim_text/revised_claim/reason text/revised_text, scope.md); negations N1..N4 and the aesthetic-clause negation recorded in specs/rp-143-c06-redteam/spec.md before any search

## Phase 3: User Story 1 - Blind opposing case (P1)

**Independent test**: redteam evidence entries verified (sha256, locator, quote < 15 words); log and CSV complete.

- [X] T004 [US1] Run the 9 preregistered R1 queries (+ Crossref for (X)) via S/search.py, log to L/search-log-redteam-C06.jsonl
- [X] T005 [US1] Run the 9 preregistered R2 queries (+ Crossref for (X)), log to L/search-log-redteam-C06.jsonl
- [X] T006 [US1] Run the 9 preregistered R3 queries (+ Crossref for (X)), log to L/search-log-redteam-C06.jsonl
- [X] T007 [US1] Run the 9 preregistered R4 queries (+ Crossref for (X)), log to L/search-log-redteam-C06.jsonl
- [X] T008 [US1] Run the 8 claim-level (aesthetic clause) queries (+ Crossref for (X)), log to L/search-log-redteam-C06.jsonl under reason C06-claim
- [X] T009 [US1] Screen >= 15 hits per query (stance "opposes|supports|mixed|irrelevant" judged against the original reason text; decision "include|exclude", exclusion_reason empty iff include; unique per (work_key, reason)) into L/screening-redteam-C06.csv
- [X] T010 [US1] Resolve identity of included works (OpenAlex id + Crossref/DataCite DOI) and download OA PDFs to docs/pdf/ (new files only), record sha256 in S/verify.json
- [X] T011 [US1] Read locators in each PDF; record method, sample, numeric result, quote (<15 words), direct, music_domain, limitations in S/evidence.json
- [X] T012 [US1] Draft negation and opposing argument per reason (why/because tested) in S/opposing.json

## Phase 4: User Story 2 - Unblind audit (P1)

**Independent test**: each reason has audit, verdict in {stands, narrow, concede, drop}, proposed_wording, must_answer.

- [X] T013 [US2] Read L/C06.json in full, L/review-round2-*.json, L/review-round3-C06.json (if present), docs/lab/paper/argument-nodes/C06.md and the C06 section of docs/lab/paper/counterarguments.md
- [X] T014 [US2] Per reason: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict, proposed wording, must_answer in S/audit.json

## Phase 5: User Story 3 - Claim verdict (P2)

- [X] T015 [US3] Write claim_verdict (incl. ruling on the aesthetic clause), strongest_counterargument, proposed_claim_wording and assemble L/redteam-C06.json (indent=1, UTF-8, LF)

## Phase 6: Polish

- [X] T016 Run quickstart checks (S/check.py): JSON/JSONL/CSV parse, >= 8 queries per reason, all queries preregistered (or openalex-title), sha256 matches, quotes < 15 words, verdict set
- [X] T017 Confirm write-set: only spec dir, three L/*redteam-C06* files and new docs/pdf files changed (git status), no git writes, .specify/feature.json untouched

## Dependencies

T001-T002 -> T003 -> T004..T008 (sequential for API politeness) -> T009 -> T010 -> T011 -> T012 -> T013 (unblinding only after T012) -> T014 -> T015 -> T016 -> T017.

## Parallel opportunities

None used: API calls run sequentially; screening and verification depend on the search output.

## Implementation strategy

MVP = US1 (blind opposing case). US2 and US3 complete the deliverable; RP-123 consumes it.

## Phase 7: Convergence

- [X] T018 Set evidence `bearing` relative to each reason in docs/lab/paper/evidence/literature/redteam-C06.json (Huang under R2 = supports; Exact Feedback under R3 = mixed; Stroebl under R4 = opposes) per FR-005 (partial)
- [X] T019 Record in redteam-C06.json notes that 10 Crossref calls ran (plan summary said 13) per plan: Summary (partial)
