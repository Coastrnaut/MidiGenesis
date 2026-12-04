# Tasks: Evidence C04-R3 (RP-052)

**Input**: specs/rp-052-c04-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed"; run after RP-051's writes (same file).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c04/r3/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c04/r3/ (never inside the repo)

## Phase 2: Foundational
- [X] T002 Re-read lit/C04.json and snapshot C04-R3 (links Olausson/Du/Stechly, contrary Huang/Smit/Wang, argument_note) to sk-c04/r3/pre.json

## Phase 3: User Story 1 - Candidates verified and sorted by bearing (P2)
Goal: 3 candidates verified and merged as indirect links stating the clause and method they add, or dropped.
Independent test: quickstart.md steps 1-2.
- [X] T003 [P] [US1] Identity via OpenAlex (bearer header, key never printed) for arXiv 2407.00215 (LLM Critics Help Catch LLM Bugs) and 2206.05802 (Self-critiquing models), checking for published versions; via Crossref (User-Agent `MidiGenesis-research/0.1`) for doi:10.1145/3654777.3676450 (Who Validates the Validators?, UIST 2024) with arXiv 2404.12272 as the read copy; compare with lit/candidates/scout-hci/C04-R3.json; log each call in lit/search-log-C04.jsonl tagged "RP-052"
- [X] T004 [P] [US1] Recompute sha256: docs/pdf/arxiv-2407.00215.pdf = dc44559c2d7c01c6500541c9909aaa28d2cea549d91b1be105b141e1464b258c; docs/pdf/arxiv-2206.05802.pdf = 8c63b209f0e1b4c7f5b53ef652b7112dec4a80d9423bd417261d789155dac64d; docs/pdf/arxiv-2404.12272.pdf = 878149396d6ff3e025295192dda661d09894284d6790a4775de70eddad963f05
- [X] T005 [US1] Extract text with pdftotext to sk-c04/r3/ and read locators: CriticGPT Sec 1 Fig 1, Sec 3.4; Self-critiquing Sec 1 Fig 1, Sec 3.4, Sec 5; EvalGen Sec 1, Sec 5.2.2, Sec 7. Note whether critic and generator are the same model. Correct findings if needed (<= 2 sentences, quotes < 15 words)
- [X] T006 [US1] Duplicate check against all C04-R3 links and contrary items in lit/C04.json
- [X] T007 [US1] Merge the verified works into C04-R3.links: keep every field, "directness": "indirect" (set for EvalGen, whose scout value is blank), "revision": 3, "merged_from": "scout-hci", "verified" {identity, hash_match, locator_read, date}; `entailment` says which clause it supports and `limitations` says the critic is read by a human (CriticGPT, Self-critiquing) or that evaluators were unaligned (EvalGen), and the method it adds
- [X] T008 [US1] If T005 shows a same-model critic helping without independent information, add it to C04-R3.contrary instead, with its bearing
- [X] T009 [US1] For any candidate failing T003-T006, do not merge; record the reason for T011

## Phase 4: User Story 2 - Argument note stays accurate (P2)
Independent test: quickstart.md step 3.
- [X] T010 [US2] Revise C04-R3.argument_note in lit/C04.json (<= 4 sentences, per research.md D4): keep Olausson/Stechly/Du entailment and the Huang/Smit/Wang concession; add the merged critics only if the 4-sentence limit holds; keep "no music critic study was found"

## Phase 5: Logging
- [X] T011 [US1] Append one screening row per candidate (3) to lit/screening-C04.csv (claim_reason=C04-R3)
- [X] T012 [US1] Confirm every T003 registry call has a line in lit/search-log-C04.jsonl

## Phase 6: Polish
- [X] T013 Run quickstart.md steps 1-5 and fix failures in the three lit files only
- [X] T014 Validate lit/C04.json parses; C04-R3 keeps 3 counted links and 1 direct; status: "implemented, awaiting re-review"; report the Olausson directness mismatch (code, labelled direct) to the lead

## Dependencies
T001 → T002 → T003, T004 (parallel) → T005 → T006 → T007/T008/T009 → T010 → T011 → T012 → T013 → T014.

## Implementation strategy
MVP = US1 (verified merges); then the note (US2).

## Phase 7: Convergence

- [X] T015 Correct EvalGen (doi:10.1145/3654777.3676450) in lit/C04.json: finding = measured results (Sec 5.2.2 alignment and coverage 49% to 73%; criteria drift in the user study), the "inherit" statement marked as the paper's premise; round-3 verdict partial (not countable); fill authors, year, venue, doi, openalex, url from Crossref/OpenAlex, per FR-003 and review-round3 links (partial)
- [X] T016 Add caveats: CriticGPT entailment (prompted ChatGPT also caught more inserted bugs than contractors, Fig. 1b; training adds on top); Self-critiquing (positive generator-critique gap: same-family self-critique helped refinement), per review-round3 links (partial)
- [X] T017 Add RoCo (doi:10.1109/icra57147.2024.10610855) to C04-R3.links as an indirect robotics analogue of a verifier that feeds back failure reasons (Sweep Floor tied; Pack Grocery and Arrange Cabinet within 1 SE; ablation arm has twice the episode budget), coordinated with RP-053, per review-round3 links C04-R4 RoCo (missing)
- [X] T018 Rewrite C04-R3.argument_note (<= 4 sentences): CriticGPT and Self-critiquing for the first clause with the ChatGPT Fig. 1b caveat; the same-model half rests on Huang, Stechly, Smit and Wang, and Saunders found same-family self-critique helped; EvalGen and RoCo as context; no music critic study, per FR-006 and review-round3 argument_notes C04-R3 (partial)

## Phase 8: Convergence

- [X] T019 Verify and merge into C04-R3.contrary (revision 3, merged_from "redteam-RP-141", music_domain false, sha256 checked): Zhang et al. (arxiv:2502.08788; no MAD method above 20% win rate vs CoT over 36 scenarios), Choi et al. (arxiv:2508.17536; majority voting explains most MAD gains), ReaLMistake (arxiv:2404.03602; strong LLMs detect LLM errors at low recall, Sec 4.1), Panickssery et al. (arxiv:2404.13076; self-preference tied to self-recognition), Xu et al. (doi:10.18653/v1/2024.acl-long.826; self-bias in six LLMs, amplified by self-refinement; external accurate feedback reduces it); answer RT3-03..RT3-07 (c) per redteam audit R3 missed_contrary (missing)
- [X] T020 Drop the "other agents' answers" arm from C04-R3.revised_text (lead rule 4) and narrow it to critics with a sound external signal or added capability, conceding low recall and self-preference of LLM judges; log in wording_log; answer RT3-01 (b) and RT3-02 (d) per redteam proposed_wording and must_answer C04-R3 (missing)
- [X] T021 Move Du et al. (arxiv:2305.14325) from C04-R3.links to removed_links keeping the entry, with the reason (only support for the dropped arm; several times more calls, not budget-matched); answer RT3-09 (d) and RT3-11 (d) per redteam audit R3 cherry_picking/overstated_links (missing)
- [X] T022 Narrow CriticGPT's entailment to trained critics (RLHF-trained for critique, assisting humans; MidiGenesis critics are general LLMs or deterministic analyzers); answer RT3-10 (b) per redteam audit R3 cherry_picking and lead rule 4 (missing)
- [X] T023 Cross-list MAST (arxiv:2503.13657, Fig. 1: task verification 23.5% of failures; incorrect 9.1%, no or incomplete 8.2%) in C04-R3.contrary; answer RT3-08 (c) per redteam audit R3 (missing)
- [X] T024 Rewrite C04-R3.argument_note (<= 4 sentences) for the narrowed reason and the conceded judge-bias, low-recall and voting evidence; state that LLM critic roles are not claimed to add anything beyond MidiGenesis's deterministic analyzers (untested); answer RT3-12 (c) per redteam reasons C04-R3 (missing)
- [X] T025 Add C04-R3.redteam_response with one entry per finding RT3-01..RT3-12, per redteam-C04.json reasons C04-R3 (missing)
- [X] T026 Append screening rows (claim_reason C04-R3, full_text, include, "red team RP-141; verified") for the five merged works to lit/screening-C04.csv and one search-log line for the local verification (missing)

## Phase 9: Convergence

- [X] T027 Reword C04-R3.revised_text to drop the unqualified "stronger or specially trained critic" arm: checks grounded in a sound external signal (Stechly; Olausson, whose stronger-model feedback was written from failing-test output), critics trained for critique helping human reviewers (CriticGPT), and LLM critics including stronger or different models at low recall (ReaLMistake); qualify Olausson's entailment and log in wording_log, per review-round4 claim_wording r3_revised_text and reasons C04-R3 (contradicts)
- [X] T028 Add Zhang et al.'s second finding (model heterogeneity consistently improves debate, Heter-MAD, Sec 4, Table 4) to the Zhang C04-R3 entry and mark its bearing mixed, per review-round4 contrary_reviews Zhang (partial)
- [X] T029 Complete redteam_response RT3-01 and RT3-12 with a round-4 completion, per review-round4 redteam_response_review (partial)
- [X] T030 Reword the MAST C04-R3 finding: verification 23.5% of failures (Fig. 1), including incorrect 9.1% and no or incomplete 8.2%; add that adding a high-level objective-verification step to ChatDev raised ProgramDev success by 15.6% (Sec 4), per review-round4 contrary_reviews MAST C04-R3 (partial)
- [X] T031 Add to the Du et al. removed entry and the R3 note that dropping the arm is conservative, not forced (heterogeneous models help debate, Zhang et al.), per review-round4 removals_review (partial)
- [X] T032 Rewrite C04-R3.argument_note (<= 4 sentences) with the Zhang heterogeneity counter-result, the MAST ChatDev verification result and the qualified critic arm, per review-round4 argument_notes C04-R3 (partial)
- [X] T033 Append one search-log line for the round-4 local verification, per logging rules (missing)

## Phase 10: Convergence

- [X] T034 Replace 'improved every MAD method' / 'debate among different models consistently helps' in the Zhang et al. (arxiv:2502.08788) finding, entailment, bearing and locator, C04-R3.argument_note, the Du et al. removed_links change and RT3-12 round4_completion with the Table 4 result (beat the average of the two single-model versions for all four MAD methods, the stronger version in three of four; AgentVerse-Heter 74.0 vs 75.7), after re-reading Sec 4.2 and Table 4, per review-round5-C04 issue 7 (contradicts)
- [X] T035 Record C04-R3.round5_review_response with answer types, wording_log entries and a search-log line, and confirm R3 counts 4/1, per FR-008 and review-round5-C04 reasons C04-R3 (missing)
