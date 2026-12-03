# Tasks: Evidence C16-R2 (RP-099)

**Input**: specs/rp-099-c16-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C16.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Every shell command sets `SPECIFY_FEATURE_DIRECTORY=specs/rp-099-c16-r2-evidence SPECIFY_FEATURE_NO_PERSIST=1`.

## Phase 1: Setup
- [X] T001 Use scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c16/ (create if missing)

## Phase 2: Foundational
- [X] T002 Re-read lit/C16.json after "proceed" and save C16-R2's links (2 counted, 2 partial), contrary keys, revised_text and argument_note as the pre-merge snapshot in the scratch dir

## Phase 3: User Story 1 - Scout candidate verified and merged or dropped (P1)
Goal: Makris 2022 verified and merged into C16-R2.links with a rule-based verdict, or dropped with a logged reason.
Independent test: quickstart.md steps 1-3.
- [X] T003 [US1] Resolve identity of doi:10.1007/978-3-031-03789-4_12 via Crossref (plain User-Agent `MidiGenesis-research/0.1`) and OpenAlex W4225759400 (bearer header, never printed); compare with lit/candidates/scout-music/C16-R2.json; log each call to lit/search-log-C16.jsonl with notes starting "RP-099"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2202.04464.pdf (and docs/pdf/ax-2202.04464.pdf) and compare with `e89b8a4ff2e0c6b105a7bb0493a9d306f3a2df4c43fb4643e1961ab8f38cf658` ; on mismatch re-fetch from the candidate's recorded open-access source_url (>= 3 s between fetches, 60 s on HTTP 429), re-hash and log both hashes, else drop (spec Edge Cases)
- [X] T005 [P] [US1] Extract text of docs/pdf/arxiv-2202.04464.pdf to the scratch dir; read Sec 3 (p. 5), Sec 5 metrics (p. 9), Tables 3-4 (pp. 11-13); determine whether any reported measure relates generated drums to the bass/guitar tracks (groove-consistency definition; listening question wording); correct the finding if needed (quotes < 15 words)
- [X] T006 [US1] Duplicate check against C16-R2 links and contrary in lit/C16.json (doi:10.1007/s00521-018-3708-6 is a different work)
- [X] T007 [US1] If T003-T006 pass, append the work to C16-R2.links keeping every candidate field, "revision": 3, "merged_from": "scout-music", "music_domain": true, "verified" {identity, hash_match, locator_read, date}, directness "direct", and verdict_proposed "supports" only if T005 found a cross-part measure, else "partial" with the reason (spec FR-013)
- [X] T008 [US1] If any check fails, do not merge; record the reason (T013 row decision=exclude)
- [X] T009 [US1] Fill the audit trace row in specs/rp-099-c16-r2-evidence/research.md

## Phase 4: User Story 3 - No-direct closure if needed (P2)
Goal: if no direct supporting link was merged (dropped, partial or indirect), record the searches that show none.
Independent test: quickstart.md step 4.
- [X] T010 [US3] (Not triggered: T007 merged a direct supports link; no closure search run, lead told that a rejected re-review reopens it.) Only if T007 did not merge a direct "supports" link: run >= 6 queries across >= 2 sources (OpenAlex search, Crossref query; OpenAlex <= 60 searches per worker, per-page <= 10) per research.md R5; log each with "RP-099"; screen examined hits into lit/screening-C16.csv; verify any qualifying open-access direct link with the T003-T006 checks (new PDF cached in docs/pdf/ with sha256) and merge it with "revision": 3, "found_by": "RP-099" (no `merged_from`: not a scout candidate) and "music_domain": true; else add C16-R2.no_direct_search as a one-line string in lit/C16.json

## Phase 5: User Story 2 - Argument note follows from counted, partial or merged links (P1)
Goal: C16-R2.argument_note, at most 4 sentences.
Independent test: quickstart.md steps 5-6.
- [X] T011 [US2] Update C16-R2.argument_note in lit/C16.json per research.md R6: PopMAG and JukeDrummer (counted, one per relation); Lattner and Grachten only as partial, not counted; Makris 2022 as pending re-review with its mixed within/cross-track measure caveat; concede MuseGAN overshoot, Makris 2019 metre-only adequacy and JukeDrummer's single-reference limit; leave revised_text and the claim's "no symbolic evidence" clause unchanged
- [X] T012 [US2] If Makris 2022 was merged as supports, write the proposed rewording of the reason and claim clause for the lead in specs/rp-099-c16-r2-evidence/research.md ("Proposed rewording" section)

## Phase 6: User Story 3 - Decisions logged (P2)
- [X] T013 [US3] Append one screening row for doi:10.1007/978-3-031-03789-4_12 to lit/screening-C16.csv (stage=full_text, decision include|exclude, reason, claim_reason=C16-R2)
- [X] T014 [US3] Confirm every registry call has an RP-099 line in lit/search-log-C16.jsonl

## Phase 7: Polish
- [X] T015 Run quickstart.md steps 1-8 and fix any failure in the three lit files only
- [X] T016 Validate lit/C16.json parses and C16-R2 still has 2 counted links; report "counted 2 + merged pending M", status "implemented, awaiting re-review"; tell the lead that a rejected re-review of a direct merge reopens the closure search

## Dependencies
T001 → T002 → T003..T006 (T004, T005 parallel with T003) → T007/T008 → T009 → T010 (conditional) → T011 → T012 →
T013 → T014 → T015 → T016. MVP: US1.

## Phase 8: Convergence
- [X] T017 Correct the Makris et al. 2022 link in lit/C16.json C16-R2: only the Grooviness listener rating is a cross-part measure; the objective groove consistency is defined in one sentence (formula not specified) and reported as distance to the reference value, so it is fidelity, not alignment; no unconditioned or shuffled-accompaniment control; same group as Makris et al. 2019 (C16-R2 contrary); add lead_fix, per review-round3-C16 R2 link (partial)
- [X] T018 Relabel PopMAG and JukeDrummer (C16-R2 links) directness "direct" with lead_fix "directness per C16 rule (round-3 review)", per lead decision 1 and review-round3-C16 reasons C16-R2 (missing)
- [X] T019 Adopt the review's C16-R2 revised_text and the C16 revised_claim verbatim in lit/C16.json and log both in wording_log, per lead decision 3 and review-round3-C16 claim_wording (missing)
- [X] T020 Rewrite C16-R2.argument_note: symbolic evidence for rhythmic relations between parts is one listener rating of fit (Makris et al. 2022, all systems conditioned, no unconditioned control); no symbolic onset-alignment measure was found; groove consistency "defined only in one sentence and reported as distance to the reference value"; keep the three concessions, per review-round3-C16 argument_notes C16-R2 (partial)
- [X] T021 Mark the round-2 Makris 2022 exclude row in lit/screening-C16.csv as superseded (reason prefixed "superseded by RP-099 include row per review-round3-C16:"), not deleted, per review-round3-C16 R2 link notes (missing)
- [X] T022 Mark the proposed rewording in specs/rp-099-c16-r2-evidence/research.md as superseded by the adopted review wording and record round-3 counts (R2 3 counted, 3 direct after relabel), per review-round3-C16 no_direct_search_review (partial)

## Phase 9: Convergence
- [X] T023 Restrict the Makris et al. 2022 verdict_rule in lit/C16.json C16-R2 to the Grooviness listener rating (groove consistency is fidelity to the reference, not cross-part), consistent with T017, per FR-013 (contradicts)

## Phase 10: Convergence
- [X] T024 Verify MuseGAN's shuffled-pairing check (real vs shuffled TD 1.57 vs 1.59 ... 1.02 vs 1.12) and add it as a C16-R2 contrary entry (merged_from "redteam-RP-153", revision 3, awaiting re-review); answer the must_answer with the size of PopMAG and JukeDrummer differences, per redteam-C16 R2 missed_contrary/must_answer (missing)
- [X] T025 Verify and merge the Multitrack Music Transformer (arXiv 2207.06983, Table 3 groove consistency 91.90-92.90 vs 93.05; Sec 4.3 reference closeness vs listening) as C16-R2 contrary with screening row and search-log entry, per redteam-C16 R2 missed_contrary (missing)
- [X] T026 Adopt a conceded C16-R2 revised_text (harmonic agreement symbolic, beat alignment with a reference part audio, one listener rating of fit; symbolic cross-part metrics separate real from re-paired tracks weakly, coupling can overshoot; no study of onset alignment between generated symbolic parts or of rule-based role rhythms) and log it citing RP-153, per redteam-C16 R2 verdict concede (missing)
- [X] T027 Record C16-R2 redteam_response (each audit item including the paywalled doi:10.2307/843786 left unverified, the node's "R2 extends it across parts", verdict, must_answer, base rate) and rewrite the argument_note, per reconcile brief (missing)
- [X] T028 Record the red-team answers, verification and counts in specs/rp-099-c16-r2-evidence/research.md, per FR trace (missing)

## Phase 11: Convergence
- [X] T029 Set C16-R2 status to 'replaced' with the original text ('Because role rhythms coordinate tracks.') and the red-team concession recorded in note, and make the replacement text a distinct because (why cross-part relations are measurable), not a restatement of the claim, per review-round4-C16 status_review and why_because_review (contradicts)
- [X] T030 Rewrite the R2 argument_note PopMAG phrase as a representation contrast under identical chord conditioning (0.647 vs 0.181) and the MMT phrase as 'groove within 1.2 points of the reference; pitch-metric closeness disagreed with listeners for two of three systems', per review-round4-C16 argument_notes C16-R2 (contradicts)
- [X] T031 Label JukeDrummer indirect (audio generation measured, no symbolic parts; every review round) and record PopMAG direct, each with a directness_note, keeping all counting fields, per review-round4-C16 links and lead decision 2026-12-03 (contradicts)
- [X] T032 Correct the R2 must_answer and directness_disputes redteam_responses, set the verdict response to replaced, and add answer_type codes to every R2 item, per review-round4-C16 redteam_coverage (2)(3) and reconcile-brief legend (contradicts)
- [X] T033 Correct the MMT contrary bearing (groove order matches listeners; only pitch metrics disagree; mainly bears on R4), add its published DOI 10.1109/icassp49357.2023.10094628, add the MuseGAN system-vs-data gap (scratch composer 1.37 vs train 1.57), and add source_url to both R2 merges, per review-round4-C16 contrary_reviews and provenance_review (partial)
- [X] T034 Write 'no study found' instead of 'no study measures' in R2 revised_text with a wording_log entry, per review-round4-C16 no_direct_search_review (partial)
- [X] T035 Record the round-4 changes in specs/rp-099-c16-r2-evidence/research.md, per FR trace requirement (missing)

## Phase 12: Convergence
- [X] T036 Replace C16-R2 revised_text with review-round5 wording_proposals.r2_revised_text (metrics that move with how the parts are generated; no 'by more than their noise') with a wording_log entry, per review-round5-C16 why_because_review (contradicts)
- [X] T037 Rewrite the R2 argument_note with wording_proposals.r2_argument_note_sentence (no cross-metric gap comparison; spread only for PopMAG and Makris 2022; Makris 2022 by a small margin), MMT 'order matched listeners, with MMM and MMT within overlapping intervals', and the accepted doi:10.2307/843786 point (cross-part metrical conflict can be idiomatic, so alignment is not a universal target), per review-round5-C16 argument_notes C16-R2 (contradicts)
- [X] T038 Recode the doi:10.2307/843786 redteam_response item to answer_type c and point it to the argument_note statement, per review-round5-C16 redteam_response_check (contradicts)
- [X] T039 Correct the MuseGAN contrary bearing to 'composer and hybrid models differ from the training value by more than the shuffle gap (jamming 1.56 sits at it)' and note the authors read smaller TD as better, per review-round5-C16 contrary_reviews (partial)
- [X] T040 Reword the PopMAG entailment to 'representation, under identical chord conditioning' and make its directness_note cite the umbrella definition in specs/rp-001-evidence-round2/spec.md, keeping counting fields, per review-round5-C16 links C16-R2 (partial)
- [X] T041 Add source_url, cache_sha256 and access to the revision-3 JukeDrummer Sec 7 contrary entry, per review-round5-C16 provenance_review (partial)
- [X] T042 Screen BandCondiNet (arXiv 2407.10462) with full text: verify identity, cache the PDF in docs/pdf, read Tables 4 and 6 and Sec 5.1.2, record a screening row and search-log line, and add it as an R2 link awaiting re-review if it supports (or contrary), per review-round5-C16 missed_contrary and lead message (missing)
- [X] T043 Rewrite the three round-4 search-log lines to the schema fields (date, source, query, filters, returned, examined, notes), per review-round5-C16 provenance_review (partial)
- [X] T044 Record the round-5 changes in specs/rp-099-c16-r2-evidence/research.md, per FR trace requirement (missing)

## Phase 13: Convergence
- [X] T045 Rewrite C16-R2 revised_text as responsiveness, not validity: counted measures are part-to-condition (PopMAG, BandCondiNet), part-to-reference (JukeDrummer) or ratings (Makris 2022, which rated generated drums above real drums), none part-to-part; each cross-part metric reported with a shuffled-pairing and a real-music reference; for deterministic role rhythms alignment holds by construction and checks rule conformance; adopt the red team's proposed wording or record why not; wording_log entry, per redteam-C16-R2 verdict narrow, negation and proposed_wording (contradicts)
- [X] T046 Verify and merge Salem et al. 2025 (arXiv 2511.08755), COCOLA (arXiv 2404.16969), Jacoby-Polak-London 2021 (doi:10.1098/rstb.2020.0331), APA (arXiv 2503.06346) and Kader-Karmaker (arXiv 2509.00051) as C16-R2 contrary entries (merged_from redteam-RP-153-R2, revision 3, review_status awaiting re-review, source_url, cache_sha256, access full_text, OpenAlex ids), per redteam-C16-R2 missed_contrary (missing)
- [X] T047 Answer every redteam-C16-R2 finding (evidence items, missed_contrary, cherry_picking, overstated_links, directness_disputes, base_rate, verdict, proposed_wording, must_answer) in C16-R2 redteam_response with round 'redteam-RP-153-R2' and answer_type a-d; restate the doi:10.2307/843786 point with Jacoby 2021 as verified source, per redteam-C16-R2 (missing)
- [X] T048 Apply review round 6 to the BandCondiNet link: locator Sec 5.1 (CA definition), finding, entailment and limitations per wording_proposals (four tracks from six instrument types; chord types per beat an input condition, so CA is condition adherence; no SD/CI; no correction across 8 metrics x 3 ablations; no shuffled baseline), source_url pinned to v2, review_status reviewed (round 6), year note ESWA 299:130059, per review-round6-C16 fixes_needed (1) (partial)
- [X] T049 Rewrite the C16-R2 argument_note: drop '(pending re-review)'; both symbolic chord links measure adherence to a supplied chord condition; no counted link is part-to-part; Makris 2022 listeners rated generated drums above real drums; responsiveness is not validity (Salem, COCOLA, MuseGAN), per review-round6-C16 argument_notes C16-R2 and redteam-C16-R2 cherry_picking (partial)
- [X] T050 Label PopMAG entailment part-to-condition and add the above-real ratings to the Makris 2022 link, per redteam-C16-R2 overstated_links, directness_disputes and cherry_picking (3) (partial)
- [X] T051 Update the BandCondiNet screening row to reviewed round 6, counted; add screening rows and search-log lines for the verification of the five merged works, per review-round6-C16 fixes_needed (6) and FR trace (partial)
- [X] T052 Record the round-6 and supplementary red-team changes in specs/rp-099-c16-r2-evidence/research.md, per FR trace requirement (missing)

## Phase 14: Convergence
- [X] T053 Correct the Salem et al. 2025 contrary finding to the reviewer's salem_finding (only No Chord, Chord Ind. and Mel-1st not significantly different on Unique PC Ratio; Bass-1st and Co-Gen differ; PCS means, no test between models) and fix the Salem redteam_response item and the R2 argument_note, per review-round7-C16 fixes_needed 1 (contradicts)
- [X] T054 Correct the base_rate redteam_response: MuseGAN (symbolic, real and shuffled TD) and Salem et al. (symbolic, ground truth) also use anchors, so the red team's 'only audio works' count is wrong; recode answer_type, per review-round7-C16 fixes_needed 2 (contradicts)
- [X] T055 Replace the R2 revised_text head with the reviewer's r2_revised_text_head and add 'with overlapping intervals' to the Makris above-real rating; log in wording_log, per review-round7-C16 fixes_needed 5 and 3 (partial)
- [X] T056 Record the COCOLA published DOI 10.1109/ICASSP49660.2025.10888146 (keep the arXiv DOI as doi_arxiv) and write 'FAD (CLAP)' in the R2 argument_note, per review-round7-C16 fixes_needed 6 (partial)
- [X] T057 Add to the Makris 2022 limitations that generated drums were rated slightly below real on Rhythm (3.56 vs 3.59) and Pitch Correctness (3.39 vs 3.42), per review-round7-C16 fixes_needed 7 (partial)
- [X] T058 Set review_status of the five redteam-RP-153-R2 contrary entries to reviewed (review-round7-C16) and of the two round-5-reviewed R2 red-team contrary entries to reviewed, per review-round7-C16 fixes_needed 8 (partial)
- [X] T059 Record the round-7 changes in specs/rp-099-c16-r2-evidence/research.md, per FR trace requirement (missing)
