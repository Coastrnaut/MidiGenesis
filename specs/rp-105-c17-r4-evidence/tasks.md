# Tasks: Evidence C17-R4 (RP-105)

**Input**: Design documents from `specs/rp-105-c17-r4-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only. Start after the lead's "proceed" and after RP-104 has written `docs/lab/paper/evidence/literature/C17.json`
(single writer, order RP-102 → RP-105).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-105-c17-r4-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch in
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c17/`.

## Phase 1: Setup

- [X] T001 Back up `docs/lab/paper/evidence/literature/C17.json`, `lit/search-log-C17.jsonl`, `lit/screening-C17.csv` to `sk-c17/backup-rp105/` and record their sha256
- [X] T002 Re-read the current C17-R4 object in `docs/lab/paper/evidence/literature/C17.json` and list `links` and `contrary` work keys in `sk-c17/rp105-existing.txt`

## Phase 2: Foundational

- [X] T003 Load `docs/lab/paper/evidence/literature/candidates/scout-music/C17-R4.json` (doi:10.1007/978-3-031-03789-4_22, arXiv 2202.05528); skip if already present in C17-R4 (any key) and log the skip in `docs/lab/paper/evidence/literature/screening-C17.csv`
- [X] T004 Create `specs/rp-105-c17-r4-evidence/trace.md` with header `| target (work_key / field) | old | new | source |`

## Phase 3: User Story 1 - Scout candidate verified and merged (P1)

**Goal**: MusIAC in `links` (indirect, music domain, pending re-review) or dropped with a logged reason.
**Independent test**: quickstart steps 1-3, 6.

- [X] T005 [US1] Verify identity via Crossref (LNCS chapter title, 5 authors, 2022, EvoMUSART 2022) and OpenAlex W4225570023 / arXiv 2202.05528 (bearer header, never printed); record in `sk-c17/rp105-verify.json`
- [X] T006 [US1] Hash `docs/pdf/arxiv-2202.05528.pdf` (fallback `out/paper-cache`); compare with scout `cache_sha256`; re-fetch once on mismatch (arXiv >= 3 s, 60 s on 429); record in `sk-c17/rp105-verify.json`
- [X] T007 [US1] Read Sec 3.1, Sec 5.2 with Figs 6-7, Sec 6; confirm or correct the finding (<= 2 sentences, quotes < 15 words) in `sk-c17/rp105-verify.json`
- [X] T008 [US1] Merge MusIAC into C17-R4 `links` in `docs/lab/paper/evidence/literature/C17.json`: all scout fields, `"directness": "indirect"`, `limitations` noting the arXiv copy read and the LNCS version of record and the Herremans-group dependence, `"revision": 3`, `"merged_from": "scout-music"`, `"music_domain": true`, `verification`, `"review_status": "awaiting re-review"` (only if T005-T007 passed)
- [X] T009 [US1] Append the decision row to `docs/lab/paper/evidence/literature/screening-C17.csv` (`claim_reason` C17-R4) and a trace row for the merge in `specs/rp-105-c17-r4-evidence/trace.md`

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note keeps the round-2 numbers, names the group dependence, concedes entanglement and the tonal-tension-only scope.
**Independent test**: quickstart steps 4-5.

- [X] T010 [US2] Rewrite C17-R4 `argument_note` in `docs/lab/paper/evidence/literature/C17.json` in at most 4 sentences per research D4 (MusIAC marked "(pending re-review)"; numbers 0.88, 0.62, 0.85 at 8 bars, 0.62 at 16 bars unchanged)
- [X] T011 [US2] Append the "Revision 3: ..." sentence of research D5 to the C17-R4 `note` in `docs/lab/paper/evidence/literature/C17.json`; trace rows for the note and argument note in `trace.md`

## Phase 5: Polish

- [X] T012 Log the identity lookups of T005 in `docs/lab/paper/evidence/literature/search-log-C17.jsonl` with notes tag `RP-105 identity`
- [X] T013 Validate `docs/lab/paper/evidence/literature/C17.json` parses and run all quickstart checks in `specs/rp-105-c17-r4-evidence/quickstart.md`
- [X] T014 Record status "implemented, awaiting re-review", "counted 3 + merged pending M", the C01-R4 reuse of MusIAC, the stale RP-105 ledger baseline (2/1 vs matrix 3/2) and the open reviewer checklist in the converge section of `specs/rp-105-c17-r4-evidence/tasks.md`

## Dependencies

- Phase 1 → Phase 2 → US1 → US2 → Polish. RP-104 must finish its C17.json writes first.
- All tasks sequential (one candidate, one file).

## Parallel example

- T012 (search-log append) may run alongside T010 (different files).

## Implementation strategy

MVP = US1 (verified merge). Then US2 note, then polish. Stop and report on any identity or locator failure instead of guessing.

## Phase 6: Convergence

- [X] T015 Record the closing status in this file: "implemented, awaiting re-review", "counted 3 + merged pending 1", the C01-R4 reuse and directness difference, the RP-105 ledger baseline (2/1 vs matrix 3/2, lead fixes) and the open reviewer checklist per FR-009 and SC-002 (missing)

## Status (2026-12-03)

- Implemented, awaiting re-review. C17-R4: counted 3 + merged pending 1 (MusIAC, indirect). Counted direct links are 2
  (MorpheuS, Ebrahimzadeh et al.), so no `no_direct_search` is needed.
- MusIAC is also cited under C01-R4, where it is labelled direct for a different reason; the reuse is disclosed in the
  argument note and the item's `limitations`. Its tension control rests on one worked example (Fig. 7), not a measured
  adherence test.
- The stale reason note ("Only 2 support links") is superseded by an appended Revision 3 sentence.
- Ledger baseline for RP-105 (2/1) is stale against the matrix (3/2); the lead fixes it.
- Reviewer checklist `checklists/evidence.md` left open. No ledger, git or argument-map writes.

## Phase 7: Convergence

- [X] T016 Set MusIAC (doi:10.1007/978-3-031-03789-4_22) `directness` to `direct` (consistent with C01-R4) with verdict partial, not counted (design plus one example; tension adherence never measured; "separate from density" is design), and narrow its entailment, per lead decision 1 and review-round3-C17.json (contradicts)
- [X] T017 Set Guo et al. 2020 (arxiv:2010.06230) `directness` to `direct` with `lead_fix` "directness per C17 rule (round-3 review)" per lead decision 1 (contradicts)
- [X] T018 Rewrite the C17-R4 `argument_note` so MusIAC is "exposes tension as a separate per-bar token (design), shown in one example", not counted and not evidence that tension can steer a generator, per FR-005 and review-round3-C17.json argument_notes (partial)
- [X] T019 Append a round-3 sentence to the C17-R4 reason `note` (counted 3 / direct 3 under the C17 rule; MusIAC partial) and record status in this file per FR-006 and FR-009 (partial)

## Status round 3 (2026-12-03)

- Review fixes applied. C17-R4 counted 3 / direct 3 under the C17 rule (MorpheuS, Guo 2020, Ebrahimzadeh); MusIAC
  direct, partial, not counted. Two of three counted links from the Herremans group. Ledger baseline for RP-105 and
  its title (superseded R4 text) stale (lead). Red-team answers pending.

## Phase 8: Convergence

- [X] T020 Verify and add TenseMusic (doi:10.31234/osf.io/xck3w; loudness highest weight, tonal tension medium, 3-20 s windows) and MuseMorphose (doi:10.1109/taslp.2023.3270726; attributes correlate about .3, independence architecture-dependent) as C17-R4 contrary entries, merged_from "redteam-RP-154", per R4 missed_contrary/must_answer (missing)
- [X] T021 Add to Guo et al. 2020 that the cloud-diameter control changed melody rhythm and that generated tension profiles worked worse than templates (Verstraelen 2019, reported second-hand), per R4 cherry_picking (partial)
- [X] T022 Narrow C17-R4 `revised_text` to score-level separability only (tension correlation 0.50 at 8 bars, 0.42 at 16; perceived tension and energy driven by loudness and time windows), rewrite argument_note, wording_log, `redteam_response` for every audit item incl. the MusIAC/MorpheuS design-property directness dispute, verdict and must_answer (contradicts)
- [X] T023 Fill `directness` and `music_domain` on every C17-R4 entry (partial)

## Status red team RP-154 (2026-12-03)

- Every finding of lit/redteam-C17.json for this feature answered in `redteam_response`; red-team merges verified
  (identity, sha256, locator read) and marked awaiting re-review. Reviewer checklist left open.

## Phase 9: Convergence

- [X] T024 Append a red-team (RP-154) sentence to the C17-R4 reason `note` per the note-correction requirement and trace (partial)

## Phase 10: Convergence

- [X] T025 Reword C17-R4 `revised_text`: "depend largely on loudness, density and tempo" -> "depend largely on loudness (one audio model; tonal tension had a small weight)", keep "duration" as a separate field; wording_log entry, per review-round4-C17.json claim_wording r4_revised_text (contradicts)
- [X] T026 Rewrite the C17-R4 argument_note: MuseMorphose "needed a suitable training objective (the unconstrained variant lost control)"; Verstraelen result marked second-hand; TenseMusic supports "loudness dominates" only; drop "(pending re-review)"; mention combined-control interaction (Guo and Herremans 2025, pending re-review), per review-round4-C17.json argument_notes C17-R4 and FR-005 (contradicts)
- [X] T027 Fix the TenseMusic contrary: version "preprint"; tonal tension's predictive power small; tempo small and onset frequency small negative weights; tonal tension estimated from automatic transcription; bearing "loudness (with roughness and pitch height)", per review-round4-C17.json TenseMusic (partial)
- [X] T028 Fix the MuseMorphose contrary: bearing "learned per-bar controls can be nearly independent with a suitable training objective, against a natural correlation of about .3"; VAE-objective and pre-attention variants also low leakage, unconstrained AE leaked; rhythm and polyphony only, learned realisers; mark mixed rather than contrary, per review-round4-C17.json MuseMorphose (partial)
- [X] T029 Add to Guo 2020 that changing cloud diameter tends to change tensile strain (the two tension measures are not independent) and that the Verstraelen result is second-hand, per review-round4-C17.json arxiv:2010.06230 notes (partial)
- [X] T030 Add Guo and Herremans 2025 (read in RP-104, CC BY, sha256 c15959e6...) as a C17-R4 mixed contrary entry: combining all controls lowered controllability for both encodings; bar tension controllable; merged_from round-4 lead, awaiting re-review, per review-round4-C17.json leads_review (missing)
- [X] T031 Update review_status of the R4 contrary entries, append a round-4 sentence to the R4 `note`, and add `answer_type` to every C17-R4 `redteam_response` item, per FR-006, FR-009 and the answer-code contract (partial)

## Status review round 4 (2026-12-03)

- review-round4-C17.json applied to C17-R4: revised_text "loudness" only; TenseMusic preprint and narrowed; MuseMorphose
  mixed (training objective); Guo 2020 counterevidence extended; Guo and Herremans 2025 added as mixed contrary awaiting
  re-review; answer codes added. Counts: 3 counted / 3 direct.

## Phase 11: Convergence

- [X] T032 Fix the Guo and Herremans (2025) R4 mixed contrary: locator Sec V-B (pp.54881-54882) and Tables 3-4 (p.54883); bearing adds the balancing half (consistent bar-level texture targets improved track-level control; occupation and polyphony errors uncorrelated, r about 0.07 and -0.005); review_status reviewed (mixed, accurate), per review-round5-C17.json contrary_reviews Guo and Herremans (partial)
- [X] T033 Drop ", pending re-review" from the C17-R4 argument_note and add the balancing half for Guo and Herremans 2025; replace "(awaiting re-review)" after Guo and Herremans in the R4 note, per review-round5-C17.json argument_notes C17-R4 (partial)
- [X] T034 Add source_url to the TenseMusic, MuseMorphose and Ebrahimzadeh contrary entries and copy the Ebrahimzadeh link's cache_sha256 and cache_file to its contrary copy; append a round-5 sentence to the R4 note (counts 3 / 3 unchanged), per review-round5-C17.json provenance contrary_hygiene (partial)

## Phase 12: Convergence

- [X] T035 Replace the C17-R4 argument_note code-alignment sentence with the review wording: TENSION stored and measured (tension.curve_correlation), read by no engine, reported lossy by the compose-request projection (src/mgl/compiler.cpp:693); drop the stale "(MG-637, merged, not yet gated)" and move the CADENCE fact to C17-R3; join it to the previous sentence so the note keeps at most 5 sentences as before, per review-round6-C17.json fixes_needed 1-3 and wording_proposals C17-R4 (contradicts)
- [X] T036 Guo and Herremans (2025) R4 contrary: locator "Tables 5-8 (p.54884)"; "set consistent with" -> "set similar to" (the paper's word) in finding, bearing and entailment, and "consistent bar-level texture targets" -> "bar-level texture targets similar to the track-level texture" in the R4 argument_note, per review-round6-C17.json fixes_needed 4 and contrary_reviews (partial)
- [X] T037 Append a Round 6 sentence to the C17-R4 note (counts 3 / 3 unchanged), record a `review_response` list with answer_type and wording_log entries with previous wording, per review-round6-C17.json fixes_needed 5 (partial)
