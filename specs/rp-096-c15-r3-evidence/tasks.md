# Tasks: Evidence C15-R3 (RP-096)

**Input**: specs/rp-096-c15-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C15.json; RP-094/095/097 write the same files).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Use scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c15/ for extracted text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 Re-read lit/C15.json after "proceed" and save C15-R3's revised_text, links, contrary keys and argument_note as a pre-merge snapshot in the scratch dir; confirm 3 counted / 3 direct against claim-evidence-matrix.csv

## Phase 3: User Story 1 - The scout candidates are verified and merged or dropped (P1)
Goal: Richards 2016 and van Balen 2013 merged into C15-R3.links as indirect, or dropped with logged reasons.
Independent test: quickstart.md steps 1-2.
- [X] T003 [P] [US1] Resolve identity of doi:10.30535/mto.22.1.3 via Crossref and of doi:10.5281/zenodo.1415623 via DataCite (https://api.datacite.org/dois/10.5281/zenodo.1415623) or OpenAlex by DOI (bearer header from openalex_key, never printed); compare with lit/candidates/scout-theory/C15-R3.json; registry values win; log each call to lit/search-log-C15.jsonl with notes starting "RP-096"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/richards2016-mto-film-themes.pdf (expect df73e3631830e1559274ee793f53faac76f7b6f8ad359afecdc9f1c8afb821bd) and docs/pdf/vanbalen2013-ismir-chorus.pdf (expect 84df6a7484d6b06984e2d9d79d57ed595ba530e3277e5991d8e551a315360dcd)
- [X] T005 [P] [US1] Extract text to the scratch dir and read Richards paras [7]-[8] and [60]-[61], Examples 37-38; van Balen Sec 2.3, Sec 3, Table 1, Sec 4-5 (check 7,762 sections, F = 0.52 vs 0.36); correct paraphrases if needed (quotes < 15 words)
- [X] T006 [US1] Duplicate check: work_key and DOI of each candidate against all C15-R3 links and contrary items in lit/C15.json (the C15-R2 Richards entry is separate)
- [X] T007 [US1] For each candidate passing T003-T006, append to C15-R3.links in lit/C15.json keeping every candidate field, setting "revision": 3, "merged_from": "scout-theory", "music_domain": true, "directness": "indirect", "verified" {identity, hash_match, locator_read, date}; van Balen limitations must state audio-only and correlational
- [X] T008 [US1] For any candidate failing a check, do not merge; record the reason for the T011 screening row (decision=exclude)

## Phase 4: User Story 2 - The argument note follows the reviewer caveat (P1)
Goal: C15-R3.argument_note, at most 4 sentences, "one unconstrained generator", structure-token concession kept.
Independent test: quickstart.md step 3.
- [X] T009 [US2] Re-check C15-R3.argument_note in lit/C15.json: keep entailment from Dai, MeloForm and the Jazz Transformer study ("one unconstrained generator fell short") and the concession that structure tokens did not raise long-range repetition; add merged items only as "(pending re-review)" if within 4 sentences
- [X] T010 [US2] Narrow C15-R3.revised_text in lit/C15.json (lead decision 2026-12-03) so it names the generator family the round-2 review found (the Jazz Transformer study) instead of "unconstrained generators tend to lack"; append to C15-R3.wording_log "2026-12-03 RP-096 (lead decision): narrowed to the studied generator family per round-2 review"

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 4.
- [X] T011 [US3] Append one screening row per candidate to lit/screening-C15.csv (stage=full_text, decision include|exclude, reason, claim_reason=C15-R3)
- [X] T012 [US3] Confirm every T003 registry call has a search-log line tagged RP-096 in lit/search-log-C15.jsonl

## Phase 6: Polish
- [X] T013 Run quickstart.md steps 1-6 and fix any failure in the three lit files only
- [X] T014 Validate lit/C15.json parses and C15-R3 still has 3 counted links and 3 direct (unchanged); status for the lead: "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003..T005 (parallel) → T006 → T007/T008 → T009 → T010 → T011 → T012 → T013 → T014.
US2 depends on US1's merge decisions; US3 records US1's calls.

## Parallel opportunities
- T003 [registry], T004 [hash], T005 [read] can run together.
- Across features: RP-094..RP-097 serialize their writes to the three lit files.

## Implementation strategy
MVP = US1 (merge decisions). Then US2 note and open item, US3 logs, polish. Writes limited to lit/C15.json,
lit/search-log-C15.jsonl, lit/screening-C15.csv; no git writes; `.specify/feature.json` untouched.

## Phase 7: Convergence
- [X] T015 Replace C15-R3.revised_text in lit/C15.json with the review's proposed wording (scope to the unconstrained generator measured among the links counted here; MeloForm: meeting a repetition target did not by itself improve listening scores), add a wording_log entry, and record in the note that Dai et al. 2022 (arXiv 2209.00182, counted under C17-R1/C02-R3) also reports repetition shortfalls of deep generators so no claim of a single study is made, per FR-012 and claim_wording.r3_narrowing (contradicts)
- [X] T016 Mark van Balen et al. 2013 (doi:10.5281/zenodo.1415623) partial, not counted: features measured independently of repetition (Sec 5); reword finding so "below repetition-based detectors" is the authors' unquantified assertion; correct entailment to section-function context per FR-011 (contradicts)
- [X] T017 Fix Richards' R3 finding to "among the grammatical themes (74% of 482)", correct the motto-theme counterevidence, add the by-ear/boundary-case caveat and record review_status (supports, indirect, counted) per FR-009 (partial)
- [X] T018 Rewrite C15-R3.argument_note: counted Dai 2020, Jazz Transformer, MeloForm (direct) and Richards (indirect); van Balen context only; concede MeloForm's POP909_lm result (100% phrase-label control with poorer listening scores) so hitting a repetition target is not merit; drop "pending"; validate JSON per FR-006/FR-013 (partial)

## Phase 8: Convergence
- [X] T019 Verify and merge as C15-R3 contrary (merged_from "redteam-RP-152", revision 3, awaiting re-review): Yin et al. 2023 (doi:10.1007/s10994-023-06309-w, Sec 6 hypothesis #2, 30 s parity), Music Transformer (arxiv:1809.04281, Sec 4 Fig. 4) and Li et al. 2023 (doi:10.52202/075280-3187, Sec 1/3, text, indirect) per RP-152 missed_contrary and must_answer (missing)
- [X] T020 Replace C15-R3.revised_text with the red team's concede wording adapted (shortfall is generator-specific; some learned generators match imposed structure on short-span ratings; repetition measures must separate formal repetition from loops; MeloForm kept) with status "conceded/narrowed" and a wording_log entry per RP-152 verdict concede (contradicts)
- [X] T021 Verify and add as C15-R3 links awaiting re-review: Chen et al. 2019 (doi:10.1109/mmrp.2019.00022, abstract, partial: likelihood measures) and Popescu et al. 2021 (doi:10.1038/s41598-021-82629-y, indirect perception of boundary hierarchy) per RP-152 evidence (missing)
- [X] T022 Add redteam_response for every R3 audit item (selective parity citation, directness agreed, base rate, overstated none), rewrite argument_note, add screening rows per RP-152 audit (partial)

## Phase 9: Convergence
- [X] T023 Record a directness_note on Chen et al. 2019 explaining "direct" under the round-3 C15 rule (measured on symbolic music generation; lead decision superseding FR-011's scout-merge default), verdict still proposed partial per FR-011 (contradicts)

## Phase 10: Convergence
- [X] T024 Correct Chen et al. 2019 (doi:10.1109/mmrp.2019.00022) in C15-R3.links: the "explicit structure" is an architecture (dilated temporal CNN, WaveNet), not a form plan; measures are a listener survey (n = 106, Table I, ANOVA and t-tests: bidirectional chord-conditioned LSTM best, then WaveNet, then unidirectional LSTM) plus VMO pattern plots (Fig. 10: WaveNet without obvious repetition, chord-conditioned LSTM more); replace the wrong limitation, finding, entailment and verdict_proposed; review_status partial, not counted (rejected as link) per FR-011 and review-round4-C15 links (contradicts)
- [X] T025 Rewrite the C15-R3.argument_note Chen sentence ("a dilated-convolution architecture, structure encoded in the network, not a plan, lacked phrase repetition in example plots, while chord-conditioned LSTMs showed more"), add Yin's string-quartet scope and that MusicVAE and CoRe did fall short, correct the Music Transformer clause (prime supplies the motif), name Chen and Popescu as partial, not counted, per FR-006 and review-round4 argument_notes (contradicts)
- [X] T026 Apply the Music Transformer correction to the C15-R3 contrary entry (arxiv:1809.04281): more musical, significant only vs the baseline Transformer, 10-15 s excerpts, Sec 4.2.3/App. B, prime supplies the motif; the bearing does not show matched repetition structure in measured terms, per review-round4 contrary_reviews (contradicts)
- [X] T027 Set C15-R3.status to the schema value "narrowed" (keep "conceded" in the note) and update the claim-level redteam_response.per_reason entry for C15-R3 per review-round4 argument_notes (contradicts)
- [X] T028 Add to the Yin et al. contrary entry: in the same outcome MaMa beat MusicVAE (BF 100.58) and CoRe (BF 134.16); 56% of Music Transformer excerpts were discarded for copying before the 25 rated were kept (pp. 1813-1814, note 23); string-quartet style for this outcome; record review_status for Yin, Li (text analogy only) and Popescu (partial, not counted; source_url to the PDF link) per review-round4 (partial)
- [X] T029 Update C15-R3.note, append a wording_log entry, add a redteam_response item for the round-4 corrections, validate JSON and report 4 counted / 3 direct per FR-009 (missing)

## Phase 11: Convergence
- [X] T030 Give every C15-R3 redteam_response item an answer_type and refresh stale "awaiting re-review" actions, per review-round5-C15 answer_type_coverage (missing)
- [X] T031 Fix the Yin et al. locator: outcome #2 with the Bayes factors is Sec 6.2.1, journal p. 1805 (not pp. 1806-1807); add note 23's fairness argument (both deep models claim long-term structure), per review-round5 contrary_reviews (partial)
- [X] T032 Add "Sec III-B and IV-D, Table I (survey, n = 106)" to the Chen et al. 2019 locator, and make the Popescu et al. 2021 locator agree with its verified.locator_read (abstract), per review-round5 links (partial)
- [X] T033 Scope the Yin clause in C15-R3.revised_text "(30 s string-quartet excerpts)"; add a round-5 redteam_response item, note and wording_log entry; validate JSON, per review-round5 argument_notes R3 (partial)

## Phase 12: Round-6 review (review-round6-C15)

**Goal**: the Chen et al. 2019 locator names the survey sections correctly. **Independent test**: `lit/C15.json` contains no "Sec III-B" in a live locator; arxiv-1811.08380.pdf section headings read with pdftotext -layout.

- [X] T034 Re-read arxiv-1811.08380.pdf section headings and change the Chen et al. 2019 locator "Sec III-B and IV-D, Table I" to "Sec IV-B to IV-D, Table I" (III-B is Data Representation), per review-round6-C15 fix 3 (contradicts)
- [X] T035 Correct the same wrong section in the C15-R3 round-5 redteam_response item ("Chen locator adds Sec III-B/IV-D") and the round-4 item ("Chen re-read (Sec III-B, ...)"), per review-round6-C15 stale_text (partial)
- [X] T036 Add a round-6 C15-R3 redteam_response item (answer_type c) and a wording_log entry with the previous wording; validate JSON and confirm 4 counted / 3 direct with integrate.py on a scratch copy (missing)
