# Tasks: Evidence C13-R3 (RP-088)

**Input**: specs/rp-088-c13-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C13.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c13/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c13/r3/ for extracted PDF text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 After "proceed", re-read lit/C13.json (state at or after commit f274dff4) and save a snapshot of C13-R3 (links: Gao et al., Sequence Tutor, Pan et al.; contrary: Sequence Tutor, Skalse et al.; removed_links: Skalse; argument_note) to sk-c13/r3/pre.json

## Phase 3: User Story 1 - Evidence complete and verified (P1)
Goal: 5 scout works verified and placed by bearing (3 links, 2 contrary), or dropped with a logged reason.
Independent test: quickstart.md steps 1-3.
- [X] T003 [P] [US1] Identity via OpenAlex (bearer header from C:/GIT/MidiGenesis/openalex_key, never printed) for arXiv 2511.17879 / W4416815079 (Wu et al., ICLR 2026), 2406.03460 / W4402111353 (PESQetarian, Interspeech 2024), 2401.01879 / W4390602519 (Beirami et al., ICML 2025), 2503.21878 / W4416526658 (Huang et al., ICML 2025); record confirmed venues or "per arXiv header"; log each call in lit/search-log-C13.jsonl with notes starting "RP-088"
- [X] T004 [P] [US1] Identity via Crossref for doi:10.24963/ijcai.2025/1134 (NotaGen) and doi:10.21437/Interspeech.2024-2051 (PESQetarian published version); log each call
- [X] T005 [P] [US1] Recompute sha256 and compare: docs/pdf/arxiv-2511.17879.pdf = e31316d3620007b2b3c3ee25a7cfc4114899f3e04d56c7e6057cde59e7b519d7; docs/pdf/arxiv-2406.03460.pdf = 528135b8625645c201beb7749254d0a8a6939ffa52b89226a7313f347a46b7b4; docs/pdf/arxiv-2401.01879.pdf = 98df91a09ada8f451ddf55bbd911a56074c443da6c409309991e7a24e4ddb40d; docs/pdf/arxiv-2503.21878.pdf = 22e38d7247f00628347c54cb9aea87a774954b18010ebf988a8d8fb99d02022a; docs/pdf/arxiv-2502.18008.pdf = b10f17fd4e0a5914f50a491b5c7a473d8cf6c755691521e8573197f4e6bf1431
- [X] T006 [US1] Extract text with pdftotext into sk-c13/r3/ and read each locator: Wu et al. Abstract, Sec. 1 Fig. 1, Sec. 3.2, Tables 1-2 (p. 15); PESQetarian Abstract, Sec. 1, Table 1 and Fig. 2; Beirami et al. Sec. 1 Eq. 4 Fig. 1, Sec. 3 Eq. 18; Huang et al. Abstract, Sec. 1 Fig. 1; NotaGen Sec. 4.2 Table 2 Fig. 3. Correct findings if needed (<= 2 sentences, quotes < 15 words)
- [X] T007 [US1] Duplicate check of every work_key, DOI and arXiv ID against C13-R3 links, contrary and removed_links in lit/C13.json
- [X] T008 [US1] Merge into C13-R3.links the verified Wu et al. ("directness": "direct", "music_domain": true; counterevidence notes the KL constraint was insufficient there, unlike Sequence Tutor), PESQetarian (indirect, "music_domain": false) and Beirami et al. (indirect, "music_domain": false; entailment states it supports the finite-pool qualifier only): keep every candidate field, set "revision": 3, "merged_from": "scout-eval", add "verified" {identity, hash_match, locator_read, date}
- [X] T009 [US1] Merge into C13-R3.contrary the verified Huang et al. ("merged_from": "scout-eval", "music_domain": false, bearing: large pools ranked by an imperfect score can still be exploited) and NotaGen ("merged_from": "scout-contra", "music_domain": true, bearing from the scout entry: proxy tracked preference at moderate pressure), each keeping full identity fields; no work in both lists
- [X] T010 [US1] For any candidate failing T003-T007, do not merge; record the reason for T013

## Phase 4: User Story 2 - Argument note follows from counted evidence (P1)
Goal: C13-R3.argument_note, at most 4 sentences, strong-pressure qualifier kept, NotaGen conceded.
Independent test: quickstart.md step 4.
- [X] T011 [US2] Rewrite C13-R3.argument_note in lit/C13.json per research.md D4: counted Gao, Pan, Sequence Tutor plus merged Wu et al. and PESQetarian (awaiting re-review); Skalse and Beirami bound finite-pool risk while Huang et al. show it returns for large pools; concede NotaGen; conclude metrics are guards whose exploitation risk grows with pressure and pool size
- [X] T012 [US2] Check the note names only C13-R3 items, has <= 4 sentences and keeps "strong optimisation pressure"

## Phase 5: Logging (P1, part of FR-005)
- [X] T013 [US1] Append 5 screening rows to lit/screening-C13.csv: stage=full_text, decision include|exclude, reason (list placed: links or contrary), claim_reason=C13-R3
- [X] T014 [US1] Confirm every T003-T004 registry call has a line in lit/search-log-C13.jsonl tagged RP-088

## Phase 6: Polish
- [X] T015 Run quickstart.md steps 1-6 and fix any failure in the three lit files only; note that checklists/evidence.md stays open for the independent reviewer
- [X] T016 Validate lit/C13.json parses, C13-R3 still has its 3 counted links and 1 counted direct; status for the lead: "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003, T004, T005 (parallel) → T006 → T007 → T008/T009/T010 → T011 → T012 → T013 → T014 → T015 → T016.
US2 depends on US1's placement decisions. Sibling features RP-086, RP-087, RP-089 edit other reasons of lit/C13.json:
run write steps sequentially, re-reading the file before each write.

## Parallel example
T003, T004 and T005 touch different sources and can run together.

## Implementation strategy
MVP = US1 (verified placements); then the note (US2); logging and polish close the feature.

## Phase 7: Convergence
- [X] T017 Move Beirami et al. out of C13-R3.links (record in removed_links) into contrary as qualifier evidence beside Skalse (role "qualifier", both outside counted links); correct its finding (KL at most log n - (n-1)/n, an upper bound; win-rate vs KL tradeoff with the selection reward as objective; no proxy/target separation) per review-round3-C13 Beirami link and contrary_reviews Skalse (contradicts)
- [X] T018 Delete the C13-R3 Sequence Tutor contrary entry (record in removed_contrary); its regularised result stays in the link's counterevidence field per review-round3-C13 contrary_reviews arxiv:1611.02796 (contradicts)
- [X] T019 Update NotaGen contrary: directness direct; add omissions (no significance test for A/B votes; MuPT bar-alignment error 0.824 -> 4.676 while its CLaMP 2 proxy rose 0.515 -> 0.674, partial support for R3 inside the contrary work; CLaMP 2 may be unreliable for corrupted pieces); add OpenAlex ID if resolvable per review-round3-C13 contrary_reviews NotaGen (partial)
- [X] T020 Make the Wu et al. 2026 finding precise: note-in-chord harmony 0.368 -> 0.484 while Vendi diversity fell 29.5 -> 21.0 (ground truth 27.9), GAPT 26.6 at 0.497; proxy up, unmeasured quality down; repetition penalty did not prevent collapse per review-round3-C13 Wu link (partial)
- [X] T021 Rewrite Huang et al. 2025 best-of-N contrary bearing: contrary only to the finite-pool qualifier; supports the core of R3 (selection alone can exploit a proxy); indirect per review-round3-C13 contrary_reviews arxiv:2503.21878 (partial)
- [X] T022 Rewrite C13-R3.argument_note: drop "awaiting re-review"; Wu wording (measured harmony kept/raised, Vendi 29.5 -> 21.0); replace "Skalse and Beirami bound the finite-pool risk" with Beirami bounds KL from base (not exploitation), Skalse shows only that unhackable pairs exist on finite policy sets, the exploitation bound is an inference combining Beirami with Gao's curves; NotaGen: no significance test, MuPT bar-alignment error rose ~5.7-fold; Sequence Tutor's regularised result as its own limit per review-round3-C13 argument_notes C13-R3 (partial)
- [X] T023 Update C13-R3 note with the round-3 state (5 countable, 2 direct; Beirami and Skalse qualifier evidence outside counted links) and add the C13 directness rule per review-round3-C13 reasons C13-R3 (partial)

## Phase 8: Convergence (red team RP-150)
- [X] T024 Verify and merge into C13-R3.contrary (merged_from redteam-RP-150, revision 3, awaiting re-review): SMART (direct symbolic; +1.22, p 0.002, 14 listeners; diversity loss at 1000 steps/beta 0), ReaLchords 2024 (direct symbolic; all RL systems beat MLE after Bonferroni; exploitation without penalties; chord-length entropy fell 2.21 -> 1.35-1.80), rubric optimisation (audio; 36/52, p 0.008; single evaluators degrade others), MusicRLVR (direct symbolic; 0.160 -> 0.807 with less degeneration; gameable header check) per redteam-C13 R3 missed_contrary (missing)
- [X] T025 Verify and merge Khattar et al. 2026 (best-of-N with inaccurate verifier degrades as N grows) beside Huang et al. 2025 as contrary to the finite-pool qualifier and support for the core per redteam-C13 R3 evidence 5 (missing)
- [X] T026 Narrow C13-R3 revised_text: hard optimisation can raise a proxy while lowering what it does not measure; under moderate KL-anchored pressure several music studies report listener-judged gains; exploitation is a risk that grows with pressure and pool size, not a default; wording_log entry per redteam-C13 R3 verdict narrow and proposed_wording (contradicts)
- [X] T027 Record PESQetarian as existence-not-frequency, Sequence Tutor's limited practical reach (no modern system optimises without a data/KL anchor) and Wu et al. as an unmeasured-property (diversity) loss, not a judged-quality loss, in the links' limitations per redteam-C13 R3 cherry_picking 2 and overstated_links 1-2 (partial)
- [X] T028 Rewrite C13-R3.argument_note and note; answer must_answer with the pressure MidiGenesis applies (selection of the top candidates of a 10-candidate pool by a fixed composite, no gradient training: KL from base at most log 10 - 0.9 = 1.40 nats by Beirami's bound) and X7 (objectives nearly uncorrelated; composite top 3 matched a random ranking); add C13-R3.redteam_response for every audit item, verdict, base rate and must_answer; screening rows per reconcile-brief (missing)

## Phase 9: Convergence (review-round4-C13)
- [X] T029 Rewrite the C13-R3 argument_note and note to drop the false premise that MidiGenesis applies only ten-candidate selection: the core ships generational evolution, hill climbing, beam, annealing, quality-diversity search and campaigns on the same metrics (evolve_search, evolve_refine), and MG-622 guards exist because docs/lab/mcp-trial.md recorded an evolve_search winner gaming the metrics; use the reviewer's replacement wording; the 1.40-nat bound applies to one best-of-10 round (X7) only per review-round4-C13 argument_notes C13-R3 (contradicts)
- [X] T030 Rewrite the RT3 must_answer redteam_response item honestly (concession, answer_type c) and add a review_round4 correction item per review-round4-C13 redteam_answer_check R3 must_answer (contradicts)
- [X] T031 Correct contrary entries: ReaLchords (note-in-chord 44.29-54.29%; KD alone 46.38; listener gain over MLE largely from distillation; reward contribution = ReaLchords > KD), MusicRLVR (Table 57 pitch-class entropy 2.06 -> 1.89; no degeneration only at matched checkpoints), rubric (bootstrap 95% 48-89% includes 50%), Khattar (handover declines from N = 5), SMART (1-10 scale; 399 of 407 analysed; 4 of 15 silent base prompts) per review-round4-C13 contrary_reviews (partial)

## Phase 10: Convergence (review-round5-C13)

- [X] T032 Replace 'merged, not yet gated' for MG-622 in C13-R3.argument_note with 'gated 2026-12-03' after checking the origin/main ledger (MG-622 state pass, gate 20261203T181655Z) per review-round5-C13 issue 6 (contradicts)
- [X] T033 Split the ReaLchords entropy drop in the contrary finding and C13-R3.argument_note (2.21 to 1.80 with distillation alone; 1.35-1.80 with reward RL) after re-reading Table 1 per review-round5-C13 issue 9 (partial)

## Phase 11: Convergence (RP-150 T014 OpenAlex rerun)

- [X] T034 Verify and merge MusicRL (Cideron et al., ICML 2024, arXiv 2402.04229; OpenAlex W4391632167 + DataCite; sha256 cf418918... of docs/pdf/2402.04229.pdf; Sec. 4.2, 4.4, 5.1, 5.2, App. B read) into C13-R3.contrary (direct audio, mixed, merged_from redteam-RP-150-T014), add RT3-14 to the redteam_response, extend argument_note (revision 8) and note, and add the screening-C13.csv row per redteam-C13 R3 missed_contrary (T014 rerun) (missing)
- [X] T035 Record the OpenAlex single-work identity (2026-12-04) for SMART, ReaLchords, rubric, MusicRLVR and Khattar merges (DataCite only before), add the Sequence Tutor OpenAlex ID (W2591984255), and record cache_file/source_url for the Gao, Sequence Tutor and Pan links (hash recomputed) per FR-005 identity rule and redteam-C13 openalex_rerun_t014 (partial)
