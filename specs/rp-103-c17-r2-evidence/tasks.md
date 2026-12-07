# Tasks: Evidence C17-R2 (RP-103)

**Input**: Design documents from `specs/rp-103-c17-r2-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only. Start after the lead's "proceed" and after RP-102 has written `docs/lab/paper/evidence/literature/C17.json`
(single writer, order RP-102 → RP-105).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-103-c17-r2-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch in
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c17/`.

## Phase 1: Setup

- [X] T001 Back up `docs/lab/paper/evidence/literature/C17.json`, `lit/search-log-C17.jsonl`, `lit/screening-C17.csv` to `sk-c17/backup-rp103/` and record their sha256
- [X] T002 Re-read the current C17-R2 object in `docs/lab/paper/evidence/literature/C17.json` and list `links`, `contrary` and `dropped_links` work keys and titles in `sk-c17/rp103-existing.txt`

## Phase 2: Foundational

- [X] T003 Load the 5 entries of `docs/lab/paper/evidence/literature/candidates/scout-music/C17-R2.json` and `lit/candidates/scout-theory/C17-R2.json`; mark both Hooked 2013 entries (doi:10.5281/zenodo.1417599, openalex:W1500657326) as duplicates of dropped `ismir:2013-000101` and any other duplicate by title; write `exclude` rows ("previously dropped, revision 2 review; no new grounds") to `docs/lab/paper/evidence/literature/screening-C17.csv`
- [X] T004 Create `specs/rp-103-c17-r2-evidence/trace.md` with header `| target (work_key / field) | old | new | source |`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: Van Balen 2013, Agres 2016 and Kaneshiro 2017 in `links` (indirect, music domain, pending re-review) or dropped with a logged reason.
**Independent test**: quickstart steps 1-4, 6.

- [X] T005 [P] [US1] Verify identity of doi:10.5281/zenodo.1415623 (DataCite, OpenAlex W1500744329): title, 4 authors, 2013, ISMIR 2013; record in `sk-c17/rp103-verify.json`
- [X] T006 [P] [US1] Verify identity of hal:hal-01798672 (HAL record page, OpenAlex W2589014638): title, 4 authors, 2016, ICMPC14; record in `sk-c17/rp103-verify.json`
- [X] T007 [P] [US1] Verify identity of doi:10.3389/fpsyg.2017.00416 (Crossref; OpenAlex DOI lookup to obtain the OpenAlex ID): title, 4 authors, 2017, Frontiers in Psychology 8:416; record in `sk-c17/rp103-verify.json`
- [X] T008 [US1] Hash `docs/pdf/ismir2013-vanbalen-chorus-features.pdf`, `docs/pdf/agres2016-trance-repetition.pdf`, `docs/pdf/kaneshiro2017-fpsyg-shazam.pdf` (fallback `out/paper-cache`); compare with scout `cache_sha256`; note the duplicate copy `vanbalen2013-ismir-chorus.pdf`; re-fetch once on mismatch; record in `sk-c17/rp103-verify.json`
- [X] T009 [US1] Read each locator (Van Balen: Abstract, Sec 2.1-2.3, Sec 3 Table 1, Sec 4-5; Agres: Sec II.B-F, Fig. 2; Kaneshiro: Sec 2, Sec 3.3, Fig. 4); confirm or correct findings (<= 2 sentences, quotes < 15 words) in `sk-c17/rp103-verify.json`
- [X] T010 [US1] Merge each verified item into C17-R2 `links` in `docs/lab/paper/evidence/literature/C17.json`: all scout fields, `"directness": "indirect"`, `"revision": 3`, `"merged_from": "scout-music"` or `"scout-theory"`, `"music_domain": true`, `verification`, `"review_status": "awaiting re-review"`; add the resolved `openalex` ID to Kaneshiro et al.
- [X] T011 [US1] Append `include`/`exclude` rows for the 3 verified-or-dropped candidates to `docs/lab/paper/evidence/literature/screening-C17.csv` (`claim_reason` C17-R2) and trace rows for each merge in `specs/rp-103-c17-r2-evidence/trace.md`

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note keeps the Huron corrections, states Van Balen non-independence, concedes the non-monotonic preference.
**Independent test**: quickstart step 5.

- [X] T012 [US2] Rewrite C17-R2 `argument_note` in `docs/lab/paper/evidence/literature/C17.json` in at most 4 sentences per research D6 (merged items marked "(pending re-review)"); append a "Revision 3: ..." sentence to the reason `note`; trace both in `trace.md`

## Phase 5: Polish

- [X] T013 Log the identity lookups of T005-T007 in `docs/lab/paper/evidence/literature/search-log-C17.jsonl` with notes tag `RP-103 identity`
- [X] T014 Validate `docs/lab/paper/evidence/literature/C17.json` parses and run all quickstart checks in `specs/rp-103-c17-r2-evidence/quickstart.md`
- [X] T015 Record status "implemented, awaiting re-review", "counted 2 + merged pending M", any shortfall below 3, and flags for the lead (reviewer checklist `checklists/evidence.md` left open) in the converge section of `specs/rp-103-c17-r2-evidence/tasks.md`

## Dependencies

- Phase 1 → Phase 2 → US1 → US2 (note cites merged items) → Polish. RP-102 must finish its C17.json writes first.
- T005, T006, T007 in parallel; T008-T011 sequential.

## Parallel example

- T005, T006 and T007 (identity lookups) together.

## Implementation strategy

MVP = US1 (verified merges, Hooked skipped). Then US2 note, then polish. Stop and report on any identity or locator failure instead of guessing.

## Phase 6: Convergence

- [X] T016 Record the closing status in this file: "implemented, awaiting re-review", "counted 2 + merged pending 3", the counted-link shortfall below the 3-link target, the Van Balen non-independence and the open reviewer checklist per FR-001, FR-010 and SC-002 (missing)

## Status (2026-12-03)

- Implemented, awaiting re-review. C17-R2: counted 2 + merged pending 3 (Van Balen et al. 2013, Agres et al. 2016,
  Kaneshiro et al. 2017, all indirect). Counted links stay below the 3-link target until re-review; not padded.
- Hooked 2013 (both scout copies) skipped as the work dropped in revision 2 (`ismir:2013-000101`).
- Flags for the lead: Van Balen et al. 2013 is from the same Hooked! programme as the counted Van Balen et al. 2015
  (non-independent) and its model deliberately excludes repetition; Kaneshiro locator corrected to Fig. 5.
- Reviewer checklist `checklists/evidence.md` left open. No ledger, git or argument-map writes.

## Phase 7: Convergence

- [X] T017 Mark Van Balen et al. 2013 (doi:10.5281/zenodo.1415623) partial, not counted (context: choruses acoustically marked); fix the limitation (Billboard data, not Hooked!; same first author and programme), add 6462 of 7762 sections after outlier removal and the p.5-6 locator, per review-round3-C17.json (partial)
- [X] T018 Mark Agres et al. 2016 (hal:hal-01798672) partial, not counted; restate the finding with the significant chord-variety main effect (more unique chords in the second 8 bars, higher enjoyment, F = 4.24, p < 0.01), the full/none vs partial interaction, the post hoc in-corpus preference (t = 2.36) and HAL pagination pp.2-4, per review-round3-C17.json (partial)
- [X] T019 Mark Kaneshiro et al. 2017 (doi:10.3389/fpsyg.2017.00416) partial, not counted (exploratory, no inferential test, first chorus onset only, before any recurrence), per review-round3-C17.json (partial)
- [X] T020 Rewrite the C17-R2 `argument_note` to rest only on counted links (Dai 2020, Van Balen 2015), move Van Balen 2013 and Kaneshiro to context, state the Agres concession correctly and keep the closing sentence, per FR-006 and review-round3-C17.json argument_notes (contradicts)
- [X] T021 Record that Dai et al. 2020 (arxiv:2010.07518) stays `direct` in C17-R2 under the C17 rule (matched in C17-R3 by RP-104), per lead decision 1 (partial)
- [X] T022 Record the round-3 status (counted 2 / direct 1; three partial merges) in this file (missing)

## Status round 3 (2026-12-03)

- Review fixes applied. C17-R2 counted 2 / direct 1 (Dai 2020 direct, Van Balen 2015 indirect); Van Balen 2013,
  Agres 2016 and Kaneshiro 2017 partial, not counted; Huron partial. R2 stays below the 3-link target. Red-team answers
  pending lit/redteam-C17.json.

## Phase 8: Convergence

- [X] T023 Append a round-3 sentence to the C17-R2 reason `note` (three merges reviewed partial, not counted) per FR-010 and trace (partial)

## Phase 9: Convergence

- [X] T024 Verify and add a C17-R2 contrary list: Museformer App. C (excess repetition judged annoying, lower musicality), Holtzman et al. 2020 (greedy 73.66% repetition loops), Li et al. 2023 (repetition amplified more than tenfold), merged_from "redteam-RP-154", revision 3, per R2 missed_contrary/must_answer (missing)
- [X] T025 Record Duane 2016 (doi:10.1525/mp.2016.34.2.152) and Chmiel and Schubert 2017 (doi:10.1177/0305735617697507) as abstract-only leads, not counted and not contrary entries, per R2 missed_contrary (missing)
- [X] T026 Concede: rewrite C17-R2 `revised_text` (one pop corpus; recurrence a measurable target needing upper and lower bounds; no anchoring study), argument_note, wording_log, and `redteam_response` answering every audit item (one-corpus generalisation, Kaneshiro, original anchor text, directness), verdict and must_answer; keep 4 reasons with R2 narrowed and below target, per R2 verdict concede (contradicts)
- [X] T027 Fill `directness` and `music_domain` on every C17-R2 entry, per R2 directness_disputes (partial)

## Status red team RP-154 (2026-12-03)

- Every finding of lit/redteam-C17.json for this feature answered in `redteam_response`; red-team merges verified
  (identity, sha256, locator read) and marked awaiting re-review. Reviewer checklist left open.

## Phase 10: Convergence

- [X] T028 Append a red-team (RP-154) sentence to the C17-R2 reason `note` per the note-correction requirement and trace (partial)

## Phase 11: Convergence

- [X] T029 Reword C17-R2 `revised_text`: replace "more repetition is not better (listeners penalise excess repetition, and generators already over-repeat)" with "more repetition is not shown to be better (partial repetition liked least in one study; one report of over-repetition judged annoying; text generators loop under greedy or beam decoding)", and state the upper bound as a design caution; keep R2 at 2 counted links (no padding); wording_log entry, per review-round4-C17.json claim_wording r2_revised_text and reasons C17-R2 (contradicts)
- [X] T030 Rewrite the C17-R2 argument_note per the review's proposed text (Agres partial repetition liked least; Museformer authors' anecdote, scores show no penalty; text generators under greedy decoding; upper bound a design caution, not a measured result), drop "(pending re-review)", per review-round4-C17.json argument_notes C17-R2 and FR-006 (contradicts)
- [X] T031 Fix the Museformer R2 contrary: locator App. C pp.18-19; bearing = authors' anecdote that scorers sometimes found an over-repetitive model annoying; measured scores show no penalty (Transformer-XL musicality 6.10 vs 6.00/6.06, structure 6.26 second-best), per review-round4-C17.json Museformer C17-R2 (partial)
- [X] T032 Fix Holtzman 2020: add pure sampling 0.22% and stochastic beam 0.32%; bearing "repetition loops under greedy or beam decoding", per review-round4-C17.json Holtzman (partial)
- [X] T033 Fix Li 2023: Fig. 2 uses greedy search; authors say degeneration is rare in instruction-tuned LLMs; the music over-repetition expectation is our extrapolation with no music experiment; locator PDF p.4, per review-round4-C17.json Li 2023 (partial)
- [X] T034 Update review_status of the three R2 contrary entries, the R2 `note` (round-4 sentence) and the R2 redteam_response must_answer item (upper bound as design caution), per FR-010 and review-round4-C17.json redteam_answers (b) (partial)

## Phase 12: Convergence

- [X] T035 Add `answer_type` (a rebuttal / b narrower scope / c concession / d drop or replace) to every C17-R2 `redteam_response` item, per the redteam_response answer-code contract (missing)

## Status review round 4 (2026-12-03)

- review-round4-C17.json applied to C17-R2: three contrary entries narrowed (anecdote; greedy/beam decoding; music
  extrapolation); revised_text and argument_note reworded with the upper bound as a design caution; answer codes added.
  Counts unchanged: 2 counted / 1 direct (honest, not padded).

## Phase 13: Convergence

- [X] T036 Add source_url to the C17-R2 contrary entries Museformer (arxiv:2210.10349), Holtzman (arxiv:1904.09751) and Li (doi:10.52202/075280-3187), and append a round-5 sentence to the R2 note (argument_note follows; counts 2 / 1 unchanged), per review-round5-C17.json provenance contrary_hygiene (partial)

## Phase 14: Convergence

- [X] T037 Append a Round 6 sentence to the C17-R2 note (argument_note follows, unchanged; counts 2 / 1), per review-round6-C17.json fixes_needed 5 and reasons C17-R2 (partial)
