# Tasks: Evidence C16-R1 (RP-098)

**Input**: specs/rp-098-c16-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C16.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Every shell command sets `SPECIFY_FEATURE_DIRECTORY=specs/rp-098-c16-r1-evidence SPECIFY_FEATURE_NO_PERSIST=1`.

## Phase 1: Setup
- [X] T001 Create scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c16/ for extracted text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 Re-read lit/C16.json after "proceed" (review-fix commit f274dff4 or later) and save C16-R1's links (3 counted, 3 direct), contrary keys and argument_note as the pre-merge snapshot in the scratch dir

## Phase 3: User Story 1 - Scout candidate verified and merged or dropped (P1)
Goal: BEAT verified and merged into C16-R1.links, or dropped with a logged reason.
Independent test: quickstart.md steps 1-3.
- [X] T003 [US1] Resolve identity of arxiv:2604.19532 via OpenAlex W7155158103 (bearer header from openalex_key, never printed) and the PMLR v306 record (qian26a); compare title, authors, year, venue with lit/candidates/scout-music/C16-R1.json; log each call to lit/search-log-C16.jsonl with notes starting "RP-098"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/pmlr2026-beat-tokenization.pdf and compare with `40f8d4d9eac45a3ea62278f4041b394c77ce23ba3fc1b4e6dde9e0c2c4689b7f` ; on mismatch re-fetch from the candidate's recorded open-access source_url (>= 3 s between fetches, 60 s on HTTP 429), re-hash and log both hashes, else drop (spec Edge Cases)
- [X] T005 [P] [US1] Extract text of docs/pdf/pmlr2026-beat-tokenization.pdf to the scratch dir and read Sec 4.3/Table 2 (pp. 5, 8), Table 4c (p. 9) and Table 5 (p. 30); check the JS-divergence figures (0.039 vs 0.55-0.68) and the REMI half-bar shift result; correct the finding if needed (quotes < 15 words)
- [X] T006 [US1] Duplicate check: work_key and arXiv ID against all C16-R1 links and contrary items in lit/C16.json
- [X] T007 [US1] If T003-T006 pass, append BEAT to C16-R1.links in lit/C16.json keeping every candidate field, setting "revision": 3, adding "merged_from": "scout-music", "music_domain": true and "verified" {identity, hash_match, locator_read, date}; directness "direct" (research.md R3)
- [X] T008 [US1] If any check fails, do not merge; record the reason (T011 row decision=exclude)
- [X] T009 [US1] Fill the audit trace row in specs/rp-098-c16-r1-evidence/research.md

## Phase 4: User Story 2 - Argument note follows from counted or merged links (P1)
Goal: C16-R1.argument_note, at most 4 sentences, names only counted links or the merged item.
Independent test: quickstart.md step 4.
- [X] T010 [US2] Update C16-R1.argument_note in lit/C16.json per research.md R4: keep the reviewer's FIGARO wording ("removing the meta-information tokens, including time signature and density") and "all learned models"; add BEAT as pending re-review (learned representation, groove consistency = fidelity, not quality); keep the concession (grid over-regularises timing; syncopation measures approximate perception)

## Phase 5: User Story 3 - Verification queries and decisions logged (P2)
Independent test: quickstart.md step 5.
- [X] T011 [US3] Append one screening row for arxiv:2604.19532 to lit/screening-C16.csv (stage=full_text, decision include|exclude, reason, claim_reason=C16-R1)
- [X] T012 [US3] Confirm every T003 registry call has an RP-098 line in lit/search-log-C16.jsonl

## Phase 6: Polish
- [X] T013 Run quickstart.md steps 1-8 and fix any failure in the three lit files only
- [X] T014 Validate lit/C16.json parses and C16-R1 still has 3 counted links (3 direct); report "counted 3 + merged pending M", status "implemented, awaiting re-review"; report the ledger baseline difference (2/2 vs matrix 3/3) to the lead without editing the ledger

## Dependencies
T001 → T002 → T003..T006 (T004, T005 parallel with T003) → T007/T008 → T009 → T010 → T011 → T012 → T013 → T014.
US2 depends on US1's merge decision; US3 records US1's calls. MVP: US1.

## Phase 7: Convergence
- [X] T015 Relabel the BEAT entailment in lit/C16.json C16-R1 so that "the grid itself carries the groove-consistency effect" is marked as the curator's reading of the JSGC column (the authors attribute JSSC/FMD gains to the encoding), and state that the comparator REMI is itself meter-aware (Bar/Position) in the link limitations, per review-round3-C16 R1 link (partial)
- [X] T016 Revise C16-R1.argument_note: "identical 150M models (released AMT models aside)", REMI is meter-aware so BEAT shows the form of the grid matters, drop "(merged, pending re-review)", add that BEAT's two-sided metric showed no over-regularisation for its grid while Pop Music Transformer and Theme Transformer still do, per review-round3-C16 argument_notes C16-R1 (partial)
- [X] T017 Add lead_fix markers on edited C16-R1 fields and record round-3 counts (R1 4 counted, 4 direct) and the matrix update as lead-owned in specs/rp-098-c16-r1-evidence/research.md, per review-round3-C16 reasons C16-R1 (missing)

## Phase 8: Convergence
- [X] T018 Correct the Pop Music Transformer C16-R1 link: Bar/Position raised downbeat salience; beat/downbeat STD of the first REMI row equals the same-grid Baseline 3 (0.0386/0.1376 vs 0.0396/0.1383) and the authors credit Note Duration for the STD drop; add a contrary entry (merged_from "redteam-RP-153", revision 3, awaiting re-review) after verifying identity, sha256 and locator, per redteam-C16 R1 overstated_links/cherry_picking/must_answer (partial)
- [X] T019 Verify and merge Fradet et al. 2023 (arXiv 2310.08497, Table 2: Bar+Position time-error ratios 0.113-0.127, none for TimeShift) as C16-R1 contrary with screening row and search-log entry, per redteam-C16 R1 missed_contrary (missing)
- [X] T020 Verify and merge the Jazz Transformer (arXiv 2008.01307, Table 2: GS 0.69-0.76 vs 0.86 real) as C16-R1 contrary (under-regularisation) with screening row and search-log entry, per redteam-C16 R1 missed_contrary (missing)
- [X] T021 Add Oore et al. Sec 3.1 (Metric Abstraction excludes rubato and swing) as a C16-R1 contrary entry, verified, per redteam-C16 R1 missed_contrary (missing)
- [X] T022 Adopt a narrowed C16-R1 revised_text (explicit metre information changes timing regularity in learned models, but bar/position tokens add little over a same-grid time-shift baseline, can add timing errors, and push regularity above or below human data; targets checked against human-referenced ranges) and log it in wording_log citing RP-153, per redteam-C16 R1 verdict narrow (missing)
- [X] T023 Narrow the FIGARO entailment and limitations: the ablation removes time signature, density, mean pitch, velocity and duration tokens jointly, so it shows control by explicit description tokens, not by meter-awareness as such, per redteam-C16 R1 overstated_links (partial)
- [X] T024 Add to the Pop Music Transformer limitations that its beat metrics come from an audio beat tracker on rendered symbolic output (direct for symbolic generation), per redteam-C16 R1 directness_disputes (missing)
- [X] T025 Record C16-R1 redteam_response (one item per audit entry, verdict, must_answer, base_rate_comment and the claim-level strongest counterargument as it bears on R1) and rewrite the argument_note to answer them, per reconcile brief and redteam-C16 R1 (missing)
- [X] T026 Record the red-team answers, verification (identity, sha256, locator) and counts in specs/rp-098-c16-r1-evidence/research.md, per FR trace (missing)

## Phase 9: Convergence
- [X] T027 Correct the Huang et al. R1 link: entailment and limitations credit duration tokens only (Baseline 2, no 16th grid, 0.0394/0.1372 = Baseline 3 0.0396/0.1383), counterevidence points to its own R1 contrary entry, add the Table 5 listener preference (REMI over Baseline 3, 92 vs 60, p = 0.044), add source_url, keep all counting fields, per review-round4-C16 links C16-R1 (contradicts)
- [X] T028 Remove '(grid resolution, ...)' from C16-R1 revised_text (no counted link varies grid resolution) using the reviewer's wording, with a wording_log entry, per review-round4-C16 reasons C16-R1 and lead message (contradicts)
- [X] T029 Correct the Fradet et al. contrary entry: TSEtime is impossible by construction for TimeShift (not a measured zero), errors are invalid backward or stationary positions (11-13% of predicted tokens), not timing regularity; generation data POP909; classification gaps 0.4 (top-20) and 1.4-2.0 points; add source_url, per review-round4-C16 contrary_reviews (contradicts)
- [X] T030 Correct the Pop Music Transformer Baseline 3 contrary bearing (grid contributes nothing: Baseline 2 = Baseline 3; ablated REMI 0.0199/0.0595 over-regularises vs training 0.0607/0.2163), keep the Jazz Transformer bearing as a qualifier with data note, and add source_url to the 4 R1 merges, per review-round4-C16 contrary_reviews and provenance_review (partial)
- [X] T031 Fix the R1 argument_note Fradet sentence and the cherry_picking and must_answer redteam_responses (duration tokens only), and add answer_type codes a-d to every R1 redteam_response item, per review-round4-C16 argument_notes C16-R1, redteam_coverage (1) and reconcile-brief legend (contradicts)
- [X] T032 Record the round-4 changes in specs/rp-098-c16-r1-evidence/research.md, per FR trace requirement (missing)

## Phase 10: Convergence
- [X] T033 Correct the Huang link limitations to 'listeners preferred REMI without Chord over Baseline 3 in pairwise comparison (92 vs 60, p = 0.0187, Table 5)', keeping all counting fields, per review-round5-C16 links C16-R1 (contradicts)
- [X] T034 Change C16-R1 revised_text 'timing regularity' to 'timing statistics (downbeat salience, groove consistency, metre adherence)' with a wording_log entry, per review-round5-C16 wording_proposals.r1_revised_text (partial)
- [X] T035 Make the Huang directness_note cite the umbrella definition in specs/rp-001-evidence-round2/spec.md (symbolic music or LLM-driven music generation; reviews and design arguments indirect), per review-round5-C16 links C16-R1 (partial)
- [X] T036 Record the round-5 changes in specs/rp-098-c16-r1-evidence/research.md, per FR trace requirement (missing)

## Phase 11: Convergence
- [X] T037 Set review_status of the four R1 red-team contrary entries (Pop Music Transformer Baseline 3, Fradet, Jazz Transformer, Oore grid) from 'awaiting re-review' to reviewed (review rounds 4-5), and record it in research.md, per review-round7-C16 fixes_needed 8 (partial)
