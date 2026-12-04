# Tasks: Evidence C13-R4 (RP-089)

**Input**: specs/rp-089-c13-r4-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C13.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c13/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c13/r4/ for extracted PDF text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 After "proceed", re-read lit/C13.json (state at or after commit f274dff4) and save a snapshot of C13-R4 (links: Agarwal et al., Sterne et al., Urbano et al. 2011; contrary: empty; argument_note) to sk-c13/r4/pre.json

## Phase 3: User Story 1 - Evidence complete and verified (P1)
Goal: 3 scout works verified and merged, or dropped with a logged reason; bounded missingness search done.
Independent test: quickstart.md steps 1-3.
- [X] T003 [P] [US1] Identity via Crossref (plain User-Agent) for doi:10.1007/s10844-013-0249-4 (Urbano, Schedl and Serra 2013) and doi:10.1007/s10994-023-06309-w (Yin et al. 2023); log each call in lit/search-log-C13.jsonl with notes starting "RP-089"
- [X] T004 [P] [US1] Identity via OpenAlex (bearer header from C:/GIT/MidiGenesis/openalex_key, never printed) for arXiv 2406.10229 / W4399759481 (Madaan et al. 2024); record any published version; log the call
- [X] T005 [P] [US1] Recompute sha256 and compare: docs/pdf/urbano2013-jiis.pdf = 02015c13742f5550912903c9b07ef98608c86875b3e7b245715810b000dd0cd2; docs/pdf/doi-10.1007_s10994-023-06309-w.pdf = 65509fcdd9dea45e3b6dffdc7ab3d711004384c9d0e873cc6feea722eae3fdc1; docs/pdf/arxiv-2406.10229.pdf = c27743bbd107d848e5588ba59c09085aee2ce437783de9135dd6095681ddf13c
- [X] T006 [US1] Extract text with pdftotext into sk-c13/r4/ and read each R4 locator: Urbano 2013 Sec. 4.1 Conclusion Validity (manuscript p. 9); Yin et al. Bayesian testing rationale (pp. 1793-1794) and results with Bayes factors (pp. 1807-1808); Madaan et al. Sec. 3 and Table 1 (pp. 3-4). Correct findings if needed (<= 2 sentences, quotes < 15 words)
- [X] T007 [US1] Duplicate check of each work_key against C13-R4 links and contrary only (the same works may also appear under C13-R1 with other locators)
- [X] T008 [US1] Merge verified works into C13-R4.links: keep every candidate field, set "revision": 3, "merged_from": "scout-eval", add "verified" {identity, hash_match, locator_read, date}; Urbano 2013 "directness": "direct", "music_domain": true (limitations: retrieval evaluation, not generation; no missingness); Yin et al. "directness": "direct", "music_domain": true (limitations: uncertainty of listener ratings, not of symbolic metric values); Madaan et al. "directness": "indirect", "music_domain": false
- [X] T009 [US1] Run the bounded missingness search: at least 6 queries over OpenAlex (`select=`, `per-page<=10`) and Crossref, e.g. "missing values evaluation metrics music generation", "undefined metric symbolic music evaluation", "missing data music information retrieval evaluation", "incomplete annotations MIR evaluation bias", "complete case analysis benchmark evaluation", "metric not applicable missing music features"; log each query with notes starting "RP-089 missingness"; screen titles and abstracts
- [X] T010 [US1] For a plausible open-access hit: cache the PDF in docs/pdf/ (arXiv via https://arxiv.org/pdf/<id>, >= 3 s apart, 60 s wait on 429), record sha256 and source URL, read the locator, and merge it into C13-R4.links with "merged_from": "search-RP-089" and all umbrella link fields; if none is verifiable, add a one-line C13-R4.missingness_gap string naming the query count and sources
- [X] T011 [US1] For any candidate or hit failing verification, do not merge; record the reason for T014

## Phase 4: User Story 2 - Argument note follows from counted evidence (P1)
Goal: C13-R4.argument_note, at most 4 sentences, sign-stability conceded, missingness gap stated.
Independent test: quickstart.md step 4.
- [X] T012 [US2] Rewrite C13-R4.argument_note in lit/C13.json per research.md D5: counted Agarwal et al., Urbano 2011, Sterne et al.; merged Urbano 2013, Yin et al., Madaan et al. (awaiting re-review); concede Urbano 2011's sign stability for properly tested differences; state the missingness gap or the new hit; Yin et al. described as rating uncertainty
- [X] T013 [US2] Check the note names only C13-R4 items and has <= 4 sentences

## Phase 5: Logging (P1, part of FR-005)
- [X] T014 [US1] Append screening rows to lit/screening-C13.csv: 3 scout works plus every search hit screened at abstract or full_text stage; decision include|exclude, reason, claim_reason=C13-R4
- [X] T015 [US1] Confirm every registry call of T003, T004 and T009 has a line in lit/search-log-C13.jsonl tagged RP-089 (at least 6 missingness lines over 2 sources)

## Phase 6: Polish
- [X] T016 Run quickstart.md steps 1-6 and fix any failure in the three lit files only; note that checklists/evidence.md stays open for the independent reviewer
- [X] T017 Validate lit/C13.json parses, C13-R4 still has its 3 counted links and 1 counted direct; status for the lead: "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003, T004, T005 (parallel) → T006 → T007 → T008 → T009 → T010/T011 → T012 → T013 → T014 → T015 →
T016 → T017. US2 depends on US1's merge and search outcome. Sibling features RP-086..RP-088 edit other reasons of
lit/C13.json: run write steps sequentially, re-reading the file before each write.

## Parallel example
T003, T004 and T005 touch different sources and can run together; T009 can start once T002 is done.

## Implementation strategy
MVP = US1 (verified merges plus the search outcome); then the note (US2); logging and polish close the feature.

## Phase 7: Convergence
- [X] T018 Set Urbano et al. 2011 and Urbano et al. 2013 C13-R4 links to indirect and record the C13 directness rule on the reason (direct = finding measured on symbolic music or music generation; Huang 2025 direct, Urbano 2013 and 2011 indirect, applied consistently with RP-086) per review-round3-C13 links ismir:2011-000023 and doi:10.1007/s10844-013-0249-4 (contradicts)
- [X] T019 Reword the Madaan et al. finding to the reviewer's accurate form (seed SD about 1-2 points, bootstrap 95% CIs up to 8.3 points on small benchmarks; authors urge factoring variance into comparisons); verdict becomes supports (indirect) per review-round3-C13 link arxiv:2406.10229 (contradicts)
- [X] T020 Move McFee et al. 2016 out of C13-R4.links (record in removed_links) and keep it as the nearest music hit in missingness_gap per review-round3-C13 link doi:10.5281/zenodo.1417774 (contradicts)
- [X] T021 Fix the Yin et al. C13-R4 entailment: several system comparisons carried only anecdotal evidence (some for no difference), so reading them from point differences would overclaim; listener-rating uncertainty, not metric values per review-round3-C13 link doi:10.1007/s10994-023-06309-w R4 (partial)
- [X] T022 Rewrite C13-R4.argument_note: drop "awaiting re-review"; Madaan wording (seed SDs 1-2 points, 95% CIs up to 8 points, urge accounting for them); McFee only as nearest music hit in missingness line; Yin exact form (anecdotal evidence for no difference in several comparisons); keep Urbano 2011 concession and the non-music missingness admission per review-round3-C13 argument_notes C13-R4 (partial)
- [X] T023 Run one bounded Crossref/OpenAlex pass with the untried queries ('NaN', 'undefined feature', 'jSymbolic', 'empty track' with 'symbolic music'), log each in search-log-C13.jsonl and screen hits; update missingness_gap to name McFee as the nearest music hit (a proposal about incomplete reference annotations) and state that Crossref relevance ranking returned off-topic items for all six earlier queries per review-round3-C13 no_direct_search_review (partial)
- [X] T024 Adopt the narrowed C13-R4 revised_text "Because uncertainty changes interpretation (shown in music evaluation), and missingness can bias comparisons (shown outside music)." with status narrowed and a wording_log entry per review-round3-C13 claim_wording.r4_revised_text (partial)
- [X] T025 Replace the stale C13-R4 note ("Two works") with the round-3 state (5 countable, 1 direct: Yin et al.; Madaan countable indirect after rewording) per review-round3-C13 reasons C13-R4 (partial)

## Phase 8: Convergence (red team RP-150)
- [X] T026 Verify and merge Radzikowski and Modrzejewski 2026 (arXiv 2610.34477) into C13-R4.links as direct symbolic support (n = 780 per side, CLaMP 2 among five spaces; default KID/KAD detect mean shifts every run, rotations at most 3/20, mean-matched mode drop 3/20 in music/audio; Table 1) with merged_from redteam-RP-150, revision 3, awaiting re-review per redteam-C13 R4 missed_contrary 2 and must_answer (missing)
- [X] T027 Verify and merge Gui et al. 2024 (arXiv 2311.01616) into C13-R4.links (FAD sample-size bias in music, Sec. 3.3 and Fig. 1; audio music generation, direct under the C13 rule) per redteam-C13 R4 missed_contrary 3 (missing)
- [X] T028 Verify and merge Dufour et al. 2026 (arXiv 2606.20536) into C13-R4.contrary as an indirect bounding entry (retraining moves FID 3.2x more than resampling; CoV within 1-2%; gaps below about 1.3% inconclusive) per redteam-C13 R4 missed_contrary 4 and opposing_argument (missing)
- [X] T029 Cite the typical Madaan seed SD (about 1-2 points) ahead of the 8.3-point CI extreme in the argument_note and record the overstatement fix per redteam-C13 R4 overstated_links 1 (partial)
- [X] T030 Narrow C13-R4 revised_text to state the size of the uncertainty (seed/sampling variation of about 1-2% that reverses only small differences; distribution metrics at typical sample sizes miss some real differences; report intervals and sample budgets; missingness shown outside music) with a wording_log entry per redteam-C13 R4 proposed_wording (partial)
- [X] T031 Rewrite C13-R4 note and argument_note (counts, Radzikowski as direct symbolic case, uncertainty size, Dufour bound, Urbano concession, missingness outside music); add C13-R4.redteam_response for every audit item, verdict, directness dispute, base rate and must_answer; screening rows and search-log lines per reconcile-brief (missing)

## Phase 9: Convergence (review-round4-C13)
- [X] T032 Correct the Radzikowski and Modrzejewski finding and verified.locator_read (rotation at most 4 of 20 per music/audio space; mean-matched mode drop only at about control level: Table 1 median 1/20-4/50, cubic 0/20-3/50; CLaMP 2 4/50 and 2/50, App. Table 6; n = 780 is the smallest per-genre symbolic subset; synthetic perturbations) per review-round4-C13 links arxiv:2610.34477 (contradicts)
- [X] T033 Move Dufour et al. 2026 from C13-R4.contrary into links (record in removed_contrary) as supports, indirect, since R4's size statement rests on it and it passes the because test; add the per-seed mean span (about 5%) caveat per review-round4-C13 links arxiv:2606.20536 (partial)
- [X] T034 Fix R4 revised_text/argument_note/note: "gaps of a few percent can be seed artefacts", Radzikowski mode-drop clause, counts 9/3; update RT4 responses with a review_round4 correction item per review-round4-C13 argument_notes C13-R4 (partial)

## Phase 10: Convergence (review-round5-C13)

- [X] T035 Delete '(pending re-review)' after the Radzikowski clause in C13-R4.argument_note (accepted, direct) and raise argument_note_revision to 7 per review-round5-C13 issue 8 (contradicts)
- [X] T036 State in the Dufour et al. link limitations that the authors' rule is a 2% threshold (Sec. 6 item 2) and 'a few percent' rests on the per-seed span per review-round5-C13 links arxiv:2606.20536 note (partial)
- [X] T037 Annotate RT4-01 action and RT4-08 response ('bounding contrary') as superseded by review-round4-C13 (see RT4-11) per review-round5-C13 issue 10 (partial)

## Phase 11: Convergence (RP-150 T014 OpenAlex rerun)

- [X] T038 Record the OpenAlex single-work identity (2026-12-04) for the Radzikowski, Dufour and Gui merges (DataCite only before), add OpenAlex IDs for Agarwal et al. (W3197485521) and Sterne et al. (W2065974896), and record cache_file/source_url for the Agarwal, Sterne and Urbano 2011 links (hash recomputed) per FR-005 identity rule and redteam-C13 openalex_rerun_t014 (partial)
