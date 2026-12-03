# Tasks: Evidence C07-R2 (RP-063)

**Input**: Design documents from `specs/rp-063-c07-r2-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: runs after RP-062 (T010 done); edits `docs/lab/paper/lit/C07.json` sequentially. Phase B starts only after
the lead's "proceed".

## Phase 1: Setup

- [X] T001 Snapshot `docs/lab/paper/lit/C07.json` to the scratchpad `sk-c07/C07.before-rp063.json`, confirm it parses, and re-derive the C07-R2 baseline (links; counted per `docs/lab/paper/claim-evidence-matrix.csv`: Gray 1981, Haerder-Reuter, Pillai, SeraEdit counted; IteraSong partial)

## Phase 2: Foundational

- [X] T002 Count the OpenAlex searches already used by RP-062 in `docs/lab/paper/lit/search-log-C07.jsonl` and confirm this feature's budget (<= 10 OpenAlex searches, total per worker <= 60)

## Phase 3: User Story 1 - Atomicity evidence intact (P1)

**Goal**: >= 3 counted, 1 direct (SeraEdit), IteraSong partial. **Independent test**: quickstart step 1 and the matrix.

- [X] T003 [US1] Check C07-R2 links in `docs/lab/paper/lit/C07.json` against the matrix; change no link field; record any mismatch for the lead
- [X] T004 [US1] Append to C07-R2 `note` in `docs/lab/paper/lit/C07.json` one dated sentence: Gray, Haerder and Reuter, and Pillai et al. also support C09, so they are not independent corroboration across the two claims; IteraSong stays partial for R2 (undefined consistency metric, no injected failure)

## Phase 4: User Story 2 - Crash-time search logged and closed (P1)

**Goal**: absence claim backed by >= 6 queries over >= 2 sources. **Independent test**: quickstart step 2.

- [X] T005 [US2] Run the planned OpenAlex queries (`search=` "crash consistency music editor", "digital audio workstation crash recovery", "atomic save music notation software", "collaborative music editing transaction rollback"; `select=` fields, `per-page<=10`, bearer header from the key file, never printed) and append each to `docs/lab/paper/lit/search-log-C07.jsonl` with notes starting "C07-R2"
- [X] T006 [US2] Run Crossref `query.bibliographic=` "DAW project file corruption crash" (User-Agent MidiGenesis-research/0.1) and one WebSearch "score editor crash partial edit study pdf"; append both to `docs/lab/paper/lit/search-log-C07.jsonl` with notes starting "C07-R2"
- [X] T007 [US2] Screen every examined hit into `docs/lab/paper/lit/screening-C07.csv` (claim_reason C07-R2): include only peer-reviewed or marked-preprint open-access studies testing partial-change avoidance under failure in music software; general crash-consistency studies only as indirect and only if they add beyond Pillai et al.; documentation and marketing excluded
- [X] T008 [US2] If a hit is included: verify identity (Crossref/OpenAlex), cache the OA PDF in `docs/pdf/` with sha256 and source URL, read the locator, and add it as a C07-R2 link in `docs/lab/paper/lit/C07.json` with full link fields and `"revision": 3` (unreviewed); open-access copy only, quotes under 15 words (FR-009)
- [X] T009 [US2] If no direct crash study is included: add `no_direct_search` to C07-R2 in `docs/lab/paper/lit/C07.json` as {scope: "crash-time sub-question; R2 keeps its direct link (SeraEdit)", question, sources, queries (count and "search-log-C07.jsonl, notes C07-R2, <date>"), date, outcome}

## Phase 5: User Story 3 - Argument note (P2)

**Goal**: note follows only from counted links and states the in-memory limit. **Independent test**: quickstart step 3.

- [X] T010 [US3] Check C07-R2 `argument_note` in `docs/lab/paper/lit/C07.json` (<= 4 sentences; Gray and Haerder-Reuter define atomic commit, Pillai gives the storage proviso, SeraEdit observes it in memory; IteraSong not cited as evidence; crash caveat on Pillai); keep if compliant, otherwise minimally edit; mention the T009 search outcome only if it changes the concession

## Phase 6: Polish

- [X] T011 Run quickstart.md steps 1-4 and the contract checks in `specs/rp-063-c07-r2-evidence/contracts/reason-evidence.md`; confirm reasons C07-R1, R3, R4 are byte-identical to the T001 snapshot
- [X] T012 Record the outcome (queries, hits, links added or none, direct count) for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001-T002 → US1 (T003-T004) → US2 (T005-T009) → US3 (T010) → T011-T012. RP-064 starts after T011.
Parallel: T005 and T006 [different sources]; screening (T007) after both.

## Implementation strategy

MVP = US2 (the logged closure is the only new evidence). US1 and US3 are consistency edits.

## Phase 7: Convergence

- [ ] T013 Lead: independent re-review of the C07-R2 changes in `docs/lab/paper/lit/C07.json` (dated C09 note sentence, argument note without IteraSong, one-line `no_direct_search` for the crash-time sub-question; the string form follows the standing lead decision and supersedes the object form in T009 and data-model.md), then rerun `docs/lab/paper/tools/integrate.py`; feature state until then: implemented, awaiting re-review per FR-010 (missing; owned by the lead)
