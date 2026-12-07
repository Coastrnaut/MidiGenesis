# Tasks: RP-141 Red team C04

**Input**: specs/rp-141-c04-redteam/ (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)
Scratch: `%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/redteam-c04` (S below). Lit dir: docs/lab/paper/evidence/literature (L below).

## Phase 1: Setup

- [X] T001 Create scratch dir S and empty L/search-log-redteam-C04.jsonl and L/screening-redteam-C04.csv (header `work_key,title,year,reason,stance,decision,exclusion_reason`)
- [X] T002 Write search runner S/search.py (OpenAlex bearer header from openalex_key, never printed; Crossref UA MidiGenesis-research/0.1; per-page 15; appends SearchCall lines to L/search-log-redteam-C04.jsonl; saves hits with abstracts to S/hits/)

## Phase 2: Foundational (blind)

- [X] T003 Confirm blind inputs only (C04 claim_text/revised_claim/reason text/revised_text, scope.md); negations N1..N4 recorded in specs/rp-141-c04-redteam/spec.md before any search

## Phase 3: User Story 1 - Blind opposing case (P1)

**Independent test**: redteam evidence entries verified (sha256, locator, quote < 15 words); log and CSV complete.

- [X] T004 [US1] Run the 9 preregistered R1 queries (+ Crossref for (X)) via S/search.py, log to L/search-log-redteam-C04.jsonl
- [X] T005 [US1] Run the 9 preregistered R2 queries (+ Crossref for (X)), log to L/search-log-redteam-C04.jsonl
- [X] T006 [US1] Run the 9 preregistered R3 queries (+ Crossref for (X)), log to L/search-log-redteam-C04.jsonl
- [X] T007 [US1] Run the 9 preregistered R4 queries (+ Crossref for (X)), log to L/search-log-redteam-C04.jsonl
- [X] T008 [US1] Screen top 15 hits per call (stance opposes|supports|mixed|irrelevant; decision include|exclude with reason; unique per (work_key, reason)) into L/screening-redteam-C04.csv
- [X] T009 [US1] Resolve identity of included works (OpenAlex id + Crossref/DataCite DOI) and download OA PDFs to docs/pdf/ (new files only), record sha256 in S/verify.json
- [X] T010 [US1] Read locators in each PDF; record method, sample, numeric result, quote (<15 words), direct, music_domain, limitations in S/evidence.json
- [X] T011 [US1] Draft negation and opposing argument per reason (why/because tested) in S/opposing.json

## Phase 4: User Story 2 - Unblind audit (P1)

**Independent test**: each reason has audit, verdict in {stands, narrow, concede, drop}, proposed_wording, must_answer.

- [X] T012 [US2] Read L/C04.json in full, L/review-round2-*.json, L/review-round3-C04.json (if present), docs/lab/paper/argument-nodes/C04.md and the C04 section of docs/lab/paper/counterarguments.md
- [X] T013 [US2] Per reason: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict, proposed wording, must_answer in S/audit.json

## Phase 5: User Story 3 - Claim verdict (P2)

- [X] T014 [US3] Write claim_verdict, strongest_counterargument, proposed_claim_wording and assemble L/redteam-C04.json (indent=1, UTF-8, LF)

## Phase 6: Polish

- [X] T015 Run quickstart checks (S/check.py): JSON/JSONL/CSV parse, >= 8 calls per reason, all queries preregistered, sha256 matches, quotes < 15 words, verdict set
- [X] T016 Confirm write-set: only spec dir, three L/*redteam-C04* files and new docs/pdf files changed (git status), no git writes

## Dependencies

T001-T002 -> T003 -> T004..T007 [parallelizable as API calls are independent but run sequentially for politeness] -> T008 -> T009 -> T010 -> T011 -> T012 (unblinding only after T011) -> T013 -> T014 -> T015 -> T016.

## Implementation strategy

MVP = US1 (blind opposing case). US2 and US3 complete the deliverable; RP-121 consumes it.

## Implementation notes (2026-12-03)

- 47 search calls logged (36 preregistered on OpenAlex, 9 Crossref repeats, 2 non-preregistered R4 citation-chase queries recorded under `followup_queries`); 673 screening rows; 27 verified evidence entries (sha256 of docs/pdf copies, locators read via pdftotext).
- Blind order: opposing case written to scratch `opposing.json` before C04 links, notes, reviews, argument node or counterarguments were opened.
- Unverified candidate: Wu 2026 "Informed but Still Colliding" (Zenodo replication package 10.5281/zenodo.23113537); manuscript not openly available, reported in the R4 audit only.
- Concurrent edits by another session to lit/C04.json and argument-nodes/C04.md were observed in git status; this feature did not write them.
- Quickstart checks: scratch `check.py` prints OK.
