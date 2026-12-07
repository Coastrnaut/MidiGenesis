# Tasks: Evidence C09-R4 (RP-073)

**Input**: Design documents from `specs/rp-073-c09-r4-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-072 has finished writing `docs/lab/paper/evidence/literature/C09.json`
(serial writer order RP-070 → RP-073).

Paths relative to `C:/GIT/MidiGenesis`; env `SPECIFY_FEATURE_DIRECTORY=specs/rp-073-c09-r4-evidence`,
`SPECIFY_FEATURE_NO_PERSIST=1`; Python `-I`; scratch `sk-c09/` under the session scratchpad.

## Phase 1: Setup

- [X] T001 Back up `docs/lab/paper/evidence/literature/C09.json`, `lit/search-log-C09.jsonl`, `lit/screening-C09.csv` to `sk-c09/backup-rp073/` with sha256
- [X] T002 Re-read C09-R4 in `docs/lab/paper/evidence/literature/C09.json` and list existing link and contrary `work_key`s in `sk-c09/rp073-existing.txt`

## Phase 2: Foundational

- [X] T003 Load the three items of `docs/lab/paper/evidence/literature/candidates/scout-repro/C09-R4.json` (doi:10.1038/s41597-025-04976-z, doi:10.1017/S1355771806001543, doi:10.1162/comj_a_00147); skip any already in `sk-c09/rp073-existing.txt` and log the skip in `lit/screening-C09.csv`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: each candidate merged per research D2-D4 or dropped with a logged reason.
**Independent test**: quickstart steps 1-2, 5.

- [X] T004 [P] [US1] Resolve the three DOIs via Crossref (UA `MidiGenesis-research/0.1`) and record title, authors, year, venue in `sk-c09/rp073-verify.json`
- [X] T005 [US1] Hash `docs/pdf/repro-annotated-corpus-scidata2025.pdf`, `docs/pdf/repro-timetorewire-os2006.pdf`, `docs/pdf/repro-gesturefollowing-cmj2012.pdf` (fallback `out/paper-cache`); compare with scout `cache_sha256`; on mismatch re-fetch once from `source_url` into `docs/pdf/`; record in `sk-c09/rp073-verify.json`
- [X] T006 [US1] Extract text and read the locators (Hentschel: Background pp. 2-3, Methods release steps p. 4, Data Records p. 5; Polfreman: Sec 1 pp. 229-230, Sec 2 p. 231, Sec 6 pp. 241-242; Boutard: abstract p. 59, Discussion pp. 74-75); confirm or correct findings (<= 2 sentences, quotes < 15 words); for Polfreman record whether the text reports re-realisation from a self-describing record (research D3) in `sk-c09/rp073-verify.json`
- [X] T007 [US1] Merge Hentschel et al. into C09-R4 `links` in `docs/lab/paper/evidence/literature/C09.json`: all scout fields, `"directness": "direct"` with `limitations` noting a deployment report without measured reuse, `"revision": 3`, `"merged_from": "scout-repro"`, `verification`, `"review_status": "awaiting re-review"` (only if T004-T006 passed)
- [X] T008 [US1] Merge Polfreman et al. into C09-R4 `links` (indirect) or `contrary` (with `bearing`) per the T006 decision, with `"directness": "indirect"`, `"scout_directness": "direct"`, `"revision": 3`, `"merged_from": "scout-repro"`, `verification`, `"review_status": "awaiting re-review"` in `docs/lab/paper/evidence/literature/C09.json`
- [X] T009 [US1] Merge Boutard and Guastavino into C09-R4 `contrary` with `bearing` (a-posteriori documentation misses process knowledge), `"revision": 3`, `"merged_from": "scout-repro"`, `verification`, `"review_status": "awaiting re-review"` in `docs/lab/paper/evidence/literature/C09.json`
- [X] T010 [US1] Append one row per candidate decision (stage `full_text`, `claim_reason` C09-R4, placement and reason) to `docs/lab/paper/evidence/literature/screening-C09.csv`

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note from counted plus merged links; ReproZip not used as support; concessions named.
**Independent test**: quickstart step 3.

- [X] T011 [US2] Rewrite C09-R4 `argument_note` in `docs/lab/paper/evidence/literature/C09.json` in at most 4 sentences per research D5: RO-Crate and CDE base; Hentschel et al. (pending re-review) as music-domain deployment without measured reuse; concession (Guercio et al., Boutard and Guastavino, Polfreman if contrary, CDE limitations; ReproZip partial); no measured transfer study in music

## Phase 5: User Story 3 - Directness recorded (P2)

**Goal**: >= 6 logged no-direct queries; `no_direct_search` only if no direct link survived.
**Independent test**: quickstart step 4.

- [X] T012 [US3] Run >= 6 queries over OpenAlex and Crossref (plus one chaining step from RO-Crate) per research D6; append each to `docs/lab/paper/evidence/literature/search-log-C09.jsonl` with notes tag `RP-073 no-direct`
- [X] T013 [US3] Screen any music hit at title/abstract level into `docs/lab/paper/evidence/literature/screening-C09.csv`; report any direct transfer study to the lead instead of merging unverified
- [X] T014 [US3] If Hentschel et al. was dropped at T007, add `no_direct_search` (one-line string: query count, sources, result, date, trail tag RP-073) to C09-R4 in `docs/lab/paper/evidence/literature/C09.json`; otherwise record in `sk-c09/rp073-verify.json` that the field was not needed

## Phase 6: Polish

- [X] T015 Validate `docs/lab/paper/evidence/literature/C09.json` parses and run the quickstart checks in `specs/rp-073-c09-r4-evidence/quickstart.md`
- [X] T016 Record in the converge section of `specs/rp-073-c09-r4-evidence/tasks.md`: merges and drops, directness labels needing the lead's re-review (Hentschel provisional direct), status "implemented, awaiting re-review"

## Dependencies

Setup → Foundational → US1 → US2 (note cites merged items) → US3 (T014 edits the same file) → Polish.
T004 runs in parallel with T005 (different sources); T007-T009 sequential (same file).

## Parallel example

T004 (Crossref lookups) with T005 (hashing); T012 queries may run while T006 reading is in progress.

## Implementation strategy

MVP = US1 (verified merges, R4 reaches >= 3 links pending re-review). Then note, then trail, then polish. Stop and report on any identity or locator failure.

## Phase 7: Convergence

Status: implemented, awaiting re-review (2026-12-03). All 3 scout-repro candidates verified (Crossref and OpenAlex
identity, sha256 equal to `cache_sha256`, locators read in the cached copies) and merged with `revision: 3`,
`merged_from: "scout-repro"`, `music_domain: true`, `review_status: "awaiting re-review"`:
Hentschel et al. 2025 → `links`, directness "direct" (provisional, deployment report; reuse not measured);
Polfreman et al. 2006 → `contrary` (indirect, `scout_directness` "direct"; the text recommends generic formats but
reports no re-realisation from a self-describing record; locator extended with Sec 5 pp. 240-241);
Boutard and Guastavino 2012 → `contrary` (indirect qualifier). SC-002 per lead decision 4: counted 2 (RO-Crate, CDE)
+ merged pending 1 (Hentschel); closure at 3 waits for the re-review. `argument_note` rewritten (4 sentences; ReproZip
named only as partial, not support; Guercio, Polfreman, Boutard and CDE limits conceded). 8 no-direct queries logged
(OpenAlex 4 plus a cites-chain from RO-Crate, Crossref 3; tag RP-073); `no_direct_search` not written because
Hentschel survives as provisional direct; if the re-review downgrades it, add the field from that trail.

- [X] T017 Independent re-review (lead) of the three merged C09-R4 items, Hentschel's provisional "direct" label and the rewritten `argument_note` in `docs/lab/paper/evidence/literature/C09.json` per FR-011 and SC-002 (partial)

## Phase 8: Convergence

Source: round-3 independent re-review `docs/lab/paper/evidence/literature/review-round3-C09.json`: Hentschel et al. downgraded to
partial, indirect, not counted (C09-R4 2 counted / 0 direct); Polfreman and Boutard accepted as contrary with
rewording. The re-review completes T017.

- [X] T018 Update the Hentschel et al. link in `docs/lab/paper/evidence/literature/C09.json`: `directness` "indirect", `verdict` "partial", not counted, `venue` "Scientific Data 12:685"; correct `limitations` (each package is a ZIP of five TSV tables plus a JSON descriptor; tests only schema conformance; reuse not evaluated) per FR-010 and the review (contradicts)
- [X] T019 Add the reviewer's `no_direct_search` one-line string to C09-R4 in `docs/lab/paper/evidence/literature/C09.json` per FR-007/FR-013 (missing)
- [X] T020 Append one line to `docs/lab/paper/evidence/literature/search-log-C09.jsonl` (tag RP-073 correction) superseding the earlier "merged as provisional direct" notes, without editing them, and one correcting row in `docs/lab/paper/evidence/literature/screening-C09.csv` per FR-005 (missing)
- [X] T021 Correct Polfreman et al. in `docs/lab/paper/evidence/literature/C09.json`: Integra transfer problems are at the end of Sec 4, p. 239, and second-hand (Bullock and Coccioli 2005); locator and verification updated; bearing says "report" not "found" per FR-002 (contradicts)
- [X] T022 Correct Boutard and Guastavino in `docs/lab/paper/evidence/literature/C09.json`: bearing says the authors argue from one grounded-theory case (not test) that a-posteriori documentation misses process knowledge; "libraries and versions" locator pp. 65-66 added; weak qualifier per FR-002 (contradicts)
- [X] T023 Rewrite the C09-R4 `argument_note` in `docs/lab/paper/evidence/literature/C09.json` with the reviewer's Hentschel sentence, "report" for Polfreman, "argue from one grounded-theory case" for Boutard, no "pending re-review", final sentence kept; at most 4 sentences per FR-006 (contradicts)
- [X] T024 Set `review_status` of the three merged R4 items to their round-3 verdicts in `docs/lab/paper/evidence/literature/C09.json` per FR-011 (partial)

## Phase 9: Convergence

Source: red team RP-146 `docs/lab/paper/evidence/literature/redteam-C09.json` reason C09-R4 (verdict narrow). Answers are recorded in a
`redteam_response` list on C09-R4 in `docs/lab/paper/evidence/literature/C09.json`. Red-team merges carry `merged_from: "redteam-RP-146"`
(FR-003 names scout merges only).

- [X] T025 Verify (Crossref, sha256 of the docs/pdf copy, locator read) and merge Trisovic et al. Scientific Data 2022 (74% / 56% of archived R files failed) into C09-R4 `contrary`, `revision: 3`, `review_status: "awaiting re-review"` per RP-146 audit.missed_contrary[0] and FR-002 (missing)
- [X] T026 Verify and merge Shabani et al. ICSE 2025 (54.96% of Docker builds failed; 9.81% of buildable ones flaky) into C09-R4 `contrary`, qualifying Boettiger, per RP-146 audit.missed_contrary[1] (missing)
- [X] T027 Verify and merge Berweck 2012 thesis (47% of surveyed composers lost valued files through obsolescence; secondary report) into C09-R4 `contrary` per RP-146 audit.missed_contrary[2] (missing)
- [X] T028 Add Samuel and Mietchen 2024 to C09-R4 `contrary` as the same study already merged under C09-R2 (count once) per RP-146 audit.missed_contrary[3] (missing)
- [X] T029 Verify and add Ryan 2014 (Delphi experts expected 50 common formats readable for 20 years or more) as a supporting link for data-only archives, `merged_from: "redteam-RP-146"`, awaiting re-review, per RP-146 evidence (supporting) and FR-001 (partial)
- [X] T030 Mark CDE as an author-run evaluation of the authors' own packages and Boettiger as a perspective covering archived image tarballs only (partial, not counted), per RP-146 audit.cherry_picking[0-1] (contradicts)
- [X] T031 Narrow C09-R4 `revised_text` to data-only snapshots in open, documented formats, status `narrowed`, `wording_log` entry citing RP-146, and rewrite `argument_note` (at most 4 sentences) per RP-146 verdict, proposed_wording and FR-006 (contradicts)
- [X] T032 Answer must_answer: archive contents and readability without the app, the export-import tests that exist (MG-353, MG-390, MG-567) and what is untested (second machine, older or newer app version) per RP-146 must_answer (partial)
- [X] T033 Record answers to overstated_links (ReproZip), directness_disputes (Hentschel), base_rate_comment and the claim-level strongest_counterargument in `redteam_response` per RP-146 (partial)
- [X] T034 Append screening rows and one search-log line (tag RP-073 redteam) per FR-005 (missing)

## Phase 10: Convergence

Source: independent round-4 re-review `docs/lab/paper/evidence/literature/review-round4-C09.json` (C09-R4 links[Ryan 2014],
contrary_reviews[Shabani, Berweck], argument_notes[C09-R4], engineering_citation_audit.minor[0],
no_direct_search_review[C09-R4], claim_wording.r4_revised_text_proposal). Every fact re-read in the cached PDFs.

- [X] T035 Fix the Ryan 2014 link: entailment per the reviewer's text (single formats, not archives); limitations add two Delphi panels of 12 and 13 experts, the 50 formats are the most frequent extensions in NARA federal-agency records (no music formats), compression and aggregation containers (zip, tar) deliberately excluded so the ZIP container is not covered, and six experts' note that XML text stays readable while its meaning may not; verdict "supports (indirect; expert opinion, formats only)"; remove the pending marker; update locator and verification per review-round4 links[Ryan 2014] (contradicts)
- [X] T036 Replace C09-R4 `revised_text` with the reviewer's proposal (re-executing code or environments fail elsewhere or later; reading the tables needs the documented schema; second machine and other app versions untested) with a `wording_log` entry per review-round4 claim_wording.r4_revised_text_proposal and argument_notes[C09-R4] (contradicts)
- [X] T037 Fix the C09-R4 `argument_note` and `note`: Ryan sentence without "(pending re-review)" as expert opinion on single formats (containers such as ZIP not rated); "executable archives" -> "re-executing code or environments"; add the schema condition; counts 3 counted (RO-Crate, CDE, Ryan), 0 direct per review-round4 argument_notes[C09-R4] and reasons[C09-R4] (contradicts)
- [X] T038 Shabani et al.: limitations and bearing say recipe rebuilds on the authors' infrastructure over time, not transfers between machines per review-round4 contrary_reviews[Shabani] (partial)
- [X] T039 Berweck 2012: locator printed p. 170; limitations say the figures are third-hand, reported via Gagne's InterPARES 2 overview of Longton's 2004 survey per review-round4 contrary_reviews[Berweck] (partial)
- [X] T040 `redteam_response[10]`: cite blob addressing as MG-321 with the hash defined under MG-320; `redteam_response[8]`: drop "pending re-review" for Ryan per review-round4 engineering_citation_audit.minor[0] (partial)
- [X] T041 Append "red team RP-146: 0 of 218 screened" to C09-R4 `no_direct_search`, update the Ryan screening row, and append one search-log line (tag RP-073 review-round4) per review-round4 no_direct_search_review[C09-R4] and FR-005 (missing)

## Phase 11: Convergence

Source: independent round-5 re-review `docs/lab/paper/evidence/literature/review-round5-C09.json` after the round-4 fixes (commit 51f0ead5).

- [X] T042 Fix the Ryan 2014 `limitations` (two Delphi panels, 21 experts in all; 25 recruited as 12 and 13; no MIDI or notation formats, audio formats such as .mp3 and .wav were rated), `locator` (Table 3.5.1.1 on pp. 71-73) and `verification.locator` (25 recruited, 21 took part); re-read Sec 3.6 and the table first per review-round5 links[Ryan 2014] and wording_proposals[0-3] (contradicts)
- [X] T043 Fix the schema wording: `argument_note` "whose tables any SQLite reader can open but only the documented MidiGenesis schema explains"; `revised_text` and `note` "interpreting" instead of "reading" per review-round5 argument_notes[C09-R4] and wording_proposals[10,11] (contradicts)
- [X] T044 Replace the stale `redteam_response[0].action`, point `redteam_response[11]` to the C09 counterargument field and argument-nodes/C09.md, and add `answer_type` to all 13 C09-R4 items (0 b, 1 c, 2 c, 3 c, 4 c, 5 d, 6 d, 7 c, 8 b, 9 b, 10 c, 11 c; log item c); append a search-log line (tag RP-073 review-round5) per review-round5 redteam_response_audit (contradicts)
