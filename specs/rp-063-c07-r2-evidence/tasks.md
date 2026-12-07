# Tasks: Evidence C07-R2 (RP-063)

**Input**: Design documents from `specs/rp-063-c07-r2-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: runs after RP-062 (T010 done); edits `docs/lab/paper/evidence/literature/C07.json` sequentially. Phase B starts only after
the lead's "proceed".

## Phase 1: Setup

- [X] T001 Snapshot `docs/lab/paper/evidence/literature/C07.json` to the scratchpad `sk-c07/C07.before-rp063.json`, confirm it parses, and re-derive the C07-R2 baseline (links; counted per `docs/lab/paper/claim-evidence-matrix.csv`: Gray 1981, Haerder-Reuter, Pillai, SeraEdit counted; IteraSong partial)

## Phase 2: Foundational

- [X] T002 Count the OpenAlex searches already used by RP-062 in `docs/lab/paper/evidence/literature/search-log-C07.jsonl` and confirm this feature's budget (<= 10 OpenAlex searches, total per worker <= 60)

## Phase 3: User Story 1 - Atomicity evidence intact (P1)

**Goal**: >= 3 counted, 1 direct (SeraEdit), IteraSong partial. **Independent test**: quickstart step 1 and the matrix.

- [X] T003 [US1] Check C07-R2 links in `docs/lab/paper/evidence/literature/C07.json` against the matrix; change no link field; record any mismatch for the lead
- [X] T004 [US1] Append to C07-R2 `note` in `docs/lab/paper/evidence/literature/C07.json` one dated sentence: Gray, Haerder and Reuter, and Pillai et al. also support C09, so they are not independent corroboration across the two claims; IteraSong stays partial for R2 (undefined consistency metric, no injected failure)

## Phase 4: User Story 2 - Crash-time search logged and closed (P1)

**Goal**: absence claim backed by >= 6 queries over >= 2 sources. **Independent test**: quickstart step 2.

- [X] T005 [US2] Run the planned OpenAlex queries (`search=` "crash consistency music editor", "digital audio workstation crash recovery", "atomic save music notation software", "collaborative music editing transaction rollback"; `select=` fields, `per-page<=10`, bearer header from the key file, never printed) and append each to `docs/lab/paper/evidence/literature/search-log-C07.jsonl` with notes starting "C07-R2"
- [X] T006 [US2] Run Crossref `query.bibliographic=` "DAW project file corruption crash" (User-Agent MidiGenesis-research/0.1) and one WebSearch "score editor crash partial edit study pdf"; append both to `docs/lab/paper/evidence/literature/search-log-C07.jsonl` with notes starting "C07-R2"
- [X] T007 [US2] Screen every examined hit into `docs/lab/paper/evidence/literature/screening-C07.csv` (claim_reason C07-R2): include only peer-reviewed or marked-preprint open-access studies testing partial-change avoidance under failure in music software; general crash-consistency studies only as indirect and only if they add beyond Pillai et al.; documentation and marketing excluded
- [X] T008 [US2] If a hit is included: verify identity (Crossref/OpenAlex), cache the OA PDF in `docs/pdf/` with sha256 and source URL, read the locator, and add it as a C07-R2 link in `docs/lab/paper/evidence/literature/C07.json` with full link fields and `"revision": 3` (unreviewed); open-access copy only, quotes under 15 words (FR-009)
- [X] T009 [US2] If no direct crash study is included: add `no_direct_search` to C07-R2 in `docs/lab/paper/evidence/literature/C07.json` as {scope: "crash-time sub-question; R2 keeps its direct link (SeraEdit)", question, sources, queries (count and "search-log-C07.jsonl, notes C07-R2, <date>"), date, outcome}

## Phase 5: User Story 3 - Argument note (P2)

**Goal**: note follows only from counted links and states the in-memory limit. **Independent test**: quickstart step 3.

- [X] T010 [US3] Check C07-R2 `argument_note` in `docs/lab/paper/evidence/literature/C07.json` (<= 4 sentences; Gray and Haerder-Reuter define atomic commit, Pillai gives the storage proviso, SeraEdit observes it in memory; IteraSong not cited as evidence; crash caveat on Pillai); keep if compliant, otherwise minimally edit; mention the T009 search outcome only if it changes the concession

## Phase 6: Polish

- [X] T011 Run quickstart.md steps 1-4 and the contract checks in `specs/rp-063-c07-r2-evidence/contracts/reason-evidence.md`; confirm reasons C07-R1, R3, R4 are byte-identical to the T001 snapshot
- [X] T012 Record the outcome (queries, hits, links added or none, direct count) for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001-T002 → US1 (T003-T004) → US2 (T005-T009) → US3 (T010) → T011-T012. RP-064 starts after T011.
Parallel: T005 and T006 [different sources]; screening (T007) after both.

## Implementation strategy

MVP = US2 (the logged closure is the only new evidence). US1 and US3 are consistency edits.

## Phase 7: Convergence

- [X] T013 Lead: independent re-review of the C07-R2 changes in `docs/lab/paper/evidence/literature/C07.json` (dated C09 note sentence, argument note without IteraSong, one-line `no_direct_search` for the crash-time sub-question; the string form follows the standing lead decision and supersedes the object form in T009 and data-model.md), then rerun `docs/lab/paper/tools/integrate.py`; feature state until then: implemented, awaiting re-review per FR-010 (missing; owned by the lead) — done: lit/review-round3-C07.json (C07-R2 no_direct_search string and RP-063 trail, dated note sentences, argument notes), re-checked in review-round4/5-C07.json; ledger RP-063 done ac8ee31f

## Phase 8: Convergence

- [X] T014 Verify (Crossref identity 10.1145/3450338, sha256 of docs/pdf/rebello2020-fsync-atc.pdf, Abstract/Sec 1 read) and merge Rebello et al. 2020 into C07-R2 `contrary` of docs/lab/paper/evidence/literature/C07.json (merged_from "redteam-RP-144", revision 3, review_status "awaiting re-review"), noting SQLite among the failing applications, per redteam-C07 R2 missed_contrary[0] (missing)
- [X] T015 Verify (Crossref 10.14778/3681954.3681980, sha256 of docs/pdf/lazyfs2024-vldb.pdf, Abstract read) and merge Ramos et al. 2024 into C07-R2 `contrary` per redteam-C07 R2 missed_contrary[1] (missing)
- [X] T016 Verify (DataCite 10.5281/zenodo.23371574, sha256, Abstract/Sec 1 read) and merge Madan and Tiwari 2026 into C07-R2 `contrary` (mixed: decision recording decides replay safety) per redteam-C07 R2 missed_contrary[2] (missing)
- [X] T017 Record CrashMonkey/ACE (TOS 2019, PDF behind bot check) as an unverified lead not merged, with a screening row, per redteam-C07 R2 missed_contrary[3] (missing)
- [X] T018 Reverse the Pillai et al. 2014 use: move it from C07-R2 links to `contrary` with its headline result (60 vulnerabilities in 11 applications, SQLite among them) and keep the mitigating half in the same entry, per redteam-C07 R2 cherry_picking[0] (contradicts)
- [X] T019 Mark Gray 1981 and Haerder-Reuter 1983 as definitional (design-property support only) and keep IteraSong partial, per redteam-C07 R2 overstated_links (partial)
- [X] T020 Narrow SeraEdit's R2 directness_scope to in-memory rollback of a failed check, not atomic commit on storage, per redteam-C07 R2 directness_disputes[0] (partial)
- [X] T021 Apply verdict concede: R2 revised_text becomes the design-property wording (all of a proposal or none; crash-time atomicity not claimed by the paper's evidence) with the merged R4 corollary (a refused proposal is never written to the committed store), old text logged in wording_log, argument_note rewritten, per redteam-C07 R2 verdict/proposed_wording and R4 verdict (contradicts)
- [X] T022 Move Bernstein et al. Ch.6 and Kung-Robinson (deferred update) from old R4 into C07-R2 links (merged_from "C07-R4 (RP-144 merge)", revision 3, awaiting re-review) and merge Hapuarachchi 2026 (docs/pdf/2611.27090.pdf; rollback recovered 1 of 15 reports) as R2 contrary for effects outside the store, per redteam-C07 R4 must_answer (missing)
- [X] T023 Answer must_answer: state that no paper experiment crash-tests the commit and save path; developer conformance tests exist (tests/fault/*, tests/fault_storage.cmake, MG-563..MG-565) but are not counted as evidence; cite Pillai, Rebello and Ramos as why the condition cannot be assumed, per redteam-C07 R2 must_answer (missing)
- [X] T024 Answer the base-rate comment (22 opposing bug studies vs 0 in C07-R2 contrary): log identity queries in search-log-C07.jsonl and screening rows, per redteam-C07 R2 base_rate_comment (missing)
- [X] T025 Write C07-R2 `redteam_response` covering every R2 audit item, verdict, must_answer and the R4-merge; validate C07.json parses, per brief (missing)

## Phase 9: Convergence

- [X] T026 Add `source_url` and `cache_file` to the C07-R2 Kung-Robinson link (https://www.eecs.harvard.edu/~htk/publication/1981-tods-kung-robinson.pdf; docs/pdf/kung1981.pdf) and Bernstein et al. Ch.6 link (https://www.microsoft.com/en-us/research/wp-content/uploads/2016/05/chapter6.pdf; docs/pdf/bhg1987-chapter6.pdf), verifying each URL's download sha256 against the cached copy, per review-round4-C07 links[2-3] PROVENANCE GATE (missing)
- [X] T027 Replace "storage studies replicated from 2014 to 2024" with "reported repeatedly from 2014 to 2024" in the C07-R2 argument_note, per review-round4-C07 argument_notes[1] (contradicts)
- [X] T028 Set review_status "reviewed (review-round4-C07)" on the reviewed C07-R2 entries (Kung-Robinson, Bernstein, SeraEdit; Pillai, Rebello, Ramos, Madan-Tiwari, Hapuarachchi contrary) and add `answer_type` to every C07-R2 redteam_response item, per review-round4-C07 record_fixes[4] and the brief legend (missing)

## Phase 10: Convergence

- [X] T029 Fix the malformed Ramos et al. 2024 (doi:10.14778/3681954.3681980) contrary `bearing` in C07-R2 ('(a separate study, not a replication)., so' -> '(a separate study, not a replication), so'), logging the previous wording, per review-round5-C07 W1 and contrary_reviews[0] (contradicts)
- [X] T030 Replace the stale status strings on C07-R2: redteam_response[0] action '(revision 3, awaiting re-review)' -> '(revision 3; reviewed in review-round4-C07)', and add 'reviewed (...)' suffixes to the two link `change` fields that still say 'needs independent re-review', per review-round5-C07 W9 (partial)
