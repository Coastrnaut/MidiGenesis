# Tasks: RP-146 Red team C09

**Input**: Design documents from `specs/rp-146-c09-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md, quickstart.md

Scratch dir: `%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/redteam-c09/` (abbrev. `$SCR`). No git writes.

## Phase 1: Setup

- [X] T001 Create scratch dir `$SCR` and confirm the write-set (spec dir, docs/lab/paper/evidence/literature/redteam-C09.json, docs/lab/paper/evidence/literature/search-log-redteam-C09.jsonl, docs/lab/paper/evidence/literature/screening-redteam-C09.csv, new docs/pdf/*.pdf)
- [X] T002 Write a stdlib search runner `$SCR/search.py` (OpenAlex `per-page=10` pages 1-2 with bearer header read from openalex_key, Crossref `rows=15` with User-Agent `MidiGenesis-research/0.1`) that appends SearchCall lines `{"ts","rp":"RP-146","reason","source","query","hits","screened"}` to docs/lab/paper/evidence/literature/search-log-redteam-C09.jsonl and saves raw hits (title, year, doi, id, abstract) to `$SCR/hits/`

## Phase 2: Foundational

- [X] T003 Confirm blind-phase boundary: only claim_text, revised_claim, reasons[].text/revised_text of docs/lab/paper/evidence/literature/C09.json and docs/lab/paper/scope.md read; preregistered queries fixed in specs/rp-146-c09-redteam/spec.md

## Phase 3: User Story 1 - Blind opposing case (P1)

**Goal**: negation, logged search, screened corpus, verified opposing argument per reason.
**Independent test**: quickstart.md steps 2-4.

- [X] T004 [US1] Run the 9 C09-R1 queries (OpenAlex p1+p2; Crossref for 3) and log every call to docs/lab/paper/evidence/literature/search-log-redteam-C09.jsonl
- [X] T005 [US1] Run the 9 C09-R2 queries likewise
- [X] T006 [US1] Run the 9 C09-R3 queries likewise
- [X] T007 [US1] Run the 9 C09-R4 queries likewise
- [X] T008 [US1] Screen >=15 hits per query from title/abstract; write unique (work_key, reason) rows to docs/lab/paper/evidence/literature/screening-redteam-C09.csv with header `work_key,title,year,reason,stance,decision,exclusion_reason`, stance in {opposes,supports,mixed,irrelevant}, decision in {include,exclude}, exclusion_reason empty iff include
- [X] T009 [US1] Verify each candidate include: OpenAlex id + Crossref/DataCite DOI, download OA PDF to docs/pdf/, record sha256, read the locator, record method/sample/numbers, quote <15 words, direct, music_domain (data in `$SCR/evidence.json`)
- [X] T010 [US1] Compute base rate per reason (screened, opposes, supports, mixed) from the CSV
- [X] T011 [US1] Draft opposing argument per reason from verified evidence only ("why?"/"because" tests)

## Phase 4: User Story 2 - Selection audit (P1)

**Goal**: per-reason audit, verdict, wording. Depends on Phase 3 complete (blindness).
**Independent test**: redteam-C09.json names disputed links by work_key.

- [X] T012 [US2] Read docs/lab/paper/evidence/literature/C09.json (HEAD via `git show` and working copy, read-only), lit/review-round2-C07-C08-C09-C20.json, lit/review-round3-C09.json, other review files covering C09, docs/lab/paper/argument-nodes/C09.md and the C09 section of docs/lab/paper/counterarguments.md
- [X] T013 [US2] For each reason, list missed contrary works, cherry-picked/unrepresentative links, overstated links, directness disputes, base-rate comment
- [X] T014 [US2] Assign verdict (stands|narrow|concede|drop), proposed_wording and must_answer per reason

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T015 [US3] Write claim_verdict, strongest_counterargument, proposed_claim_wording

## Phase 6: Polish

- [X] T016 Assemble docs/lab/paper/evidence/literature/redteam-C09.json (indent=1, UTF-8, LF) per data-model.md RedteamC09 schema
- [X] T017 Run quickstart.md checks with `$SCR/check.py` (JSON parse, log/query match, CSV header and enums, sha256 recomputation, quote length, verdict enum); confirm `git status` shows no files outside the write-set changed by this feature

## Dependencies

Setup -> Foundational -> US1 (T004-T007 sequential API use, then T008-T011) -> US2 -> US3 -> Polish. US2 must not start before US1 search and screening are complete (blindness).

## Parallel opportunities

T004-T007 could run in parallel but are kept sequential for polite API use; T009 downloads may run in parallel per work.

## Implementation strategy

MVP = US1 (blind case with logged and screened corpus). Then audit (US2) and claim verdict (US3).

## Execution notes (implement)

- T002/T004-T007: the OpenAlex key's daily budget was exhausted (HTTP 429 `daily_budget`) by other agents, so searches used the free anonymous OpenAlex tier (no key, no spend) at per-page 10, page 1, plus Crossref top 15 for every query: 25 hits screened per query (36 queries, 77 logged calls; 5 R2 calls logged twice after a Crossref 429 re-run).
- T008: 841 unique (work, reason) rows; base rates R1 18/40/21 (opposes/supports/mixed), R2 9/36/22, R3 17/18/46, R4 26/28/53.
- T009: 14 verified evidence items (13 opposing or mixed, 1 supporting for fairness); 3 have no DOI (USENIX, thesis) and are identified by OpenAlex plus the publisher or repository record.
- T011: blind arguments were written to the scratchpad before Phase 2 and carried into `opposing_argument`.
- T017: checker OK; two quotes are verbatim in the PDF but split by a ligature or two-column extraction, checked by reading.

## OpenAlex re-run (2026-12-03)

- [X] T018 Re-run the 36 unique preregistered OpenAlex queries (the 39 anonymous calls in lit/search-log-redteam-C09.jsonl) with the bearer key, page 1, per-page 10; compare counts and returned works with screening-redteam-C09.csv: all 36 counts equal and all 360 works already screened for the same reason, so base rates are unchanged; search_note in lit/redteam-C09.json updated and the 36 calls logged

## OpenAlex re-run with the shared client (2026-12-04)

- [x] T019 Re-run the 36 unique preregistered OpenAlex queries (the 39 anonymous calls) with oa.py (bearer header, page 1, per-page 10), compare with the anonymous run and the 2026-12-03 re-run, screen new works, update base rates; resolve the openalex pending markers in lit/review-round6-C09.json. Outcome: all counts grew 0.3-5% (index growth); 31/36 queries same 10 works; 5 C09-R4 queries each returned 1 new work, screened (2 mixed, 3 irrelevant, excluded); R4 base rate 218 26/28/53/111 -> 223 26/28/55/114, R1-R3 unchanged; no verdict or wording change; OptFS W2009404871 and FSCQ W2073742357 verified. Report: specs/rp-146-c09-redteam/openalex-rerun-2026-12-04.json
