---
description: "Task list for RP-145 red team C08"
---

# Tasks: RP-145 Red team C08

**Input**: Design documents from `specs/rp-145-c08-redteam/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/redteam-output.md
**Tests**: validation script per quickstart.md (no product tests).

Scratch dir (S): `%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/redteam-c08/`

## Phase 1: Setup

- [X] T001 Create scratch dir S and write the search helper S/search.py (OpenAlex per-page 10 pages 1-2 with bearer header from openalex_key, Crossref rows 15 with User-Agent `MidiGenesis-research/0.1`; appends one SearchCall line per call to docs/lab/paper/evidence/literature/search-log-redteam-C08.jsonl; never logs the key)

## Phase 2: Foundational

- [X] T002 Confirm the 36 preregistered queries in specs/rp-145-c08-redteam/spec.md are unchanged before the first call (blind inputs only read so far)

## Phase 3: User Story 1 - Blind opposing case (P1)

**Goal**: logged search, screened corpus with base rates, verified opposing evidence per reason.
**Independent test**: log has all 36 queries; CSV has >=15 screened per call; included works verified.

- [X] T003 [US1] Run the 9 C08-R1 queries via S/search.py; save raw hits to S/hits-R1.json
- [X] T004 [P] [US1] Run the 9 C08-R2 queries; S/hits-R2.json
- [X] T005 [P] [US1] Run the 9 C08-R3 queries; S/hits-R3.json
- [X] T006 [P] [US1] Run the 9 C08-R4 queries; S/hits-R4.json
- [X] T007 [US1] Screen top 15+ hits per call by title/abstract; write docs/lab/paper/evidence/literature/screening-redteam-C08.csv (`work_key,title,year,reason,stance(opposes|supports|mixed|irrelevant),decision(include|exclude),exclusion_reason`), one row per work per reason
- [X] T008 [US1] For candidate includes: resolve identity in OpenAlex + Crossref, download OA PDF to docs/pdf/<work_key>.pdf, record sha256, read the locator, extract method/sample/result with numbers, quote (<15 words), direct, music_domain
- [X] T009 [US1] Write negation and opposing argument per reason (verified evidence only) into S/draft.json

## Phase 4: User Story 2 - Selection audit (P1)

**Goal**: per-reason audit, verdict, wording. **Independent test**: every disputed C08 link named by work_key.

- [X] T010 [US2] Read `git show HEAD:docs/lab/paper/evidence/literature/C08.json` and the working copy (read only), lit/review-round2-*.json and lit/review-round3-C08.json if present, docs/lab/paper/argument-nodes/C08.md, C08 section of docs/lab/paper/counterarguments.md
- [X] T011 [US2] Per reason: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict (stands|narrow|concede|drop), proposed wording, must_answer

## Phase 5: User Story 3 - Claim-level verdict (P2)

- [X] T012 [US3] Write claim_verdict, strongest_counterargument, proposed_claim_wording

## Phase 6: Polish

- [X] T013 Write docs/lab/paper/evidence/literature/redteam-C08.json (indent=1, UTF-8, LF) per contracts/redteam-output.md
- [X] T014 Run S/validate.py per quickstart.md (parse, counts, quotes <15 words, sha256 recheck, base rates match CSV); confirm `git status` touches only allowed paths

## Dependencies

T001 -> T002 -> T003..T006 (parallel) -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014. US2 depends on US1 (blindness).

## Implementation strategy

MVP = US1 (blind case). Then audit (US2), claim verdict (US3), validation.

## Phase 7: Convergence

- [X] T015 Once the OpenAlex daily budget resets, rerun the 36 preregistered queries on OpenAlex (per-page 10, pages 1-2) and resolve every included work's identity in OpenAlex; append the calls to docs/lab/paper/evidence/literature/search-log-redteam-C08.jsonl per FR-005 (done 2026-12-03: 72 OpenAlex calls, no 429; 13+1 included works resolved; rerun 2026-12-04 via the shared OpenAlex client: 72 calls, all HTTP 200, exact paths and work ids in specs/rp-145-c08-redteam/openalex-rerun-2026-12-04.jsonl; counts +0.1-1.0% on 32/36 queries)
- [X] T016 Screen the new OpenAlex hits into docs/lab/paper/evidence/literature/screening-redteam-C08.csv and recompute the base rates in docs/lab/paper/evidence/literature/redteam-C08.json per SC-001 / spec Assumptions (done 2026-12-03: 572 new rows; base_rate replaced, old kept as base_rate_crossref_datacite; disclosed in search_note; 2026-12-04 rerun: 5 new records screened (4 irrelevant, 1 mixed/exclude), base_rate and base_rate_openalex_only updated with old/new in openalex_rerun_2026_12_04; no verdict change)
- [X] T017 Record in docs/lab/paper/evidence/literature/redteam-C08.json that the blind draft for T009 is S/draft-blind.md (Markdown), not S/draft.json, per T009 (done: t017_note)
