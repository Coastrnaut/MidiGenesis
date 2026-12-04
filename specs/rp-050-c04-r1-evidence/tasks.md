# Tasks: Evidence C04-R1 (RP-050)

**Input**: specs/rp-050-c04-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C04.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c04/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c04/r1/ for extracted PDF text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 After "proceed", re-read lit/C04.json and save a snapshot of C04-R1 (links: ComposerX, ChatDev, Self-collaboration, SPP; contrary: CoComposer, Tran and Kiela; argument_note) to sk-c04/r1/pre.json

## Phase 3: User Story 1 - Evidence complete and verified (P1)
Goal: each of the 7 distinct works verified and merged by bearing, or dropped with a logged reason.
Independent test: quickstart.md steps 1-3.
- [X] T003 [P] [US1] Identity via Crossref (User-Agent `MidiGenesis-research/0.1`) for doi:10.1145/3491102.3517582 (AI Chains, CHI 2022), doi:10.1145/3313831.3376739 (Novice-AI Music Co-Creation, CHI 2020), doi:10.18653/v1/2024.findings-emnlp.888 (Personas); compare title, authors, year, venue with lit/candidates/scout-hci/C04-R1.json and lit/candidates/scout-llm/C04-R1.json; one log line each in lit/search-log-C04.jsonl tagged "RP-050"
- [X] T004 [P] [US1] Identity via OpenAlex (bearer header from C:/GIT/MidiGenesis/openalex_key, never printed) for arXiv 2010.05388 (AI Song Contest), 2308.10848 (AgentVerse), 2512.08296 (Scaling Agent Systems), 2505.18286 (Single-or-Multi), 2110.01691 (AI Chains preprint); note any published version; log each call in lit/search-log-C04.jsonl
- [X] T005 [P] [US1] Recompute sha256 of the cached PDFs and compare: docs/pdf/arxiv-2110.01691.pdf = f3d6154c002ff00cca3478f722eebd14ed41536d478c8927d19d9dbd127f1872; docs/pdf/arxiv-2010.05388.pdf = 1940e58d90c5d0415dfa4f60f8f721687a7c6420b21a579b3794c66048f24d76; docs/pdf/louie2020-chi-cococo-authorcopy.pdf = 2e1a76eed83c88abb69cd060da2348877ef32a124d6d84807a82779d4676050c; docs/pdf/acl-2024.findings-emnlp.888.pdf = ede79cf0b08ebbba4a05dc7eb88d28f6f75688c3ea67f1d6bd8ad4e002c75589; docs/pdf/arxiv-2308.10848.pdf = 813320d58bd598428de4f2bba0c742f2ce305cdcda78537e6376e20543444397; docs/pdf/arxiv-2512.08296.pdf = 028f329010d95143915db8db6ce1ad26a4e844b66e4abd6b36fdb39651aff7fd; docs/pdf/arxiv-2505.18286.pdf = fed3e435fdc5de369cfeeaeace82e0c07a96e4e8fcea7f820f828716364c616b
- [X] T006 [US1] Extract text with pdftotext into sk-c04/r1/ and read each locator: AI Chains Sec 5.2 (p10); AI Song Contest Abstract, Sec 4.1-4.2, Table 1; Novice-AI quantitative findings and "Building Up, Bit-by-Bit" (p7); Personas Sec 4 Fig 4, Sec 7.2; AgentVerse Sec 3.1 Table 1; Scaling Agent Systems Sec 4.1-4.2 (matched budgets, PlanCraft, Workbench, finance); Single-or-Multi Sec 3.2-3.3 Tables 2-3. Correct findings if needed (<= 2 sentences, quotes < 15 words)
- [X] T007 [US1] Duplicate check of every work_key, DOI and arXiv ID against all C04-R1 links and contrary items in lit/C04.json
- [X] T008 [US1] Merge into C04-R1.links (directness "indirect", limitations stating human partitioning or role-prompt scope) the verified AI Chains, AI Song Contest, Novice-AI Music Co-Creation and AgentVerse: keep every candidate field, set "revision": 3, "merged_from": "scout-hci" or "scout-llm", add "verified" {identity, hash_match, locator_read, date}
- [X] T009 [US1] Merge into C04-R1.contrary the verified Scaling Agent Systems and Single-or-Multi (keep the scout-contra entry, "merged_from": "scout-contra", "also_offered_by": "scout-llm") and Personas ("merged_from": "scout-llm"), each with a `bearing` field; no work in both lists
- [X] T010 [US1] For any candidate failing T003-T007, do not merge; record the reason for T013

## Phase 4: User Story 2 - Argument note follows from counted evidence (P1)
Goal: C04-R1.argument_note, at most 4 sentences, SPP fix applied, strongest contrary conceded.
Independent test: quickstart.md step 4.
- [X] T011 [US2] Rewrite C04-R1.argument_note in lit/C04.json per research.md D5: joint entailment (ComposerX, ChatDev, Self-collaboration, SPP; merged AI Chains and music co-creation as analogues); SPP "without extra agents or calls" with longer generations; concede Tran and Kiela, Scaling Agent Systems (gains only on decomposable tasks), Single-or-Multi (gains shrink with stronger models at 4-220x tokens) and CoComposer; conclude role prompts partition tasks, separate agents not shown better at matched budget
- [X] T012 [US2] Check the note names only C04-R1 links or contrary items and has <= 4 sentences

## Phase 5: Logging (P1, part of FR-005)
- [X] T013 [US1] Append one screening row per distinct work (7) to lit/screening-C04.csv: stage=full_text, decision include|exclude, reason, claim_reason=C04-R1
- [X] T014 [US1] Confirm every T003-T004 registry call has a line in lit/search-log-C04.jsonl

## Phase 6: Polish
- [X] T015 Run quickstart.md steps 1-6 and fix any failure in the three lit files only
- [X] T016 Validate lit/C04.json parses, C04-R1 still has its 4 counted links and 1 direct; status for the lead: "implemented, awaiting re-review"; report the ComposerX directness mismatch (direct in C04.json, indirect in the matrix)

## Dependencies
T001 → T002 → T003, T004, T005 (parallel) → T006 → T007 → T008/T009/T010 → T011 → T012 → T013 → T014 → T015 → T016.
US2 depends on US1's merge decisions. Sibling features RP-051..RP-053 edit other reasons of lit/C04.json: run their
write steps sequentially, re-reading the file before each write.

## Implementation strategy
MVP = US1 (verified merges); then the note (US2); logging and polish close the feature.

## Phase 7: Convergence

- [X] T017 Rewrite C04-R1.argument_note in lit/C04.json (<= 4 sentences): add Kim et al.'s mean -0.3% (95% CI -58.7% to +77.2%) over 260 configurations matched in reasoning budget (it varies coordination topology, not role specialization); demote AgentVerse to context; replace "people do better" with the reviewer's AI Chains / AI Song Contest (hand stitching) / Cococo-bundle wording; keep the final sentence, per FR-006 and review-round3 argument_notes C04-R1 (partial)
- [X] T018 Fix the Kim et al. contrary entry (arxiv:2512.08296): bearing about multi-agent coordination, not role partitioning; overall mean -0.3% with CI; "matched" = reasoning tokens, total-token overhead 1.6-6.2x; record the round-3 review, per FR-004 and review-round3 contrary_reviews (partial)
- [X] T019 Correct the AgentVerse finding (GPT-3.5 Solo below CoT on FED 81.1 vs 81.6; GPT-4 Group tied CoT on MGSM 95.2) and set its round-3 verdict to partial (not countable), per FR-003 and review-round3 links (partial)
- [X] T020 Fix the Cococo entailment (tool bundle, partitioning only qualitative), add the AI Song Contest coordination cost (no global context, parts stitched by hand), and add "compared with published ChatGPT numbers" to Single-or-Multi, per review-round3 links/contrary (partial)
- [X] T021 Adopt the reviewer's C04-R1 revised_text and revised_claim sentence (two budget-matched studies) in lit/C04.json and log both in wording_log, per review-round3 claim_wording (missing)

## Phase 8: Convergence

- [X] T022 Verify CooperBench (arxiv:2601.13295; sha256 70e02f3c..., Abstract, Sec 4 Fig. 4: Coop about 30% below Solo at the same workload, about 50% for GPT-5/Claude Sonnet 4.5/MiniMax M2) and merge it into C04-R1.contrary as revision 3, merged_from "redteam-RP-141", music_domain false; answer RT1-03 (c) per redteam-C04.json audit R1 missed_contrary (missing)
- [X] T023 Verify OneFlow (arxiv:2601.12307; seven benchmarks, GPT-4o-mini executor; one agent executing the same homogeneous workflow matches it at lower cost, Tables 1-2) and merge into C04-R1.contrary; answer RT1-04 (c) per redteam audit R1 (missing)
- [X] T024 Verify the single-agent code review study (arxiv:2611.23283; Sec 4.1-4.3: SA comparable or better than quality-dimension MA systems; tokens 1,610 vs 47,222 and 3,667 vs 35,031 on RCG) and merge into C04-R1.contrary; answer RT1-05 (c) per redteam audit R1 (missing)
- [X] T025 Add C04-R1.redteam_response with one entry per finding RT1-01..RT1-12 (finding, answer type a/b/c/d, answer text, evidence keys): RT1-01 (b) narrowed revised_text; RT1-02 (c) one agent following the same partition is the untested baseline; RT1-06 (c) Zhang merged under C04-R3 (RP-052); RT1-08 (c) ComposerX and CoComposer side by side in revised_claim and node, per redteam-C04.json reasons C04-R1 (missing)
- [X] T026 Narrow C04-R1.revised_text to the red-team wording adapted to counted evidence (SPP only for GPT-4; same partition by one agent matches separate agents at lower cost, OneFlow; splitting at the same workload lowered success, CooperBench) and log it in wording_log; answer RT1-01 (b) per redteam proposed_wording C04-R1 (missing)
- [X] T027 Rewrite C04-R1.argument_note (<= 4 sentences): SPP "GPT-4 only" (RT1-07 b), AI Song Contest/Cococo as human-steered modular control rather than role prompts (RT1-09 b), concede CooperBench/OneFlow/SA code review/Zhang, per redteam audit R1 cherry_picking and overstated_links (missing)
- [X] T028 Add a directness_note to SPP (doi:10.18653/v1/2024.naacl-long.15): direct for single-call role prompts, not separate agents, effect only in GPT-4 (Sec 3.4); answer RT1-11 (b) per redteam audit R1 directness_disputes (missing)
- [X] T029 Narrow the AI Song Contest and Cococo entailments to "modular parts are more controllable for people (human-steered trained models), not role prompts or agents"; answer RT1-09 (b) per redteam audit R1 overstated_links (missing)
- [X] T030 Move AgentVerse (arxiv:2308.10848) from C04-R1.links to removed_links keeping the entry and its round-3 verdict; answer RT1-10 (d) per redteam audit R1 overstated_links (missing)
- [X] T031 Replace revised_claim with the red-team proposed claim wording adapted to verified evidence (every budget- or workload-matched comparison found matched or favoured one agent; CooperBench about 30% lower success at matched workload; single GPT-4o above ComposerX; untested hypothesis with contrary priors; NP-Bench 9 scripted scenarios, one author; declared scopes reduce spatial, not semantic, conflicts) and log it with any rejected parts in wording_log; answer RT1-12 (b), CL-01 (c), CL-02 (c), CL-03 (b) per redteam claim_verdict, strongest_counterargument, proposed_claim_wording (missing)
- [X] T032 Append screening rows (claim_reason C04-R1, stage full_text, decision include, reason "red team RP-141; verified") for CooperBench, OneFlow and 2611.23283 to lit/screening-C04.csv and one search-log line recording the local verification (no registry call) per FR logging rules (missing)

## Phase 9: Convergence

- [X] T033 Restructure C04 revised_claim per lead decision 1: surviving mechanisms (role partition, checked plans, sound-signal critics, declared scopes for spatial conflicts) as the head, the matched-budget concession as qualifier; drop "every comparison found"; say most matched comparisons found parity or loss (Kim et al. mean -0.3%, 95% CI -58.7..+77.2%, task-dependent: Finance +80.8%, PlanCraft -39..-70%) while one workload-matched study (AECP) found +10.6% at 46% more tokens; log in wording_log; answer RT1-12 and CL-03 fully, per review-round4 claim_wording and because_tests (contradicts)
- [X] T034 Set ComposerX (doi:10.5281/zenodo.14877425) directness direct with lead_fix "directness per C04 rule (lead decision 3, review-round4)", and state its listener preference (0.57-0.77 over four single-agent prompting baselines, Fig. 4) beside CoComposer's single GPT-4o margin (0.12-0.20 on a 10-point aesthetics predictor, Table 2, no variance, below CoComposer on PC) in the claim, R1 argument_note and the CoComposer finding; answer RT1-08 fully, per review-round4 argument_notes C04-R1 (partial)
- [X] T035 Complete redteam_response RT1-08, RT1-12 and CL-03 with a round-4 completion (answer text and evidence keys), per review-round4 redteam_response_review (partial)
- [X] T036 Rewrite the top-level counterargument without "every ... comparison found": most matched comparisons tie or favour one agent, AECP is the exception, per review-round4 claim_wording (partial)
- [X] T037 Fix the CooperBench C04-R1 finding: the Coop drop is significant for every model except Qwen3-30B-A3B-Instruct-2507, poor in both settings (Fig. 4 caption), per review-round4 contrary_reviews C04-R1 CooperBench (partial)
- [X] T038 Add to OneFlow limitations: closed-model costs are simulated ideal KV-cache costs from final message lists (Sec 4.1; only Qwen-3 8B measured), and AFlow run by one agent was 0.7-3.7 points lower on four of six benchmarks (Table 1, HotpotQA 68.4 vs 72.1), per review-round4 contrary_reviews OneFlow (partial)
- [X] T039 Add to the single-agent code review (arxiv:2611.23283) limitations that quality comes from LLM judges correlating 0.395-0.684 with two human annotators (Sec 3.3), per review-round4 contrary_reviews (partial)
- [X] T040 Rewrite C04-R1.argument_note (<= 4 sentences) with both music contrasts and "most matched comparisons" wording, and append one search-log line for the round-4 local verification (no registry call), per review-round4 argument_notes C04-R1 and logging rules (missing)

## Phase 10: Convergence

- [X] T041 Move Kim et al. out of the parity-or-loss list in C04-R1.argument_note and name it a conditional exception beside AECP (gains only on decomposable tasks, Finance +80.8%; losses on planning, PlanCraft -39% to -70%), per review-round5-C04 issue 6 and FR-006 (contradicts)
- [X] T042 Replace sentence 2 of revised_claim with claim_wording.proposed_revised_claim_sentence_2 and the counterargument passage with claim_wording.counterargument_fix (code review not budget-matched; Kim et al. and AECP as exceptions), logging previous wording, per review-round5-C04 issues 3 and 5 (contradicts)
- [X] T043 Reword the OneFlow (arxiv:2601.12307) finding to 'about the workflow's performance' with OneFlow equal or higher on all six Table 1 columns and AFlow 0.7-3.7 points lower on four of six, after re-reading Table 1, per review-round5-C04 issue 10 (partial)
- [X] T044 Drop '10-point' for CoComposer (arxiv:2509.00132) in the finding, revised_claim, R1 argument_note and RT1-08 round4_completion and attribute the scale to AudioBox-Aesthetics (Tjandra et al. 2025); add n = 20 prompts and the GPT-4o vs GPT-4-Turbo backbone to limitations; add cache_sha256 and cache_file after recomputing the hash, per review-round5-C04 issue 11 (partial)
- [X] T045 Add 'significantly' to the CooperBench C04-R1 contrary finding (Fig. 4 caption exception is about significance), per review-round5-C04 issue 12 (partial)
- [X] T046 Prefix RT1-08.answer with 'Superseded in round 4 (see round4_completion): ', per review-round5-C04 issue 13 and redteam_response_review (partial)
- [X] T047 Replace the ComposerX (doi:10.5281/zenodo.14877425) 'not compared page by page' limitation after checking Sec 3.3 preference scores and the 26k tokens in both the arXiv v2 and ISMIR copies, per review-round5-C04 issue 14 (partial)
- [X] T048 Record C04-R1.round5_review_response (finding, response, action, answer_type) for every round-5 issue touching R1 and the claim-level round5_review_response, add wording_log entries with previous text, append one search-log line for the local round-5 verification, and confirm R1 counts 7/2 with every link full_text, per FR-005/FR-008 and review-round5-C04 reasons (missing)

## Phase 11: Convergence

- [X] T049 Merge the doubled AudioBox-Aesthetics mention in the CoComposer (arxiv:2509.00132) C04-R1 contrary finding to 'on all four dimensions of the AudioBox-Aesthetics predictor (Tjandra et al. 2025) by 0.12-0.20 points over 20 prompts' after re-reading Sec 3, log previous wording, record C04-R1.round6_review_response and the claim-level round6_review_response (R6-5 lead action; openalex identity of W7220709587 and W7125231248 verified 2026-12-04, all fields match), and confirm R1 counts 7/2, per review-round6-C04 issue R6-3 and FR-005 (partial)
