# Tasks: Evidence C15-R2 (RP-095)

**Input**: specs/rp-095-c15-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C15.json; RP-094/096/097 write the same files).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Use scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c15/ for extracted text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 Re-read lit/C15.json after "proceed" and save C15-R2's current links, contrary keys and argument_note as a pre-merge snapshot in the scratch dir; confirm 3 counted / 3 direct against claim-evidence-matrix.csv

## Phase 3: User Story 1 - The scout candidate is verified and merged or dropped (P1)
Goal: Richards 2016 merged into C15-R2.links as indirect, measurability only, or dropped with a logged reason.
Independent test: quickstart.md steps 1-2.
- [X] T003 [P] [US1] Resolve identity of doi:10.30535/mto.22.1.3 via Crossref (plain User-Agent `MidiGenesis-research/0.1`) and OpenAlex by DOI (bearer header from openalex_key, never printed); compare with lit/candidates/scout-theory/C15-R2.json; registry values win; log each call to lit/search-log-C15.jsonl with notes starting "RP-095"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/richards2016-mto-film-themes.pdf (expect df73e3631830e1559274ee793f53faac76f7b6f8ad359afecdc9f1c8afb821bd)
- [X] T005 [P] [US1] Extract its text to the scratch dir and read paras [58]-[62] and [69], Examples 36-38 (pp. 13-15 of 27); check the 482-theme and 74% figures and correct the paraphrase if needed (quotes < 15 words)
- [X] T006 [US1] Duplicate check: work_key and DOI against all C15-R2 links and contrary items in lit/C15.json (the C15-R3 entry of the same work is separate and not a duplicate)
- [X] T007 [US1] If T003-T006 pass, append to C15-R2.links in lit/C15.json keeping every candidate field, setting "revision": 3, "merged_from": "scout-theory", "music_domain": true, "directness": "indirect", entailment limited to "recurrence of a basic idea is a countable property of real themes", limitations stating it tests no conditioning or development operation, and "verified" {identity, hash_match, locator_read, date}
- [X] T008 [US1] If any check fails, do not merge; record the reason for the T010 screening row (decision=exclude)

## Phase 4: User Story 2 - The argument note stays sound (P1)
Goal: C15-R2.argument_note, at most 4 sentences, entailment from Theme Transformer, MeloForm, SIARCT-CFP.
Independent test: quickstart.md step 3.
- [X] T009 [US2] Re-check C15-R2.argument_note in lit/C15.json: keep entailment and concessions (recurrence, not development; inexact-pattern false positives); add Richards only as "(pending re-review)" for measurability if it fits in 4 sentences, else leave unchanged and note why in specs/rp-095-c15-r2-evidence/tasks.md

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 4.
- [X] T010 [US3] Append one screening row for doi:10.30535/mto.22.1.3 to lit/screening-C15.csv (stage=full_text, decision include|exclude, reason, claim_reason=C15-R2)
- [X] T011 [US3] Confirm every T003 registry call has a search-log line tagged RP-095 in lit/search-log-C15.jsonl

## Phase 6: Polish
- [X] T012 Run quickstart.md steps 1-6 and fix any failure in the three lit files only
- [X] T013 Validate lit/C15.json parses and C15-R2 still has 3 counted links and 3 direct (unchanged); status for the lead: "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003..T005 (parallel) → T006 → T007/T008 → T009 → T010 → T011 → T012 → T013.
US2 depends on US1's merge decision; US3 records US1's calls.

## Parallel opportunities
- T003 [registry], T004 [hash], T005 [read] can run together; T004/T005 results can be shared with RP-096 (same PDF), but each feature records its own verification.
- Across features: RP-094..RP-097 serialize their writes to the three lit files.

## Implementation strategy
MVP = US1 (merge decision). Then US2 note, US3 logs, polish. Writes limited to lit/C15.json,
lit/search-log-C15.jsonl, lit/screening-C15.csv; no git writes; `.specify/feature.json` untouched.

## Phase 7: Convergence
- [X] T014 Mark Richards 2016 (doi:10.30535/mto.22.1.3) in C15-R2.links of lit/C15.json as partial, context only, not counted (tests no conditioning or development operation) with review_status citing review-round3-C15 per FR-009/FR-011 (contradicts)
- [X] T015 Correct Richards' R2 counterevidence in lit/C15.json: post-1990 motto themes repeat a motive or ostinato throughout ([4]); they lack a responding second half, not restatement per FR-011 (contradicts)
- [X] T016 Add to Richards' R2 limitations the single-analyst categorical labels from soundtracks partly transcribed by ear (note 15) and the author's concession that others may label boundary cases differently ([58]) per FR-011 (partial)
- [X] T017 Rewrite C15-R2.argument_note: counted Theme Transformer, MeloForm, SIARCT-CFP; Richards named as context only (recurrence in human themes; tests no operation); motto themes sharpen the concession that recurrence alone is not development; drop "pending re-review"; wording_log entry; validate JSON per FR-006/FR-012 (partial)

## Phase 8: Convergence
- [X] T018 Verify and merge as C15-R2 contrary (merged_from "redteam-RP-152", revision 3, awaiting re-review): Wang, Kuo and Su 2025 (doi:10.5334/tismir.250, Table 4 and limitation statement) and Huang et al. Music Transformer (arxiv:1809.04281, Sec 4 Fig. 4) per RP-152 missed_contrary (missing)
- [X] T019 Narrow C15-R2.revised_text to the red team's wording adapted (recurrence of planned material verified against the known plan; recurrence is not development; automatic discovery of transformed occurrences error-prone, counts carry detection error) with a wording_log entry per RP-152 verdict narrow and overstated_links (partial)
- [X] T020 Answer must_answer from the repository: melody.motif_recurrence counts recurring transposition-invariant interval 4-grams (src/analysis/analysis.cpp), i.e. exact recurrence without the plan, not verification of planned-motif instances nor transformed-occurrence discovery; concede and state what R2 can claim (missing)
- [X] T021 Record SIARCT-CFP scope (exact discovery for half the pieces, false-positive warning; 2013) in its link, add redteam_response for every R2 audit item (incl. Tomasevic 2021 unread lead, Richards agreed, base rate), rewrite argument_note, add screening rows per RP-152 audit (partial)

## Phase 9: Convergence
- [X] T022 Restate the C15-R2 must_answer response and code sentence to include longform.theme_recurrence (src/analysis/analysis.cpp ~477-496, MG-615: share of sections containing notes tagged with the main recorded motif; tag presence, not realised intervals, so it confirms plan execution) using the reviewer's proposed_r2_code_sentence, after re-reading the code, per FR-012 and review-round4-C15 argument_notes (contradicts)
- [X] T023 Correct the Music Transformer contrary entry (arxiv:1809.04281) in C15-R2: listening test Sec 4.2.3 asked "more musical"; significant only over the baseline Transformer, not over the LSTM; 10-15 s excerpts; the prime supplies the motif (conditioning on material, no theme plan); fix locator, finding, bearing, limitations and review_status per FR-011 and review-round4 contrary_reviews (contradicts)
- [X] T024 Rewrite the C15-R2.argument_note code and Music Transformer sentences ("repeated and varied a primed motif without a theme plan; the prime supplies the motif"; theme_recurrence checks tag presence only) per FR-006 and review-round4 argument_notes (partial)
- [X] T025 Fix the Wang-Kuo-Su locator (Table 4 and text p. 364; metric limitation p. 365; major limitation p. 366), record review_status, update C15-R2.note, append a wording_log entry, validate JSON and report 3 counted / 3 direct per FR-009 (partial)

## Phase 10: Convergence
- [X] T026 Replace the C15-R2 argument_note code sentence and the must_answer response with review-round5-C15 proposed_r2_code_sentence after reading src/composer/album_metrics.cpp (MG-630) read-only: album-scope search of realised top-note lines for exact interval matches of each bible motif in prime, inversion, retrograde and retrograde-inversion forms at any transposition (album.motif_track_coverage, album.recurring_motifs, album.motif_spread.*); within a song only tag presence (longform.theme_recurrence); none detects varied or ornamented occurrences or reports a detection error, per review-round5 code_fact_checks (contradicts)
- [X] T027 Give every C15-R2 redteam_response item an answer_type and refresh stale "awaiting re-review" actions; add a round-5 item, update the note and append a wording_log entry, per review-round5 answer_type_coverage (missing)

## Phase 11: Round-6 review (review-round6-C15)

**Goal**: C15-R2 argument_note carries the current engineering status and no text slip. **Independent test**: `lit/C15.json` C15-R2 argument_note contains "(MG-630);" and "; within a song"; MG-630 state is pass on origin/main a3408665.

- [X] T028 Verify MG-630 state pass on origin/main:.autonomy/ledger.json (a3408665) and change the C15-R2 argument_note "(MG-630, merged, not yet gated)" to "(MG-630)", per review-round6-C15 fix 1 (stale)
- [X] T029 Change "; Within a song" to "; within a song" in the C15-R2 argument_note, per review-round6-C15 fix 2 (partial)
- [X] T030 Add a round-6 C15-R2 redteam_response item (answer_type c) and a wording_log entry with the previous wording; validate JSON and confirm 3 counted / 3 direct with integrate.py on a scratch copy (missing)
