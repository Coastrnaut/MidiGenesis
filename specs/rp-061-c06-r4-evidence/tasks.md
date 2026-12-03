# Tasks: Evidence C06-R4 (RP-061)

**Input**: Design documents from `specs/rp-061-c06-r4-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-060 finished writing `docs/lab/paper/lit/C06.json`.

Paths relative to `C:/GIT/MidiGenesis`; env `SPECIFY_FEATURE_DIRECTORY=specs/rp-061-c06-r4-evidence`,
`SPECIFY_FEATURE_NO_PERSIST=1`; Python `-I`; scratch `.../scratchpad/sk-c06/`.

## Phase 1: Setup

- [ ] T001 Back up the three C06 lit files to `sk-c06/backup-rp061/` with sha256
- [ ] T002 List existing C06-R4 `work_key`s (links and contrary) from `docs/lab/paper/lit/C06.json` into `sk-c06/rp061-existing.txt`

## Phase 2: Foundational

- [ ] T003 Load the three records from `docs/lab/paper/lit/candidates/scout-hci/C06-R4.json` into `sk-c06/rp061-candidates.json` (links: arxiv:2407.00215, doi:10.1145/3613904.3642495; contrary: doi:10.1145/3654777.3676450); skip and log any already present

## Phase 3: User Story 1 - Candidates verified and merged (P1)

**Goal**: three candidates decided.
**Independent test**: quickstart steps 1-3.

- [ ] T004 [P] [US1] Identity for arxiv:2407.00215 via OpenAlex into `sk-c06/rp061-verify.json`
- [ ] T005 [P] [US1] Identity for doi:10.1145/3613904.3642495 and doi:10.1145/3654777.3676450 via Crossref (fill the missing year from the registry) into `sk-c06/rp061-verify.json`
- [ ] T006 [US1] PDF in `docs/pdf/` with sha256 compare for all three; re-fetch once only from arXiv or an open-access ACM/author copy if missing; drop if no lawful copy; record in `sk-c06/rp061-verify.json`
- [ ] T007 [US1] Read each locator yourself (McAleese Fig 1 p2, Sec 3 p8; Ferdowsi Sec 5.1 p4; Shankar Sec 1, 5.2.2, 7) and confirm findings; write each link's `entailment` naming the kind of check (separate trained critic; executed runtime values) and who judged, and Shankar's `bearing` scoped to LLM graders, in `sk-c06/rp061-verify.json`
- [ ] T008 [US1] Merge verified links into C06-R4 `links` and Shankar et al. into `contrary` in `docs/lab/paper/lit/C06.json` (all scout fields, `"revision": 3`, `"merged_from": "scout-hci"`, `"directness": "indirect"`, `verification`, `"review_status": "awaiting re-review"`)
- [ ] T009 [US1] Append one decision row per candidate to `docs/lab/paper/lit/screening-C06.csv` with `claim_reason` C06-R4

## Phase 4: User Story 2 - Argument note (P1)

**Independent test**: quickstart step 5.

- [ ] T010 [US2] Rewrite C06-R4 `argument_note` in `docs/lab/paper/lit/C06.json` in at most 4 sentences per research D6, conceding Kamoi et al. (unrealistic oracles) and Shankar et al. (LLM graders need validation), noting MidiGenesis checks are deterministic yet need validity evidence (C13); merged support marked "pending re-review"

## Phase 5: User Story 3 - Directness settled (P2)

**Independent test**: quickstart step 4.

- [ ] T011 [US3] Run >= 6 queries over >= 2 sources per research D5; append to `docs/lab/paper/lit/search-log-C06.jsonl` (tag `RP-061 no-direct`); screen hits into `lit/screening-C06.csv`
- [ ] T012 [US3] Add `no_direct_search` to C06-R4 in `docs/lab/paper/lit/C06.json`

## Phase 6: Polish

- [ ] T013 Validate `docs/lab/paper/lit/C06.json` parses; run `specs/rp-061-c06-r4-evidence/quickstart.md` checks
- [ ] T014 During converge, record in `specs/rp-061-c06-r4-evidence/tasks.md` the Huang et al. round-1 "direct" flag and status "implemented, awaiting re-review"

## Dependencies

Setup → Foundational → US1 → US2 → US3 → Polish (same file for T008, T010, T012).

## Parallel example

T004 and T005 together; T011 queries during T007 reading.

## Implementation strategy

MVP = US1; then note; then trail.
