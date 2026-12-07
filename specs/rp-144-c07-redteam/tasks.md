# Tasks: RP-144 Red team C07

**Input**: specs/rp-144-c07-redteam/ (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)
Scratch: `%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/redteam-c07` (S below). Lit dir: docs/lab/paper/evidence/literature (L below).

## Phase 1: Setup

- [X] T001 Create scratch dir S and empty L/search-log-redteam-C07.jsonl and L/screening-redteam-C07.csv (header `work_key,title,year,reason,stance,decision,exclusion_reason`)
- [X] T002 Write search runner S/search.py (OpenAlex bearer header from openalex_key, never printed; per-page 10, pages 1-2; Crossref UA MidiGenesis-research/0.1 rows 15; appends SearchCall lines to L/search-log-redteam-C07.jsonl; saves hits with abstracts to S/hits/)

## Phase 2: Foundational (blind)

- [X] T003 Confirm blind inputs only (C07 claim_text/revised_claim/reason text/revised_text, scope.md); negations N1..N4 and 36 queries recorded in specs/rp-144-c07-redteam/spec.md before any search

## Phase 3: User Story 1 - Blind opposing case (P1)

**Independent test**: redteam evidence entries verified (sha256, locator, quote < 15 words); log and CSV complete.

- [X] T004 [US1] Run the 9 preregistered R1 queries (+ Crossref for (X)) via S/search.py, log to L/search-log-redteam-C07.jsonl
- [X] T005 [US1] Run the 9 preregistered R2 queries (+ Crossref for (X)), log to L/search-log-redteam-C07.jsonl
- [X] T006 [US1] Run the 9 preregistered R3 queries (+ Crossref for (X)), log to L/search-log-redteam-C07.jsonl
- [X] T007 [US1] Run the 9 preregistered R4 queries (+ Crossref for (X)), log to L/search-log-redteam-C07.jsonl
- [X] T008 [US1] Screen every logged hit (title + abstract) into L/screening-redteam-C07.csv: stance in {opposes,supports,mixed,irrelevant}, decision in {include,exclude}, exclusion_reason empty iff include; unique per (work_key, reason)
- [X] T009 [US1] Verify included works: OpenAlex + Crossref/DataCite identity, OA PDF to docs/pdf/, sha256, read locator, method/sample/numbers, quote < 15 words, direct, music_domain (S/verified.json)
- [X] T010 [US1] Draft per-reason opposing_argument from verified evidence only (S/blind_case.json), before opening any Phase 2 input

## Phase 4: User Story 2 - Audit of the paper's selection (P1)

**Independent test**: each reason has audit, verdict, proposed_wording, must_answer.

- [X] T011 [US2] Read L/C07.json in full, L/review-round2-*.json (C07 parts), L/review-round3-C07.json if present, docs/lab/paper/argument-nodes/C07.md, C07 section of docs/lab/paper/counterarguments.md
- [X] T012 [US2] Per reason: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict, proposed wording, must_answer (S/audit.json)

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T013 [US3] Write claim_verdict, strongest_counterargument, proposed_claim_wording and assemble L/redteam-C07.json (indent=1, UTF-8, LF) with base_rate from the CSV

## Phase 6: Polish

- [X] T014 Run quickstart checks (JSON/JSONL/CSV parse, >= 8 calls per reason, >= 15 screened per call, sha256 match, quotes < 15 words) with S/check.py
- [X] T015 Confirm write-set: only spec dir, three L redteam-C07 files and new docs/pdf PDFs changed; no git writes

## Dependencies

T001-T003 -> T004-T007 (parallel by reason) -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014 -> T015.
US2 depends on US1 (blind before unblind); US3 depends on US2.

## Parallel opportunities

T004-T007 are independent query batches; PDF downloads in T009 can run in parallel (max 4 processes).

## Implementation strategy

MVP = US1 (blind opposing case). Then US2 audit, then US3 claim verdict.
