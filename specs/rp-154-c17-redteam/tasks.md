---

description: "Task list for RP-154 Red team C17"
---

# Tasks: RP-154 Red team C17

**Input**: Design documents from `specs/rp-154-c17-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md, quickstart.md

Scratch directory (S): `%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/redteam-c17/`
Lit directory (L): `docs/lab/paper/evidence/literature/`

## Phase 1: Setup

- [X] T001 Create scratch directory S (scripts and raw hits) and confirm the write-set: specs/rp-154-c17-redteam, L/redteam-C17.json, L/search-log-redteam-C17.jsonl, L/screening-redteam-C17.csv, new docs/pdf/*.pdf
- [X] T002 Record the OpenAlex 429 `daily_budget` probe as the reason for the Crossref + DataCite fallback (note field in each log line of L/search-log-redteam-C17.jsonl)

## Phase 2: Foundational (blind)

- [X] T003 Confirm negations N1..N4 and the 36 preregistered queries are in specs/rp-154-c17-redteam/spec.md before any search call (FR-001, FR-002)
- [X] T004 Write S/search.py that parses the preregistered queries from spec.md and runs each on Crossref (rows 20) and DataCite `client-id=arxiv.content` (page size 15), saving raw hits to S/raw/ and appending `{"ts","rp":"RP-154","reason","source","query","hits","screened"}` per call to L/search-log-redteam-C17.jsonl

## Phase 3: User Story 1 - Blind opposing case per reason (P1) MVP

**Goal**: per reason, negation + opposing argument from verified evidence.
**Independent Test**: redteam-C17.json reasons carry evidence entries with sha256, locator, quote < 15 words.

- [X] T005 [US1] Run S/search.py for R1..R4 (72 calls) and check the log has >= 8 distinct queries per reason
- [X] T006 [US1] Screen every returned hit (>= 15 per query per source) into L/screening-redteam-C17.csv, columns `work_key,title,year,reason,stance,decision,exclusion_reason`, unique on (work_key, reason); off-topic first pass, manual stance on all candidates
- [X] T007 [P] [US1] R1: shortlist, download OA PDFs to docs/pdf/, sha256, read locators; record method/sample/result with numbers, direct, music_domain
- [X] T008 [P] [US1] R2: same as T007 for R2 candidates
- [X] T009 [P] [US1] R3: same as T007 for R3 candidates
- [X] T010 [P] [US1] R4: same as T007 for R4 candidates
- [X] T011 [US1] Draft opposing_argument per reason ("why?"/"because" test) from verified evidence only, in S/draft.json

## Phase 4: User Story 2 - Audit of the paper's selection (P1)

**Goal**: unblind audit per reason.
**Independent Test**: each reason has audit, verdict, proposed_wording, must_answer.

- [X] T012 [US2] Unblind: read L/C17.json in full, L/review-round2-*.json (C17 parts), L/review-round3-C17.json if present, docs/lab/paper/argument-nodes/C17.md, C17 section of docs/lab/paper/counterarguments.md
- [X] T013 [US2] Per reason: missed contrary works, cherry-picking, overstated links, directness disputes, base-rate comment vs CSV counts
- [X] T014 [US2] Per reason: verdict (stands|narrow|concede|drop), proposed_wording, must_answer

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T015 [US3] Claim verdict, strongest counterargument and proposed claim wording; write L/redteam-C17.json (indent=1, UTF-8, LF) per contracts/redteam-output.md

## Phase 6: Polish

- [X] T016 Run quickstart.md checks: JSON/JSONL/CSV parse, base rates equal CSV counts, sha256 recomputed, quotes < 15 words
- [X] T017 Confirm `git status --short` shows changes only in the write-set; no git writes

## Dependencies

T001-T004 → T005 → T006 → T007..T010 (parallel) → T011 → T012 → T013 → T014 → T015 → T016 → T017.
US2 depends on US1 (unblinding only after the blind case is drafted); US3 depends on US2.

## Parallel example

T007, T008, T009 and T010 touch different candidate sets and only add new PDFs; they can run together.

## Implementation Strategy

MVP = US1 (blind opposing case). Then the audit (US2) and claim verdict (US3) complete the output file.
