# Tasks: Evidence C09-R1 (RP-070)

**Input**: Design documents from `specs/rp-070-c09-r1-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only. Start after the lead's "proceed" (another agent is editing `docs/lab/paper/evidence/literature/C09.json`).
Single writer: RP-070..RP-073 edit `C09.json` serially in this order.

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-070-c09-r1-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch in
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c09/`.

## Phase 1: Setup

- [X] T001 Back up `docs/lab/paper/evidence/literature/C09.json`, `lit/search-log-C09.jsonl`, `lit/screening-C09.csv` to `sk-c09/backup-rp070/` and record their sha256
- [X] T002 Re-read the current C09-R1 object in `docs/lab/paper/evidence/literature/C09.json` (the review-fix pass may have changed it) and list existing link and contrary `work_key`s in `sk-c09/rp070-existing.txt`

## Phase 2: Foundational

- [X] T003 Load both candidates: `docs/lab/paper/evidence/literature/candidates/scout-repro/C09-R1.json` (arxiv:1810.02904) and the item of `lit/candidates/scout-contra/C09.json` with `target_reason` C09-R1 (url:usenix.org/conference/atc20/presentation/rebello); skip any whose `work_key` (or OSDI/arXiv twin) is in `sk-c09/rp070-existing.txt` and log the skip in `lit/screening-C09.csv`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: both candidates merged into `contrary` with `revision: 3`, `merged_from`, `bearing`, or dropped with a logged reason.
**Independent test**: quickstart steps 1-3, 6.

- [X] T004 [P] [US1] Verify identity of arxiv:1810.02904 via OpenAlex (bearer header from `openalex_key`, never printed) and record title, authors, year, OSDI 2018 venue in `sk-c09/rp070-verify.json`
- [X] T005 [P] [US1] Verify identity of Rebello et al. 2020 via OpenAlex title search and the USENIX ATC 2020 page in `sk-c09/rp070-verify.json`
- [X] T006 [US1] Hash `docs/pdf/repro-crashmonkey-1810.02904.pdf` and `docs/pdf/usenix-atc20-rebello.pdf` (fallback `out/paper-cache`); compare with scout `cache_sha256`; on mismatch re-fetch once from `source_url` (arXiv >= 3 s spacing, 60 s on 429) into `docs/pdf/`; record in `sk-c09/rp070-verify.json`
- [X] T007 [US1] Extract text and read each locator (Mohan: Abstract, Sec 1 pp. 1-2, Sec 3 bug study; Rebello: Abstract, Sec 4.3, Table 2); confirm or correct the finding (<= 2 sentences, quotes < 15 words) in `sk-c09/rp070-verify.json`
- [X] T008 [US1] Merge Mohan et al. into C09-R1 `contrary` in `docs/lab/paper/evidence/literature/C09.json`: all scout fields, `"bearing"` (proviso needed: file systems broke crash-consistency guarantees), `"revision": 3`, `"merged_from": "scout-repro"`, `verification`, `"review_status": "awaiting re-review"` (only if T004, T006, T007 passed)
- [X] T009 [US1] Merge Rebello et al. into C09-R1 `contrary` in `docs/lab/paper/evidence/literature/C09.json` with all scout fields (keep its `bearing`), `"revision": 3`, `"merged_from": "scout-contra"`, `verification`, `"review_status": "awaiting re-review"` (only if T005-T007 passed)
- [X] T010 [US1] Append one row per candidate decision to `docs/lab/paper/evidence/literature/screening-C09.csv` (`work_key,title,year,full_text,include|exclude,reason,C09-R1`)

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note follows only from counted links, keeps the round-2 corrections, concedes Zheng and Rebello.
**Independent test**: quickstart step 4.

- [X] T011 [US2] Rewrite C09-R1 `argument_note` in `docs/lab/paper/evidence/literature/C09.json` in at most 4 sentences per research D5: Haerder-Reuter and Gray entailment; Pillai ordering failures; Zheng et al. strongest contrary (12/15, SQLite rollback-journal loss on ext3/XFS, commercial database durability violation on Windows NTFS, WAL atomicity error without a power fault) and Rebello et al. (pending re-review) conceded via the proviso and fault-injection requirement; no music study

## Phase 5: User Story 3 - Directness recorded (P2)

**Goal**: `no_direct_search` one-line string with a logged trail.
**Independent test**: quickstart step 5.

- [X] T012 [US3] Run >= 6 queries over >= 2 sources (OpenAlex works search, Crossref; one `cites:` chaining step from Pillai et al.) per research D6; append each to `docs/lab/paper/evidence/literature/search-log-C09.jsonl` with notes tag `RP-070 no-direct`
- [X] T013 [US3] Screen any music hit at title/abstract level into `docs/lab/paper/evidence/literature/screening-C09.csv`; if a direct study is found, stop and report it to the lead instead of merging unverified
- [X] T014 [US3] Add `no_direct_search` (one-line string: query count, sources, result, date, "trail tagged RP-070 in search-log-C09.jsonl") to C09-R1 in `docs/lab/paper/evidence/literature/C09.json`

## Phase 6: Polish

- [X] T015 Validate `docs/lab/paper/evidence/literature/C09.json` parses and run all quickstart checks in `specs/rp-070-c09-r1-evidence/quickstart.md`
- [X] T016 Record status "implemented, awaiting re-review" and any flags for the lead (e.g. Mohan's published OSDI version not read) in the converge section of `specs/rp-070-c09-r1-evidence/tasks.md`

## Dependencies

- Phase 1 → Phase 2 → US1 → US2 (note cites merged contrary items) → US3 (T014 edits the same file).
- T004 and T005 in parallel; T006-T010 sequential; T012 queries may run while T007 reading is in progress (different files).

## Parallel example

- T004 and T005 (identity lookups) together.

## Implementation strategy

MVP = US1 (verified contrary merges). Then US2 note, then US3 trail, then polish. Stop and report on any identity or locator failure instead of guessing.

## Phase 7: Convergence

Status: implemented, awaiting re-review (2026-12-03). C09-R1: 3 counted links (unchanged, 0 direct); `contrary` 3 → 5
(Mohan et al. from scout-repro, Rebello et al. from scout-contra, both verified: identity, sha256, own-read locator);
`argument_note` rewritten (4 sentences; Zheng et al. strongest, Rebello and Mohan second, NTFS and WAL corrections kept);
`no_direct_search` added (8 queries over OpenAlex and Crossref, tagged RP-070). Lead flags: (1) the two Pillai et al.
`contrary` entries are not duplicates (Sec 4.1 SQLite rollback-journal durability vs Sec 4.2.2 Git/Mercurial
vulnerabilities; different findings and locators), so both are kept per lead decision 2; (2) Mohan's OSDI 2018 and ACM
TOS 2019 versions and Rebello's ACM TOS 2021 version were not read (arXiv and ATC copies only); (3) reviewer checklist
`checklists/evidence.md` left open for the independent reviewer.

- [X] T017 Independent re-review (lead) of the two merged C09-R1 `contrary` items and the rewritten `argument_note` in `docs/lab/paper/evidence/literature/C09.json` per FR-010 (partial)

## Phase 8: Convergence

Source: round-3 independent re-review `docs/lab/paper/evidence/literature/review-round3-C09.json` (both R1 contrary entries
accepted, with wording fixes; R1 stays 3 counted / 0 direct). The re-review completes T017.

- [X] T018 Correct the Rebello et al. `contrary` entry in `docs/lab/paper/evidence/literature/C09.json`: `bearing` and `entailment` say transactional engines did not survive a failed durability call (fsync I/O error), not an interrupted write; `context` says the application tests ran on CuttleFS emulating ext4, XFS and Btrfs behaviour per FR-006 (contradicts)
- [X] T019 Add to the Mohan et al. `contrary` `bearing` in `docs/lab/paper/evidence/literature/C09.json` that B3 crashes only after persistence points, so it bounds rather than exhausts file-system failure modes per FR-006 (partial)
- [X] T020 Rewrite the C09-R1 `argument_note` in `docs/lab/paper/evidence/literature/C09.json`: drop both "pending re-review" markers; Rebello wording (fsync I/O errors on durability calls, emulated per file system); state that the MidiGenesis save path has not been fault-injected (X4 excludes crash recovery), so the fault-injection requirement is unmet; at most 4 sentences per FR-006 (partial)
- [X] T021 Set `review_status` of both merged R1 `contrary` entries to the round-3 verdict (accepted as contrary, reviewer `independent-review-round3-C09`) and make `no_direct_search` say "among examined results" in `docs/lab/paper/evidence/literature/C09.json` per FR-010 (partial)
- [X] T022 Add the reviewer's proposed sentence (fsync failures in five stores; crash-consistency bugs in mature and verified file systems) to `revised_claim` in `docs/lab/paper/evidence/literature/C09.json` per review `claim_wording` (partial)

## Phase 9: Convergence

Source: red team RP-146 `docs/lab/paper/evidence/literature/redteam-C09.json` reason C09-R1 (verdict narrow). Each task answers one
red-team item; answers are recorded in a `redteam_response` list on C09-R1 in `docs/lab/paper/evidence/literature/C09.json`.

- [X] T023 Verify (Crossref/DataCite or PDF front matter, sha256 of the docs/pdf copy, locator read) and merge Zheng et al. FAST 2013 (SSD power faults, 13 of 15 devices) into C09-R1 `contrary` with `merged_from: "redteam-RP-146"`, `revision: 3`, `review_status: "awaiting re-review"` per RP-146 audit.missed_contrary[0] and FR-002 (missing)
- [X] T024 Verify and merge Warszawski and Bailis SIGMOD 2017 (ACIDRain, 17 of 22 from incorrect transaction use) into C09-R1 `contrary` the same way per RP-146 audit.missed_contrary[1] and FR-002 (missing)
- [X] T025 Screen Gao et al. FSE 2018 (crash-recovery bugs; no open-access text read by the red team): log the decision in `screening-C09.csv` and record in `redteam_response` per RP-146 audit.missed_contrary[2] and FR-005 (missing)
- [X] T026 Count Pillai et al. once, as contrary: remove it from C09-R1 `links` and consolidate its three `contrary` entries into one (SQLite rollback journal, Git and Mercurial, 60 vulnerabilities) per RP-146 audit.cherry_picking[0] (contradicts)
- [X] T027 Label Haerder and Reuter and Gray as principle papers (design, no measured recovery) in their `limitations` and concede in `argument_note` that all measured R1 evidence is contrary per RP-146 audit.cherry_picking[1] (partial)
- [X] T028 Replace the near-unfalsifiable proviso: set C09-R1 `revised_text` to a design-property wording naming the conditions (device, file system, fsync error handling, transaction scope) with a `wording_log` entry citing RP-146, status `narrowed` per RP-146 audit.overstated_links[0], verdict and proposed_wording (contradicts)
- [X] T029 Answer must_answer: state the MidiGenesis save-path facts and engineering tests that exist (WAL, synchronous FULL, BEGIN IMMEDIATE single writer; process-kill and simulated write-failure tests MG-339/MG-351, real disk faults MG-350, edit race MG-565) and what does not exist (hardware power cut, failed fsync on real hardware, any paper experiment) per RP-146 must_answer (partial)
- [X] T030 Record answers to the directness dispute (agreed) and the base-rate comment, and the claim-level strongest counterargument as it bears on R1, in `redteam_response` per RP-146 audit.directness_disputes, base_rate_comment, strongest_counterargument (partial)
- [X] T031 Record that C09-R1 now has 2 counted links (both principle papers, 0 direct), below the FR-001 target of 3, with the reason (Pillai moved to contrary) rather than adding a weak link per FR-001/SC-002 (partial)
- [X] T032 Append search-log and screening rows for the RP-146 merges (tag RP-070 redteam) per FR-005 (missing)

## Phase 10: Convergence

Source: independent round-4 re-review `docs/lab/paper/evidence/literature/review-round4-C09.json` (C09-R1 contrary_reviews,
argument_notes, engineering_citation_audit, no_direct_search_review). Code facts are re-verified read-only in the
worktree source before any wording is written.

- [X] T033 Replace C09-R1 `revised_text` with the reviewer's proposal (disk-full via the database page limit, lock, read-only and permission errors; not power loss or failed fsyncs) and log it in `wording_log` citing review round 4 per review-round4 claim_wording.r1_revised_text_proposal and engineering_citation_audit.overstatements[1] (contradicts)
- [X] T034 Fix the C09-R1 `argument_note`: "real disk-full" -> disk-full provoked via the SQLite page limit; lock and read-only file under MG-350, permission (deny ACE) and other-process lock under MG-563; one writing process per workspace (MG-325) and one writer thread in the studio (MG-324); default WAL with synchronous FULL and an explicit opt-in rollback-journal fallback per review-round4 argument_notes[C09-R1] and engineering_citation_audit.overstatements[2] (contradicts)
- [X] T035 Correct `redteam_response[1]` and `[9]`: replace "all writes go through one writer queue (MG-324)" with the per-project lock (MG-325) plus per-process writer queue (MG-324) and BEGIN IMMEDIATE; CLI and MCP refuse writes while another process holds the project per review-round4 engineering_citation_audit.overstatements[0] (contradicts)
- [X] T036 Fill Zheng et al. FAST 2013 `verification.identity` with the OpenAlex re-query (W1444959585: title, 4 authors, 2013, FAST) done with the bearer header, falling back to the reviewer's re-query record if OpenAlex refuses per review-round4 contrary_reviews[Zheng 2013] (partial)
- [X] T037 Append "red team RP-146: 0 of 197 screened" to C09-R1 `no_direct_search` per review-round4 no_direct_search_review[C09-R1] (partial)
- [X] T038 Append one search-log line (tag RP-070 review-round4) recording the identity re-query and the code checks per FR-005 (missing)

## Phase 11: Convergence

Source: independent round-5 re-review `docs/lab/paper/evidence/literature/review-round5-C09.json` after the round-4 fixes (commit 51f0ead5).

- [X] T039 Replace the stale `redteam_response[0].action` "merged contrary (redteam-RP-146, awaiting re-review)" with "merged contrary (redteam-RP-146; accepted in review round 4)" and log it in `wording_log` per review-round5 redteam_response_audit.badly_answered_or_stale[0] (contradicts)
- [X] T040 Point `redteam_response[10]` (claim level) to the C09 counterargument field and argument-nodes/C09.md instead of the non-existent "C09-ARG (RP-126)" per review-round5 redteam_response_audit.badly_answered_or_stale[2] (contradicts)
- [X] T041 Add `answer_type` to all 12 C09-R1 `redteam_response` items (0 c, 1 c, 2 c, 3 d, 4 c, 5 b, 6 c, 7 c, 8 b, 9 c, 10 c; review-round-4 log item c), checking each against its response per review-round5 redteam_response_audit.proposed_answer_types (missing)
