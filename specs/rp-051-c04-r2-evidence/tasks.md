# Tasks: Evidence C04-R2 (RP-051)

**Input**: specs/rp-051-c04-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed"; run after RP-050's writes (same file).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c04/r2/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c04/r2/ (never inside the repo)

## Phase 2: Foundational
- [X] T002 Re-read lit/C04.json and snapshot C04-R2 (text, revised_text, links MetaGPT/Self-collaboration/Whole-Song, contrary MAST/Tran and Kiela, removed_links, argument_note) to sk-c04/r2/pre.json

## Phase 3: User Story 1 - Evidence complete and verified (P1)
Goal: 4 candidates verified and merged as indirect links, or dropped with a logged reason; no-direct trail recorded.
Independent test: quickstart.md steps 1, 2 and 4.
- [X] T003 [P] [US1] Identity via Crossref (User-Agent `MidiGenesis-research/0.1`) for doi:10.1145/3672456 (Self-Planning, TOSEM), doi:10.18653/v1/2024.acl-long.269 (MapCoder, ACL 2024), doi:10.1145/3643757 (CodePlan, FSE 2024), doi:10.1109/icra57147.2024.10610676 (HMAS, ICRA 2024); link preprints 2303.06689, 2309.12499, 2309.15943 via OpenAlex (bearer header, key never printed); compare with lit/candidates/scout-llm/C04-R2.json; log each call in lit/search-log-C04.jsonl tagged "RP-051"
- [X] T004 [P] [US1] Recompute sha256: docs/pdf/arxiv-2303.06689.pdf = 75c03e2aaa0f837431890f270a86714ea018041992691d5e25846ef0a8998fd0; docs/pdf/acl-2024.acl-long.269.pdf = 71535d9f45f850403024b316059f68b56ead0ce55a35923080bd8e5ae6ed7432; docs/pdf/arxiv-2309.12499.pdf = 1c66e59351ba27e22fb2c6aeaa3bf4f35681f198a9c3c106f910e4290505315e; docs/pdf/arxiv-2309.15943.pdf = 16ceccc4e4f088d1764938253999b9481fd1dfb07478ed4b13b1e1b1aaa93adb
- [X] T005 [US1] Extract text with pdftotext to sk-c04/r2/ and read locators: Self-Planning Sec 4.1 Table 1-2; MapCoder Sec 6.1 Table 6, Table 8 (call count); CodePlan Abstract, Sec 5.1 Table 3, Sec 5.3; HMAS Sec IV-C Table I, Fig. 6. Correct findings if needed (<= 2 sentences, quotes < 15 words)
- [X] T006 [US1] Duplicate check against all C04-R2 links and contrary items in lit/C04.json
- [X] T007 [US1] Merge the verified works into C04-R2.links: keep every field, "directness": "indirect", "revision": 3, "merged_from": "scout-llm", "verified" {identity, hash_match, locator_read, date}; `limitations` names who wrote the plan (same model / planning agent / deterministic planner / central LLM planner) and MapCoder's mean call count
- [X] T008 [US1] If HMAS merged, set C04-R2.revised_text to end "...; whether this coordinates parallel music tracks is untested (one robotics study shows a shared plan helping concurrent agents)"; leave `text` unchanged
- [X] T009 [US1] Run at least 4 new music queries (research.md D3: 2 OpenAlex, 2 Crossref, optional OpenAlex `cites:` on ComposerX) for plan handoff between roles in LLM or symbolic music generation; log each in lit/search-log-C04.jsonl; screen hits at title/abstract level
- [X] T010 [US1] If a direct study is found, verify and merge it as in T003-T007; otherwise add C04-R2.no_direct_search {date, queries[>=6 over >=2 sources, including the 2 already logged], conclusion}
- [X] T011 [US1] For any candidate failing T003-T006, do not merge; record the reason for T013

## Phase 4: User Story 2 - Argument note follows from counted evidence (P1)
Independent test: quickstart.md step 3.
- [X] T012 [US2] Rewrite C04-R2.argument_note in lit/C04.json per research.md D5 (<= 4 sentences): code evidence for plan handoff (MetaGPT, Self-collaboration, merged Self-Planning/MapCoder/CodePlan); Whole-Song "by analogy", chord and accompaniment ILS only; concede MAST, Tran and Kiela and MapCoder's extra calls; no music test of role handoff; name only C04-R2 items

## Phase 5: Logging
- [X] T013 [US1] Append one screening row per candidate (4) plus rows for screened trail hits to lit/screening-C04.csv (claim_reason=C04-R2)
- [X] T014 [US1] Confirm every registry call of T003 and T009 has a line in lit/search-log-C04.jsonl

## Phase 6: Polish
- [X] T015 Run quickstart.md steps 1-6 and fix failures in the three lit files only
- [X] T016 Validate lit/C04.json parses; C04-R2 keeps its 3 counted links; status for the lead: "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003, T004 (parallel) → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013 → T014 → T015 → T016.
T009 can run in parallel with T003-T006 (different queries, log appends only).

## Implementation strategy
MVP = verified merges plus the no-direct trail (US1); then the note (US2).

## Phase 7: Convergence

- [X] T017 Correct MapCoder (doi:10.18653/v1/2024.acl-long.269) in lit/C04.json: 16.7 calls and 21.25k tokens average ChatGPT and GPT-4 over five benchmarks (Table 8); 16.7% is the average drop over ablation combinations that exclude planning (ChatGPT, HumanEval), planning alone about 12.5-15%, per FR-003 and review-round3 links (partial)
- [X] T018 Add to HMAS under C04-R2 that HMAS-1 stayed below the single central planner CMAS in all four tasks and that "significantly" is the authors' word (no test), per FR-003 and review-round3 links (partial)
- [X] T019 Rewrite C04-R2.argument_note (<= 4 sentences) with the MapCoder and HMAS corrections, per FR-006 and review-round3 argument_notes C04-R2 (partial)
- [X] T020 Adopt the reviewer's C04-R2 revised_text ("at extra inference cost"; central planner did better still) and log it in wording_log, per FR-010 and review-round3 claim_wording (partial)
- [X] T021 Add to Self-Planning's limitations that the ground-truth plans are derived from reference code, per review-round3 links (partial)

## Phase 8: Convergence

- [X] T022 Verify and merge into C04-R2.contrary (revision 3, merged_from "redteam-RP-141", music_domain false, sha256 checked against docs/pdf): Spark to Fire (arxiv:2603.04474; Table II, hub 100% vs leaf 9.7-15.9%), Valmeekam et al. (arxiv:2305.15771; GPT-4 about 12% executable plans), Robotouille (arxiv:2502.05227; GPT-4o ReAct 47% synchronous vs 11% asynchronous), PARTNR (arxiv:2411.00081; decentralized 3295 vs single 2519 steps); answer RT2-03, RT2-06, RT2-07, RT2-08 (c) per redteam audit R2 missed_contrary (missing)
- [X] T023 Verify and merge AECP (arxiv:2610.06481) into C04-R2.contrary with a mixed bearing: free-form teams below a single agent; harness-verified contracts +10.6% over Single at 46% more tokens; answer RT2-05 (c) per redteam audit R2 (missing)
- [X] T024 Add a CooperBench entry (arxiv:2601.13295, Sec 6: broken commitments, wrong expectations of partners) to C04-R2.contrary; answer RT2-04 (c) per redteam audit R2 (missing)
- [X] T025 Reword C04-R2.revised_text so it is true (lead rule 1): a plan helps only when it is valid and its adherence is checked; LLM plans are often invalid and planner errors propagate to every consumer; no study tests a plan coordinating parallel music tracks; log in wording_log; answer RT2-01 (b) per redteam proposed_wording C04-R2 (missing)
- [X] T026 Mark Whole-Song (arxiv:2405.09901) directness indirect with music_domain true (diffusion cascade over learned reductions, not a plan handed between LLM roles; authors' own latent metric; not melody rhythm); answer RT2-10 (b) and RT2-11 (b) per redteam audit R2 overstated_links/directness_disputes and lead rule 4 (missing)
- [X] T027 Rewrite C04-R2.argument_note (<= 4 sentences) with the conceded plan-validity, cascade and commitment evidence and the check-as-mechanism concession; answer RT2-02 (c), RT2-09 (c), RT2-13 (c) per redteam reasons C04-R2 (missing)
- [X] T028 Add C04-R2.redteam_response with one entry per finding RT2-01..RT2-13 (answer type and text; RT2-12 (c): HMAS's single-planner arm recorded as contrary bearing on the HMAS entry), per redteam-C04.json reasons C04-R2 (missing)
- [X] T029 Append screening rows (claim_reason C04-R2, full_text, include, "red team RP-141; verified") for the six merged works to lit/screening-C04.csv and one search-log line for the local verification (missing)

## Phase 9: Convergence

- [X] T030 Reword C04-R2.revised_text so it does not contradict Self-Planning (unchecked self-written plans 48.1% -> 60.3%; ground-truth plans 74.4% only its upper-bound arm): plans help, more when correct, at extra cost; shared across separate agents, free-form plans left teams below one agent and only harness-checked commitments helped (AECP); log in wording_log, per review-round4 claim_wording r2_revised_text and lead decision 4 (contradicts)
- [X] T031 Move AECP (arxiv:2610.06481) from C04-R2.contrary to C04-R2.links with a mixed bearing and the cost stated (0.471 -> 0.521, +10.6%, +28.2% over Team-Freedom, 46% more tokens; free-form teams below Single as counterevidence), per lead decision 2 and review-round4 links C04-R2 AECP (partial)
- [X] T032 Complete redteam_response RT2-01 and RT2-02 with a round-4 completion (plans help unchecked within one pipeline; the check matters when the plan is shared across agents), per review-round4 redteam_response_review (partial)
- [X] T033 Rewrite C04-R2.argument_note (<= 4 sentences): Self-Planning's main arm is model-written unchecked plans (ground-truth plans only the upper bound), AECP as support for checked shared plans, MAST with Fig. 1 figures, per review-round4 argument_notes C04-R2 (contradicts)
- [X] T034 Use one MAST figure set: change the C04-R2 MAST finding to Fig. 1 of v3 (inter-agent misalignment 32.3%; specification 44.2%, verification 23.5%), per review-round4 contrary_reviews C04-R2 MAST (partial)
- [X] T035 Add to Valmeekam (arxiv:2305.15771) that an external verifier in the loop improves plans (Abstract), and record the OpenAlex check of W7133237860 (NeurIPS 2023 record, DOI 10.52202/075280-3320, arXiv 2305.15771), per review-round4 contrary_reviews Valmeekam and lead (partial)
- [X] T036 Add to PARTNR limitations that the second agent is an LLM-controlled simulated human partner and 'centralized' means privileged access to the partner's intent, per review-round4 contrary_reviews PARTNR (partial)
- [X] T037 Add to Spark to Fire limitations that Table II covers two of six frameworks (CrewAI, LangGraph) and the seed is an adversarial falsehood, and fix the CooperBench C04-R2 locator to Sec 6 (taxonomy), per review-round4 contrary_reviews (partial)
- [X] T038 Append one search-log line for the round-4 local verification and the OpenAlex ID check, per logging rules (missing)

## Phase 10: Convergence

- [X] T039 Add source_url https://arxiv.org/pdf/2610.06481 to the AECP C04-R2 link only after fetching it and confirming its sha256 equals cache_sha256, per review-round5-C04 issue 1 (missing)
- [X] T040 Reword C04-R2.revised_text, argument_note and the revised_claim parenthesis: same plan in all AECP arms, free-form messaging below one agent, checked coordination helped, most with harness-checked commitments, test-gated central merges (Team-Integrator) about level; 'plans need validity and adherence checks, which add cost'; log previous wording, per review-round5-C04 issue 8 (contradicts)
- [X] T041 Prefix RT2-01.answer and RT2-02.answer with 'Superseded in round 4 (see round4_completion): ', per review-round5-C04 issue 13 (partial)
- [X] T042 Record C04-R2.round5_review_response with answer types, append a search-log line for the AECP URL/hash check, and confirm R2 counts 8/3 with every link full_text, per FR-008 and review-round5-C04 reasons C04-R2 (missing)

## Phase 11: Convergence

- [X] T043 Reword the AECP (arxiv:2610.06481) C04-R2 link bearing to 'with the same plan, free-form messaging left the team below one agent (Team-Freedom about 0.41, implied, vs 0.471); test-gated central merges about level (Team-Integrator about 0.48, implied)' after re-reading Sec 4.3 and 5.1, logging previous wording, per review-round6-C04 issue R6-1 and FR-006 (partial)
- [X] T044 Append the round-5 narrowing to RT2-01.round4_completion (same plan, free-form messaging below one agent; checked coordination helped, most with harness-checked commitments; test-gated merges about level), logging previous wording, per review-round6-C04 issue R6-2 (partial)
- [X] T045 Pin the AECP source_url to https://arxiv.org/pdf/2610.06481v2 only after fetching it and confirming its sha256 equals cache_sha256 (review's explicit instruction), record C04-R2.round6_review_response with answer types, append a search-log line, and confirm R2 counts 8/3 with every revision-3 link carrying source_url and full_text, per review-round6-C04 issue R6-4 and FR-005 (missing)
