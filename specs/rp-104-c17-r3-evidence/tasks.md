# Tasks: Evidence C17-R3 (RP-104)

**Input**: Design documents from `specs/rp-104-c17-r3-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only. Start after the lead's "proceed" and after RP-103 has written `docs/lab/paper/evidence/literature/C17.json`
(single writer, order RP-102 → RP-105).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-104-c17-r3-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch in
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c17/`.

## Phase 1: Setup

- [X] T001 Back up `docs/lab/paper/evidence/literature/C17.json`, `lit/search-log-C17.jsonl`, `lit/screening-C17.csv` to `sk-c17/backup-rp104/` and record their sha256
- [X] T002 Re-read the current C17-R3 object in `docs/lab/paper/evidence/literature/C17.json` and list `links`, `contrary` and `dropped_links` work keys and directness in `sk-c17/rp104-existing.txt`

## Phase 2: Foundational

- [X] T003 Load the 7 entries of `docs/lab/paper/evidence/literature/candidates/scout-hci/C17-R3.json` (links) and `lit/candidates/scout-music/C17-R3.json`; skip any already present (any key, preprint/published twin) and log the skip in `docs/lab/paper/evidence/literature/screening-C17.csv`
- [X] T004 Create `specs/rp-104-c17-r3-evidence/trace.md` with header `| target (work_key / field) | old | new | source |`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: verified supports in `links` with directness per research D2, de Clercq in `contrary`, each with `revision: 3`, `merged_from`, `music_domain`; failures dropped and logged.
**Independent test**: quickstart steps 1, 3, 4, 6.

- [X] T005 [P] [US1] Verify identity of arxiv:2210.02829 (OpenAlex W4303647705; look for a published ISMIR 2022 version) and arxiv:2010.05388 (OpenAlex W4287643030; ISMIR 2020) via OpenAlex; record in `sk-c17/rp104-verify.json`
- [X] T006 [P] [US1] Verify identity of doi:10.30535/mto.17.1.8, doi:10.30535/mto.28.3.8, doi:10.30535/mto.23.3.4 via Crossref and OpenAlex; record in `sk-c17/rp104-verify.json`
- [X] T007 [P] [US1] Resolve doi:10.5281/zenodo.5625667 and doi:10.5281/zenodo.5574609 (C01-R1 key) in DataCite, plus OpenAlex W3196954682 and arXiv 2109.00663; decide the key per research D4; record in `sk-c17/rp104-verify.json`
- [X] T008 [P] [US1] Verify identity of arxiv:2209.00291 (OpenAlex W4294530677); record in `sk-c17/rp104-verify.json`
- [X] T009 [US1] Hash the 7 cached PDFs in `docs/pdf/` (`arxiv-2210.02829.pdf`, `arxiv-2010.05388.pdf`, `mto-temperley2011-cadential-iv.pdf`, `arxiv-2109.00663.pdf`, `mto-nobile2022-teleology.pdf`, `arxiv-2209.00291.pdf`, `mto-declercq2017-ambiguity.pdf`; fallback `out/paper-cache`); compare with scout `cache_sha256`; re-fetch once on mismatch (arXiv >= 3 s, 60 s on 429); record in `sk-c17/rp104-verify.json`
- [X] T010 [US1] Read each locator (Tan: Sec 5 Table 2, Sec 6 Table 3, Fig. 7; Huang: Sec 4.2, Sec 5.2; Temperley: paras 2.4, 2.8, 3.1-3.4; Dai 2021: Sec 4.2; Nobile: paras 0.1, 1.1-1.2, 3.12, note 8; Dahale: Abstract, Sec 1, Sec 4.4 Table 1; de Clercq: paras 1.2-1.5); confirm or correct findings (<= 2 sentences, quotes < 15 words); apply the AI Song Contest why-test (research D6); record in `sk-c17/rp104-verify.json`
- [X] T011 [US1] Merge each verified support into C17-R3 `links` in `docs/lab/paper/evidence/literature/C17.json`: all scout fields, `directness` per research D2 (Tan direct, Dai 2021 direct, Temperley/Nobile/Dahale/Huang indirect), `"revision": 3`, `"merged_from": "scout-hci"` or `"scout-music"`, `"music_domain": true`, `verification`, `"review_status": "awaiting re-review"`; limiting findings stay in each item's `counterevidence`
- [X] T012 [US1] Merge de Clercq 2017 into C17-R3 `contrary` with `bearing` (cited agreement figures; `limitations` says they are cited), `"revision": 3`, `"merged_from": "scout-music"`, `"music_domain": true`, `verification`, `"review_status": "awaiting re-review"`
- [X] T013 [US1] Append one row per decision (7) to `docs/lab/paper/evidence/literature/screening-C17.csv` (`claim_reason` C17-R3); add trace rows for each merge, the Temperley directness override and the Dai 2021 key decision in `specs/rp-104-c17-r3-evidence/trace.md`

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note concedes the null listener result and boundary ambiguity; Dannenberg-lab non-independence stated.
**Independent test**: quickstart step 5.

- [X] T014 [US2] Rewrite C17-R3 `argument_note` in `docs/lab/paper/evidence/literature/C17.json` in at most 4 sentences per research D8 (merged items marked "(pending re-review)"); append a "Revision 3: ..." sentence to the reason `note`; trace both in `trace.md`

## Phase 5: User Story 3 - Directness aligned (P2)

**Goal**: Chang et al. reads `indirect` (matrix).
**Independent test**: quickstart step 2.

- [X] T015 [US3] Set `directness` of arxiv:2108.05064 to `indirect` in C17-R3 of `docs/lab/paper/evidence/literature/C17.json`; trace row (source: `claim-evidence-matrix.csv`, independent-review-4)

## Phase 6: Polish

- [X] T016 Log the identity lookups of T005-T008 in `docs/lab/paper/evidence/literature/search-log-C17.jsonl` with notes tag `RP-104 identity`
- [X] T017 Validate `docs/lab/paper/evidence/literature/C17.json` parses and run all quickstart checks in `specs/rp-104-c17-r3-evidence/quickstart.md`
- [X] T018 Record status "implemented, awaiting re-review", "counted 3 + merged pending M", the Dai 2021 C01/C17 key note, the stale RP-104 ledger baseline (2/0 vs matrix 3/1) and the open reviewer checklist in the converge section of `specs/rp-104-c17-r3-evidence/tasks.md`

## Dependencies

- Phase 1 → Phase 2 → US1 → US2 (note cites merged items) → US3 (same file) → Polish. RP-103 must finish its C17.json writes first.
- T005-T008 in parallel; T009-T013 sequential.

## Parallel example

- T005, T006, T007 and T008 (identity lookups) together.

## Implementation strategy

MVP = US1 (verified merges). Then US2 note, US3 alignment, polish. Stop and report on any identity or locator failure instead of guessing.

## Phase 7: Convergence

- [X] T019 Record the closing status in this file: "implemented, awaiting re-review", "counted 3 + merged pending 6", the Dai 2021 key and alias, the AI Song Contest drop, the RP-104 ledger baseline (2/0 vs matrix 3/1, lead fixes) and the open reviewer checklist per FR-010 and SC-002 (missing)

## Status (2026-12-03)

- Implemented, awaiting re-review. C17-R3: counted 3 + merged pending 6 (links: Tan et al. 2022 direct, Dai et al.
  2021 direct, Temperley 2011, Nobile 2022, Dahale et al. 2022 indirect; contrary: de Clercq 2017).
- Dai et al. 2021 keyed `doi:10.5281/zenodo.5574609` as in C01/C02; scout key `doi:10.5281/zenodo.5625667` recorded as
  an alias (both Zenodo records are the same ISMIR 2021 paper).
- AI Song Contest (arXiv 2010.05388) not merged: its latent-space bridging is not two-sided seam generation and has no
  fit measurement; it may suit C17-R1 (lead decides).
- Chang et al. aligned to `indirect` (matrix). Ledger baseline for RP-104 (2/0) is stale against the matrix (3/1); the
  lead fixes it.
- OpenAlex daily budget ran out after the identity lookups; published-version checks used DataCite.
- Reviewer checklist `checklists/evidence.md` left open. No ledger, git or argument-map writes.

## Phase 8: Convergence

- [X] T020 Set `directness` to `direct` for Chang et al. (arxiv:2108.05064) and Dai et al. 2020 (arxiv:2010.07518) in C17-R3 with `lead_fix` "directness per C17 rule (round-3 review)" so Dai 2020 matches C17-R2, per lead decision 1 and FR-007 (contradicts)
- [X] T021 Correct Tan et al. 2022 (arxiv:2210.02829): fluency MOS 3.46 vs 2.96 and 2.60 (real 3.77), liking (Overall) 3.42 vs 2.97 and 2.64 (real 3.66); add AA'B/ABB' test construction, no significance test, 3 of 15 sets per rater, ground-truth labels; set venue/version to ISMIR 2022 with `published_doi` 10.5281/zenodo.7316792 and drop "published venue not verified", per review-round3-C17.json (partial)
- [X] T022 Correct Temperley 2011 context: figures are the author's own judgements (para 3.4), sectional cadence at the end of the verse-chorus unit's vocal line (usually but not always the chorus); add 1960s weighting, per review-round3-C17.json (partial)
- [X] T023 Record on Dai et al. 2021 that the work_key doi:10.5281/zenodo.5574609 is kept for de-duplication while the bibliography cites doi:10.5281/zenodo.5625667 (ISMIR proceedings community); add aggregate-rate, melodic (tonal) convention and major-mode limits, per lead decision 2 (partial)
- [X] T024 Mark Nobile 2022 as weak, analytical support (synthesised from prior scholarship, no own count), per review-round3-C17.json (partial)
- [X] T025 Mark Dahale et al. 2022 partial, not counted; rewrite the finding (novelty-located improvisation bars infilled from both sides; no section-seam test) and record the ISMIR 2022 version doi:10.5281/zenodo.7316646, per review-round3-C17.json (partial)
- [X] T026 Correct de Clercq 2017 contrary: 77% is Smith's (2014) median boundary F-measure (3-s window, 492 recordings, mixed genre), 67% label agreement de Clercq vs Temperley; bearing as a limit, not a refutation, per review-round3-C17.json (partial)
- [X] T027 Change C17-R3 `revised_text` to "checkable tonal and harmonic conventions" with a wording_log entry, and rewrite the `argument_note` (Tan fluency numbers, no test; Temperley chorus ends vs Nobile chorus arrivals; Dai 2021 melodic tonic; drop pending markers), per review-round3-C17.json claim_wording and argument_notes (contradicts)
- [X] T028 Record the round-3 status (counted 7 / direct 5 under the C17 rule; Dahale partial) in this file (missing)

## Status round 3 (2026-12-03)

- Review fixes applied. C17-R3 counted 7 / direct 5 under the C17 rule (Chang, Dai 2020, Pati, Tan, Dai 2021 direct;
  Temperley, Nobile indirect, Nobile weak/analytical); Dahale partial, not counted; de Clercq contrary corrected.
  Dai 2021 and Dai 2020 share lab and data. Ledger baseline for RP-104 stale (lead). Red-team answers pending.

## Phase 9: Convergence

- [X] T029 Append a round-3 sentence to the C17-R3 reason `note` (review outcome, Chang and Dai 2020 direct per C17 rule, Dahale partial) per FR-010 and trace (partial)

## Phase 10: Convergence

- [X] T030 Verify and add McFee et al. 2017 (doi:10.3389/fpsyg.2017.01337; considerable inter-annotator disagreement) as a C17-R3 contrary entry, merged_from "redteam-RP-154", and record Guo and Herremans 2025 (doi:10.1109/access.2025.3554648) as an unread lead, per R3 missed_contrary (missing)
- [X] T031 Narrow C17-R3 `revised_text` (phrase-scale two-sided generation; checks measure conformance to the stated convention, not transition quality; label 67%, boundary about 77% agreement; Pati null), state Dai 2020/Dai 2021 POP909 non-independence, rewrite argument_note, wording_log, `redteam_response` for every audit item, verdict and must_answer, per redteam-C17.json R3 (contradicts)
- [X] T032 Fill `directness` and `music_domain` on every C17-R3 entry, per R3 directness_disputes (partial)

## Status red team RP-154 (2026-12-03)

- Every finding of lit/redteam-C17.json for this feature answered in `redteam_response`; red-team merges verified
  (identity, sha256, locator read) and marked awaiting re-review. Reviewer checklist left open.

## Phase 11: Convergence

- [X] T033 Append a red-team (RP-154) sentence to the C17-R3 reason `note` per the note-correction requirement and trace (partial)

## Phase 12: Convergence

- [X] T034 Obtain the CC BY copy of Guo and Herremans 2025 (doi:10.1109/access.2025.3554648) lawfully, verify identity (Crossref, OpenAlex), cache with sha256, read it, record the exact title "An Exploration of Controllability in Symbolic Music Infilling", and add it to C17-R3 as a link or contrary according to what it shows; log searches and screening, per review-round4-C17.json leads_review (missing)
- [X] T035 Fix the McFee 2017 contrary: SALAMI mixes jazz, blues, classical, pop/rock and world music; SPAM's 50 tracks were sampled for algorithmic difficulty (45 particularly challenging), so disagreement is not a pop-song base rate; no single agreement percentage given; review_status, per review-round4-C17.json McFee (partial)
- [X] T036 Update the C17-R3 argument_note: SPAM sampled for difficult tracks, drop "(pending re-review)", mention Guo and Herremans 2025 if it bears, per review-round4-C17.json argument_notes C17-R3 (partial)
- [X] T037 Apply the C17 directness rule to Temperley 2011 consistently and record the reasoning in its notes (hand judgements of recordings vs measurement on symbolic music), per review-round4-C17.json Dai 2020 R3 note and the lead's request (partial)
- [X] T038 Append a round-4 sentence to the C17-R3 `note`, update the Guo lead redteam_response item, and add `answer_type` codes to every C17-R3 `redteam_response` item, per answer-code contract and FR status requirement (partial)

## Status review round 4 (2026-12-03)

- review-round4-C17.json applied to C17-R3: McFee corrected; Guo and Herremans 2025 read (CC BY publisher PDF) and added as
  a partial, not-counted link awaiting re-review; Temperley kept indirect with reasoning in `directness_note`; answer
  codes added. Counts: 7 counted / 5 direct.

## Phase 13: Convergence

- [X] T039 Mark Guo and Herremans (2025) "(pending re-review)" in the C17-R3 argument_note (newly merged, unreviewed), per FR-006 (partial)

## Phase 14: Convergence

- [X] T040 Fix the Guo and Herremans (2025) R3 link: limitations say the Herremans group is shared with Guo 2020 and MorpheuS in R4 while Ebrahimzadeh (Ebrahimzadeh, Bernardes, Stober) is independent; Tables 3-4 locator p.54883; review_status reviewed (partial, direct, not counted), per review-round5-C17.json links Guo and Herremans (contradicts)
- [X] T041 Drop "; pending re-review" from the C17-R3 argument_note and the "awaiting re-review" wording in the Guo leads status and redteam_response action, per review-round5-C17.json argument_notes C17-R3 and claim_wording stale_text (partial)
- [X] T042 Add Temperley note 5 (87% inter-analyst agreement with de Clercq) to the Temperley finding and locator and to the R3 argument_note ground-truth clause, per review-round5-C17.json argument_notes C17-R3 (partial)
- [X] T043 Add source_url to the McFee et al. 2017 contrary entry and append a round-5 sentence to the R3 note (counts 7 / 5 unchanged), per review-round5-C17.json provenance contrary_hygiene (partial)

## Phase 15: Convergence

- [X] T044 Add the MidiGenesis CADENCE code fact to the C17-R3 argument_note as a labelled code fact after the conformance point (CADENCE checked against the written chords, changes no notes; src/mgl/directives.cpp:258-266; mgl.harm.cadence_mismatch; MG-637 passed), joined to the last sentence so the note keeps 4 sentences (FR-006), per review-round6-C17.json fixes_needed 2 and wording_proposals C17-R3 (missing)
- [X] T045 Temperley 2011 finding: disagreements also concerned "whether the move to I was close enough" to the end of the vocal line (note 5), per review-round6-C17.json fixes_needed 6 (partial)
- [X] T046 Append a Round 6 sentence to the C17-R3 note (counts 7 / 5 unchanged), record a `review_response` list with answer_type and wording_log entries, per review-round6-C17.json fixes_needed 5 (partial)
