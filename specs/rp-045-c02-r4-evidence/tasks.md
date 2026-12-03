# Tasks: Evidence C02-R4 (RP-045)

**Input**: specs/rp-045-c02-r4-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c02-r4-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in `sk-c02/`.

**Tests**: none requested. **Gate**: Phases 2+ start only after "proceed". No git writes. OpenAlex: bearer header from
the key file, never printed; at most 60 calls.

## Phase 1: Setup

- [X] T001 Snapshot reasons[C02-R4] to sk-c02/r4-before.json from lit/C02.json
- [X] T002 [P] List the 3 scout-llm candidates (key, cache_file, sha256, locator, proposed directness) in sk-c02/r4-candidates.txt from lit/candidates/scout-llm/C02-R4.json
- [X] T003 [P] Extract the earlier search-log lines whose purpose was a direct music study for this reason (for example the Dai 2026 searches) into sk-c02/r4-prior-queries.jsonl from lit/search-log-C02.jsonl

## Phase 2: Foundational

- [X] T004 Confirm "proceed", re-read the file, and check for duplicates of the 3 candidates against the C02-R4 links and contrary entries (Valmeekam 2305.15771 is a different study from 2310.08118) in lit/C02.json

## Phase 3: User Story 1 - feedback-half evidence verified and merged (P1)

Goal: Up to 3 verified indirect links are merged, each naming the half or halves it supports and its critic type.

Independent test: quickstart.md steps 1, 2 and 4.

- [X] T005 [P] [US1] Identity of arXiv 2310.08118 and arXiv 2405.20625 via OpenAlex and the arXiv listing (check for published versions); log it in lit/search-log-C02.jsonl
- [X] T006 [P] [US1] Identity of doi:10.52202/075280-3459 via Crossref (NeurIPS 2023 title, authors, pages) plus OpenAlex and arXiv 2305.14909; log it in lit/search-log-C02.jsonl
- [X] T007 [P] [US1] Compute the sha256 of docs/pdf/arxiv-2310.08118.pdf, docs/pdf/arxiv-2405.20625.pdf and docs/pdf/arxiv-2305.14909.pdf and compare it with 56495b52..., 972d77dc... and 4f0e4581... in sk-c02/r4-verify.json
- [X] T008 [US1] Read the Stechly locators (Sec 5.1 Table 1; Sec 5.2 Table 2; Sec 5.3 Table 3) and check the finding (55% vs 88% vs 40%; the LLM verifier accepted 38 of 45 invalid plans) and the counterevidence (binary feedback nearly as good). Record that it supports both halves, indirect, in sk-c02/r4-verify.json
- [X] T009 [US1] Read the LLM-Modulo locators (Sec 3-4, Table 1, Sec 4.1 ablations) and check the finding (4.4% to 20.6%; CoT, ReAct and Reflexion at 0-0.6%; subset critics at 1.1-2.8%). Identify which critics were rule-based and which model-based. Record that it supports the feedback half, indirect, in sk-c02/r4-verify.json
- [X] T010 [US1] Read the Guan locators (Sec 5.1 Table 1; Sec 5.2; Sec 5.3 Table) and check the finding (59 errors; validator and expert feedback corrected them; 48%/33% vs 15%/0%) and the counterevidence (GPT-3.5 failed to repair). Record that it supports the feedback half (the expert feedback part is human, not a validator, so note it), indirect, in sk-c02/r4-verify.json
- [X] T011 [US1] Merge the passing candidates into reasons[C02-R4].links with all scout fields, "revision": 3, "merged_from": "scout-llm", a verification block, "directness": "indirect" (scout override noted in verification.notes) and an entailment naming the half or halves supported and the critic type, in lit/C02.json
- [X] T012 [US1] Add 3 screening rows (claim_reason C02-R4; reason includes the directness override and the shared research group) to lit/screening-C02.csv

## Phase 4: User Story 2 - the no-direct search is shown (P1)

Independent test: quickstart.md step 1 (at least 6 queries, at least 2 sources).

- [X] T013 [US2] Run at least 3 new targeted queries (OpenAlex: "LLM symbolic music generation verifier feedback constraint"; OpenAlex: "large language model composition plan validation music theory checker"; Crossref: "language model music generation self-correction external feedback"), screen the hits by title and abstract, and log each query with notes "RP-045 no-direct search" in lit/search-log-C02.jsonl
- [X] T014 [US2] If a hit is a direct music study, apply T005-T012 to it. Otherwise write reasons[C02-R4].no_direct_search {queries: [{date, source, query, returned, outcome, log_ref}] (the new queries plus the prior targeted ones, at least 6 over at least 2 sources), conclusion, closest_work: Dai et al. 2026 arXiv 2607.11334, partial: the mechanism is not isolated and repair did not raise the independent check} in lit/C02.json

## Phase 5: User Story 3 - argument note concedes (P1)

Independent test: quickstart.md step 3.

- [X] T015 [US3] Rewrite reasons[C02-R4].argument_note in 4 sentences or fewer:
  1. First half: Valmeekam 2023 and Huang 2024, with Stechly provisional.
  2. Second half: Kamoi on external feedback, with LLM-Modulo and Guan provisional.
  3. Concede that Self-Refine helps on constrained generation and that self-correction works on verifiable tasks
     (Kamoi Sec 5.1).
  4. Concede the shared Kambhampati-group dependence and the lack of countable music evidence (Dai 2026 is partial).

  Edit lit/C02.json.
- [X] T016 [US3] Count the sentences and check that each named work is counted or merged here, in lit/C02.json

## Phase 6: Polish

- [X] T017 Validate the JSON parse, the CSV columns, the unchanged other reasons (against sk-c02/r4-before.json) and Dai 2026 still partial and in contrary, for lit/C02.json
- [X] T018 Run quickstart.md steps 1-4 and append results under "Results" in specs/rp-045-c02-r4-evidence/quickstart.md

## Dependencies

- Setup → Foundational ("proceed") → US1 and US2 (independent; both write lit/C02.json, so they run one after the
  other) → US3 → Polish.
- T005, T006 and T007 run in parallel; T008-T010 need T007.

## Implementation strategy

MVP is US1 plus US2. End state: "implemented, awaiting re-review", with the reason closed by a search trail if no direct
study is found.

## Implementation notes (2026-12-03, Phase B)

- All 3 scout-llm candidates verified (OpenAlex, Crossref; sha256 match in docs/pdf; locators read) and merged as indirect with "music_domain": false, "merged_from": "scout-llm", "revision": 3. The scout's "direct" label on arXiv 2310.08118 is overridden (Blocksworld). The shared Kambhampati group is conceded.
- Guan et al.: entailment separates the 56 factual errors fixed by human experts from VAL plan validation.
- T013/T014: 4 new queries. A music hit, StruSpec (doi:10.31224/7995, CC BY), was read and merged into links as direct (music_domain true, merged_from search-RP-045). DJustify (arXiv 2610.33434) was merged into contrary. Two hits were excluded.
- no_direct_search is a one-line string (lead decision) instead of the structured object planned in T014; the full trail is in the search log tagged RP-045.
- Dai 2026 unchanged (partial, direct label from the review; App. G entry still in contrary).
- Reviewer checklist checklists/evidence.md left open (lead decision).

## Phase 7: Convergence

- [X] T019 Lead: review the two merges found by the no-direct trail rather than by a scout (StruSpec in links, direct; DJustify in contrary), which take C02-R4 beyond the "up to 3 merged links" of SC-001, and confirm or drop them at re-review in lit/C02.json per SC-001 (unrequested)
- [X] T020 Lead: decide whether StruSpec (both arms verifier-gated; no self-critique arm) counts as direct for the "feedback improves" half only, and whether the no_direct_search line should then be retired, in lit/C02.json per SC-002 (partial)

Status: implemented, awaiting re-review.

## Phase 8: Convergence

- [X] T021 Rewrite reasons[C02-R4].argument_note with the reviewer's three fixes: four of the six non-music links come from one group (Kambhampati, ASU) and Kamoi partly restates Huang; Gundawar compares GPT-4-Turbo with critics against GPT-3.5-Turbo self-reflection, and its critics are the benchmark's own checks; StruSpec is counted and direct (drop "provisional") but tests localized vs generic verifier feedback with no self-check arm; add the DJustify ceiling (98% already renderable), in lit/C02.json per review-round3-C02 argument_notes[C02-R4] (contradicts)
- [X] T022 Add limitations: Gundawar (mismatched models; critics are the benchmark evaluator), Guan (no self-critique arm; VAL checks against an expert-corrected model), Valmeekam-Marquez (not independent of Valmeekam 2023), in lit/C02.json per review-round3-C02 links (partial)
- [X] T023 Extend the DJustify bearing with the ceiling point (98% renderable without the checker; gains shrink when base error is rare) in lit/C02.json per review-round3-C02 contrary_reviews[DJustify] (partial)
- [X] T024 Replace the no_direct_search line with the reviewer's text (one counted direct music link, StruSpec without a self-check arm; Dai 2026 partial; DJustify contrary; no music study compares an external validator with self-critique) in lit/C02.json per review-round3-C02 no_direct_search_review[C02-R4] (contradicts)
- [X] T025 Log the round-3 fixes (notes "RP-045 round-3 fix") in lit/search-log-C02.jsonl and update quickstart Results (missing)

## Phase 9: Convergence

- [X] T026 Answer the R4 verdict "concede": reword reasons[C02-R4].revised_text so it is true (validator catches errors more reliably than self-critique; self-critique fixes some; gain largely acceptance plus retries; validator detects only encoded omissions) and log it in wording_log, per redteam-C02.json (RP-139) reasons[R4].proposed_wording (contradicts)
- [X] T027 Concede in the R4 argument_note that self-critique raised valid plans from 40% to 55% in Valmeekam-Marquez 2023, per reasons[R4].audit.cherry_picking (contradicts)
- [X] T028 Verify and merge Stechly et al. 2025 (arXiv 2402.08115; resampling with a sound verifier matches feedback in Graph Coloring, not Blocksworld) into C02-R4 contrary as revision 3, merged_from "redteam-RP-139" (missing)
- [X] T029 Verify and merge Banayeeanzade et al. 2026 (arXiv 2612.02313; best-of-N beats iterative feedback at equal budget on hard problems) into C02-R4 contrary as revision 3 (missing)
- [X] T030 Verify and merge Lu et al. 2026 SIMMER (arXiv 2606.14574; up to 56% latent failures) into C02-R4 contrary as revision 3 (missing)
- [X] T031 Record reasons[C02-R4].redteam_response answering every R4 finding (one-group cluster, Gundawar, StruSpec, Self-Refine, music lint unevidenced) with a/b/c/d and the must_answer (budget-matched resampling; unencoded omissions); update no_direct_search if needed (missing)
- [X] T032 Log the reconciliation (notes "RP-045 red-team RP-139") in lit/search-log-C02.jsonl and update quickstart Results (missing)

## Phase 10: Convergence

- [X] T033 Relabel R4 links per the stated R4 directness rule (mechanism tested in LLM agents): Valmeekam 2023, Huang 2024, Valmeekam-Marquez 2023, Gundawar 2024 and Guan 2023 direct, Kamoi 2024 indirect (survey), lead_fix "directness per C02-R4 rule (round-4 review)", per lead decision 1 (contradicts)
- [X] T034 Set StruSpec access to exactly "full_text" and move the licence to a separate licence field, per review-round4-C02 reasons[C02-R4] and lead decision 2 (contradicts)
- [X] T035 Rewrite SIMMER finding, bearing and locator (self-verification by foresight cut latent failures 69-72% and Self-Refine cut total failures over 40% for frontier models; execution-feedback loops increased latent failures, Table 5) and concede it, per contrary_reviews[SIMMER] and lead decision 4 (contradicts)
- [X] T036 Fix Stechly (k=15 is call-matched: feedback beat resampling in Game of 24 36-38% vs 28%; matched only at k=25; self-critique lowered accuracy in 3 of 4 domains) and Banayeeanzade (oracle best-of-N on the evaluation tests; 10 hard of 40 problems; gpt-oss-120b), per contrary_reviews (partial)
- [X] T037 Rewrite C02-R4 revised_text per reason_tests[C02-R4].proposal (acceptance test with retries; GPT-4-era scope; frontier self-checks; encoded errors only) and update argument_note (contradicts)
- [X] T038 Update redteam_response R4-F3, F4, F5, F6/F7 and must_answer per redteam_response_review (partial)
- [X] T039 Log the reviewer's five music-resampling queries (3 Crossref, 2 arXiv) tagged RP-045, drop the unbacked red-team parenthesis from no_direct_search, and update quickstart Results, per no_direct_search_review (missing)

## Phase 11: Convergence

- [X] T040 Correct Stechly et al. (arxiv:2402.08115) finding, bearing and locator: detailed feedback (not binary 60%) beat resampling 68% in Blocksworld; timeout in Sec 5 (PDF pp.7-8); propagate to argument_note, redteam_response R4-F3 and must_answer, per review-round5-C02 W7 (contradicts)
- [X] T041 Fix SIMMER locator to 'Table 3 (PDF p.7); Sec 5.4 and Fig. 4 (PDF p.9)' and add the optional argument_note precision (latent and total failures; execution feedback nearly eliminated immediate failures), per review-round5-C02 W10, W8 (partial)
- [X] T042 Set music_domain true on the Dai et al. 2026 twelve-tone records (arxiv:2607.11334), per review-round5-C02 W11 (partial)
- [X] T043 Update stale redteam_response R4-F1, R4-F2, R4-F9 (concession in argument_note) and delete the copied Stechly sentence in R4-F7, per review-round5-C02 W9 (contradicts)
- [X] T044 Record a round-5 review_response on C02-R4, wording_log entries and search-log note "RP-045 round-5 fix"; update quickstart Results (missing)

Note (round 5): results recorded in research.md (the round-5 brief limits writes to tasks.md, research.md and trace.md, so quickstart.md was left unchanged).
