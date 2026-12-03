# Tasks: Evidence C16-R4 (RP-101)

**Input**: specs/rp-101-c16-r4-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C16.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Every shell command sets `SPECIFY_FEATURE_DIRECTORY=specs/rp-101-c16-r4-evidence SPECIFY_FEATURE_NO_PERSIST=1`.

## Phase 1: Setup
- [X] T001 Use scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c16/ (create if missing)

## Phase 2: Foundational
- [X] T002 Re-read lit/C16.json after "proceed" and save C16-R4's links (3 counted, 1 direct), contrary keys and argument_note as the pre-merge snapshot in the scratch dir

## Phase 3: User Story 1 - Scout candidates verified and merged or dropped (P1)
Goal: Nelias, Srinivasamurthy and Polak verified and merged into C16-R4.links, or dropped with logged reasons.
Independent test: quickstart.md steps 1-3.
- [X] T003 [US1] Resolve identity via Crossref (plain User-Agent) for doi:10.1038/s42005-022-00995-z, doi:10.3389/fdigh.2017.00020 and doi:10.3758/s13423-016-1093-7 (OpenAlex where available, bearer header never printed); compare with lit/candidates/scout-theory/C16-R4.json; record Polak's online vs issue year; log each call to lit/search-log-C16.jsonl with notes starting "RP-101"
- [X] T004 [P] [US1] Recompute sha256: docs/pdf/nelias2022-commphys-swing.pdf vs `248a479c203ba602083960b54d5c97f8882463d27b1c5e03a51be3703fee9113`; docs/pdf/srinivasamurthy2017-fdigh-hindustani.pdf vs `b90624e143ae180a919ab7d8481b8cf3ff1fe2876ce935551d745565ff1bb15d`; docs/pdf/polak2016-pbr-malian.pdf vs `82f0042f1e322eb2fbacb3ced8ec043a8652bd94825d5ee2b0b2ae14a0b9c333` ; on mismatch re-fetch from the candidate's recorded open-access source_url (>= 3 s between fetches, 60 s on HTTP 429), re-hash and log both hashes, else drop (spec Edge Cases)
- [X] T005 [P] [US1] Extract text to the scratch dir; read Nelias Fig. 1-2 and p. 3 (tempo dependence), Srinivasamurthy Sec 3 p. 5 and Tables 4-5 p. 6 (151 excerpts, lay classes, 2.2-69.7 s), Polak Abstract and pp. 476-479 (15 performances); correct findings if needed (quotes < 15 words)
- [X] T006 [US1] Duplicate check of the three works against C16-R4 links and contrary in lit/C16.json (Nelias under C16-R3 does not block)
- [X] T007 [US1] If checks pass, append each to C16-R4.links keeping every candidate field, "revision": 3, "merged_from": "scout-theory", "music_domain": true, "verified" {identity, hash_match, locator_read, date}; directness per research.md R3 (Nelias direct; Srinivasamurthy and Polak indirect, scout label "direct" kept in a note); Nelias entailment states the within-style (tempo) limit (spec FR-012)
- [X] T008 [US1] For any failure, do not merge; record the reason (T010 row decision=exclude); fill the audit trace rows in specs/rp-101-c16-r4-evidence/research.md

## Phase 4: User Story 2 - Argument note follows from counted or merged items (P1)
Goal: C16-R4.argument_note, at most 4 sentences.
Independent test: quickstart.md step 4.
- [X] T009 [US2] Update C16-R4.argument_note in lit/C16.json per research.md R4: ballroom pair (one line, one corpus) plus Yang and Lerch's reference-distribution evaluation carry the reason; new non-Western and within-style lines pending re-review, none testing generated MIDI; answer the 54-of-698 outliers and the moderate-syncopation optimum with soft, tolerance-based, non-monotone style-relative ranges; keep the 79% attribution caveat

## Phase 5: User Story 3 - Verification queries and decisions logged (P2)
Independent test: quickstart.md step 5.
- [X] T010 [US3] Append one screening row per candidate (3 rows) to lit/screening-C16.csv (stage=full_text, decision include|exclude, reason, claim_reason=C16-R4)
- [X] T011 [US3] Confirm every T003 registry call has an RP-101 line in lit/search-log-C16.jsonl

## Phase 6: Polish
- [X] T012 Run quickstart.md steps 1-7 and fix any failure in the three lit files only
- [X] T013 Validate lit/C16.json parses and C16-R4 still has 3 counted links (1 direct); report "counted 3 + merged pending M", status "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003..T006 (T004, T005 parallel with T003) → T007/T008 → T009 → T010 → T011 → T012 → T013.
Run after RP-100's writes to lit/C16.json (shared file). MVP: US1.

## Phase 7: Convergence
- [X] T014 Adopt the C16-R4 revised_text "Because style- and tempo-conditioned reference ranges avoid universal thresholds." in lit/C16.json and log it in wording_log, so Nelias counts on R4, per lead decision 2 and review-round3-C16 claim_wording r4_revised_text (missing)
- [X] T015 Revise the Nelias C16-R4 link: within-genre tempo dependence, trend unchanged across bebop/swing/hardbop (p. 3), most soloist swing ratios below 1.5 (textbook 2:1 misfits practice); state the directness rule (note-level symbolic dataset = direct; onset/beat annotations of audio = indirect); add lead_fix, per review-round3-C16 R4 Nelias (partial)
- [X] T016 Remove "far wider than common Western defaults" from the Srinivasamurthy entailment and add the paper's caveat that lay boundaries are not well defined and overlap (soft ranges) and that lay is a within-tradition conditioning variable; add lead_fix, per review-round3-C16 R4 Srinivasamurthy (partial)
- [X] T017 Correct the London, Polak and Jacoby finding to "15 performances of three pieces" (about 42,297 onsets) and state that the Western accent-onset contrast is a literature comparison; add lead_fix, per review-round3-C16 R4 London (partial)
- [X] T018 Revise C16-R4.argument_note: drop "pending re-review"; Nelias as tempo conditioning within one genre (trend unchanged across jazz sub-genres), not genre conditioning; no "far wider than Western defaults"; keep the soft, non-monotone answer, per review-round3-C16 argument_notes C16-R4 (partial)
- [X] T019 Record round-3 counts (R4 6 counted after rewording: ballroom pair, Yang and Lerch, Srinivasamurthy, London et al., Nelias; 2 direct) in specs/rp-101-c16-r4-evidence/research.md, per review-round3-C16 reasons C16-R4 (missing)

## Phase 8: Convergence
- [X] T020 Verify and merge Sturm 2013 (arXiv 1306.1461; 93 mislabelings, Sec 2.4; accuracy down 22 points, Sec 4.2) as C16-R4 contrary (merged_from "redteam-RP-153", revision 3, awaiting re-review) with screening row and search-log entries, per redteam-C16 R4 missed_contrary (missing)
- [X] T021 Add the Multitrack Music Transformer (reference closeness ranked systems unlike listeners; groove consistency within 1.2 points) as a C16-R4 contrary entry, verified, per redteam-C16 R4 missed_contrary (missing)
- [X] T022 Verify and merge Loughran and O'Neill 2017 (doi:10.5920/jcms.2017.12; style-referenced evaluation assumes human-made music is the target) as C16-R4 contrary with screening row, per redteam-C16 R4 missed_contrary (missing)
- [X] T023 Narrow C16-R4 revised_text (soft defaults; labels can be noisy; closeness reported as fidelity to a reference, not quality) and log it citing RP-153; answer must_answer on how MidiGenesis ranges are sourced (hand-set general-practice presets, out-of-range allowed with a note, no corpus labels) and label noise, per redteam-C16 R4 verdict narrow/must_answer (missing)
- [X] T024 Narrow the Yang and Lerch entailment to reference-relative evaluation (not evidence that conditioned ranges improve control), per redteam-C16 R4 overstated_links (partial)
- [X] T025 Record C16-R4 redteam_response (each audit item including the Nelias directness dispute, verdict, must_answer, base rate) and rewrite the argument_note, per reconcile brief (missing)
- [X] T026 Record the red-team answers, verification and counts in specs/rp-101-c16-r4-evidence/research.md, per FR trace (missing)

## Phase 9: Convergence
- [X] T027 Correct the R4 code facts in argument_note and the must_answer redteam_response: 19 of 40 genre profiles carry 'general practice convention', 21 cite theory or textbook register entries, all hand-set (not corpus-derived); song generation allows out-of-range tempos with a note (song.cpp:105) and the AI layer warns beyond +-10% (ai.cpp:345), but the genre specialist scores tempo met/missed with 0.01 BPM tolerance and proposes clamping (genre_specialist.cpp:55-70, 495-510); drop 'non-monotone targets', per review-round4-C16 argument_notes C16-R4 and redteam_coverage (5) (contradicts)
- [X] T028 Correct the Sturm contrary entry: the 22-point SRCAM drop comes from artist filtering and removing repetitions, not from the mislabelings (relabelling only 'further deterioration'); drop the unverified 'journal version in JNMR 2014', per review-round4-C16 contrary_reviews (contradicts)
- [X] T029 Reword the R4 MMT contrary bearing and the argument_note phrase to 'closeness to the reference did not reliably track listener ratings (agreed for the best system and on groove; disagreed for MMM vs MMT on two pitch metrics; 9 listeners)', and record the published DOI, per review-round4-C16 contrary_reviews and argument_notes (contradicts)
- [X] T030 Record Nelias et al. as direct and supporting the tempo half of R4 only (lead decision 2026-12-03) in its directness_note, and state in argument_note and note that R4 has 6 links in 5 independent lines (the two ballroom papers are one), 2 direct, per review-round4-C16 links and reasons C16-R4 (partial)
- [X] T031 Add source_url to the three R4 merges and answer_type codes to every R4 redteam_response item, per review-round4-C16 provenance_review and reconcile-brief legend (partial)
- [X] T032 Record the round-4 changes in specs/rp-101-c16-r4-evidence/research.md, per FR trace requirement (missing)

## Phase 10: Convergence
- [X] T033 Rewrite the Nelias R4 directness_note to cite the umbrella directness definition in specs/rp-001-evidence-round2/spec.md (tests the mechanism on symbolic music or LLM-driven music generation), removing the 'music-claim rule' wording, per review-round5-C16 directness_notes (contradicts)
- [X] T034 Reword 'theory, method or single-study sources' to 'theory, method, composer-writing or single-study sources' in the R4 argument_note and must_answer redteam_response, per review-round5-C16 argument_notes C16-R4 (partial)
- [X] T035 Add source_url, cache_sha256 and access to the revision-3 Gouyon 54/698 contrary entry (ismir:2004-151), per review-round5-C16 provenance_review (partial)
- [X] T036 Record the round-5 changes in specs/rp-101-c16-r4-evidence/research.md, per FR trace requirement (missing)

## Phase 11: Convergence
- [X] T037 Reword C16-R4 revised_text so tempo ranges are not called soft throughout: song generation allows out-of-range tempos with a note (song.cpp:105) and the AI layer warns only beyond +-10% (ai.cpp:345-347), but the genre specialist scores tempo as met or missed at 0.01 BPM tolerance and proposes clamping into the range (genre_specialist.cpp:55-70, 495-545, main 9f61236b); log it in wording_log, per lead paper-vs-code audit (contradicts)
- [X] T038 Make the R4 argument_note ('Ranges are therefore soft defaults') and redteam_response item 9 ('only soft, reference-relative targets') component-specific in the same way, per lead paper-vs-code audit (contradicts)
- [X] T039 Record the audit correction with code locations at main 9f61236b in specs/rp-101-c16-r4-evidence/research.md, per FR trace requirement (missing)

## Phase 12: Convergence
- [X] T040 Apply the reviewer's r4_argument_note: drop the duplicated tempo clause ('Ranges are therefore defaults reported as fidelity;'), cite genre_specialist.cpp:56-71 and 497-545, ai.cpp:345-347, and add that a hard user tempo or a stated exception is honoured instead (181-200, 327-343; the clamp is a staged plan-revision candidate), per review-round7-C16 fixes_needed 4 and code_check (contradicts)
- [X] T041 Add 'unless a hard user tempo or a stated exception applies' and 'staged, not applied' to the tempo clause of C16-R4 revised_text and redteam_response item 9; log in wording_log, per review-round7-C16 fixes_needed 4 (partial)
- [X] T042 Set review_status of the three R4 red-team contrary entries (Sturm, MMT, Loughran and O'Neill) to reviewed (review rounds 4-5) and record the round-7 changes in research.md, per review-round7-C16 fixes_needed 8 and FR trace (partial)
