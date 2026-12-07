# Tasks: RP-142 Red team C05

**Input**: Design documents from `specs/rp-142-c05-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md, quickstart.md
**Tests**: validation checks from quickstart.md only (no code tests requested).

## Phase 1: Setup

- [X] T001 Create scratch directory `redteam-c05/` in the session scratchpad and confirm the write-set (spec dir, docs/lab/paper/evidence/literature/redteam-C05.json, search-log-redteam-C05.jsonl, screening-redteam-C05.csv, new docs/pdf/*.pdf)
- [X] T002 Write the search script `redteam-c05/search.py` (OpenAlex per-page=15 with bearer key read from file, never printed; Crossref rows=15 with User-Agent MidiGenesis-research/0.1) saving raw hits to `redteam-c05/hits/`

## Phase 2: Foundational

- [X] T003 Confirm the 36 preregistered queries in specs/rp-142-c05-redteam/spec.md are final before any search call (blind; no C05 links read)

## Phase 3: User Story 1 - Blind opposing case (P1)

**Goal**: negation, logged search, screening and verified opposing evidence per reason.
**Independent test**: quickstart checks 2-4 pass.

- [X] T004 [US1] Run all R1..R4 queries (OpenAlex; Crossref for (X) queries) and append each call to docs/lab/paper/evidence/literature/search-log-redteam-C05.jsonl as {"ts","rp":"RP-142","reason","source","query","hits","screened"}
- [X] T005 [US1] Screen the top 15 hits per call (title + abstract) into docs/lab/paper/evidence/literature/screening-redteam-C05.csv with header "work_key,title,year,reason,stance,decision,exclusion_reason"; stance in opposes|supports|mixed|irrelevant; decision include|exclude; exclusion_reason empty iff include; unique per (work_key, reason)
- [X] T006 [US1] Resolve identity (OpenAlex + Crossref or DataCite) of every included work and download OA PDFs to docs/pdf/, recording sha256
- [X] T007 [US1] Read the locator of each included work and record method, sample, numeric result, quote (<15 words), direct, music_domain, bearing and limitations in `redteam-c05/evidence.json`
- [X] T008 [US1] Draft the opposing argument per reason (why/because tests) and compute base rates (screened, opposes, supports, mixed) per reason

## Phase 4: User Story 2 - Audit of the paper's selection (P1)

**Goal**: unblind audit and verdict per reason. **Independent test**: quickstart check 5.

- [X] T009 [US2] Read `git show HEAD:docs/lab/paper/evidence/literature/C05.json` and the working copy (read-only), docs/lab/paper/evidence/literature/review-round2-*.json, review-round3-C05.json if present, docs/lab/paper/argument-nodes/C05.md and the C05 section of docs/lab/paper/counterarguments.md
- [X] T010 [US2] Per reason, record missed contrary works, cherry-picking, overstated links, directness disputes, base-rate comment, verdict (stands|narrow|concede|drop), proposed_wording and must_answer

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T011 [US3] Write claim_verdict, strongest_counterargument and proposed_claim_wording, and assemble docs/lab/paper/evidence/literature/redteam-C05.json (indent=1, UTF-8, LF)

## Phase 6: Polish

- [X] T012 Run the quickstart validation script `redteam-c05/check.py` (parse, counts, sha256, quote length, verdict set) and confirm no file outside the write-set changed and lit/C05.json was not written

## Dependencies

T001-T003 → T004 → T005 → T006 → T007 → T008 → T009 (unblind only after T008) → T010 → T011 → T012.
Parallel: PDF downloads in T006 can run concurrently per work; nothing else is parallel (blind ordering).

## Implementation strategy

MVP = US1 (blind case with logged search and verified evidence); US2 and US3 complete the audit.
