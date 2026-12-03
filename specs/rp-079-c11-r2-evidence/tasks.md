# Tasks: Evidence C11-R2 (RP-079)

**Input**: specs/rp-079-c11-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" and after RP-078's writes to lit/C11.json.
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c11/
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Ensure the scratch dir sk-c11/ exists (shared with RP-078; files prefixed rp-079-)

## Phase 2: Foundational
- [X] T002 Re-read lit/C11.json and save C11-R2's links, contrary keys and argument_note, and C11-R3's contrary keys, as sk-c11/rp-079-before.json

## Phase 3: User Story 1 - Candidates verified and merged or dropped (P1)
Goal: Verma (and ReasonIF if it qualifies) in C11-R2.links, ToolBeHonest in C11-R2.contrary, CoIn in C11-R3.contrary, or each dropped with a logged reason.
Independent test: quickstart.md steps 1-2.
- [X] T003 [P] [US1] Resolve identity of Verma (arxiv:2610.33949, OpenAlex W7223812092): title, single author, year, venue; log calls to lit/search-log-C11.jsonl with `"rp":"RP-079"`
- [X] T004 [P] [US1] Resolve identity of ReasonIF via Crossref works/10.18653/v1/2026.findings-acl.1456 (User-Agent `MidiGenesis-research/0.1`) and the ACL Anthology page; log with RP-079
- [X] T005 [P] [US1] Resolve identity of CoIn via Crossref for both `10.18653/v1/2026.findings-emnlp.363` and the recorded `10.18653/2026.findings-emnlp.363`, and OpenAlex W4415020634; record the DOI exactly as resolved, or keep `version: "preprint"`, cite arXiv 2505.13778 and move the unresolved DOI to `doi_unresolved`; log with RP-079
- [X] T006 [P] [US1] Resolve identity of ToolBeHonest via Crossref works/10.18653/v1/2024.emnlp-main.637; fill `openalex` via OpenAlex (bearer header from openalex_key, never printed); log with RP-079
- [X] T007 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2610.33949.pdf, docs/pdf/acl-2026.findings-acl.1456.pdf, docs/pdf/arxiv-2505.13778.pdf, docs/pdf/acl-2024.emnlp-main.637.pdf and compare with `cache_sha256` (a14799a5..., 176ef94d..., 52d96500..., 6fff4d5e...)
- [X] T008 [US1] Extract the four PDFs' text to sk-c11/ and read the locators: Verma Sec 3.2 and Sec 4.1 Table 2; ReasonIF Abstract, Sec 4, Fig. 2 and word-limit rows (does it show per-model compliance differences?); CoIn Abstract, Sec 1, Sec 5; ToolBeHonest Sec 4 Table 2; correct findings that do not match (quotes < 15 words); record Verma's model versions as reported
- [X] T009 [US1] Duplicate check of all four against every C11 reason's links and contrary lists in lit/C11.json
- [X] T010 [US1] Assess directness under the C10-C12 definition: Verma expected "direct" (scout value kept if unchanged); ReasonIF "indirect"; changed values keep the scout's in `directness_scout`
- [X] T011 [US1] Re-read lit/C11.json, then append passing Verma (and ReasonIF only if T008 shows per-model differences; narrow its `entailment` to "declared or instructed limits are not uniformly followed across models", original in `entailment_scout`) to C11-R2.links with every candidate field, "revision": 3, "merged_from": "scout-llm", "music_domain": false, "verified" {..., by: "RP-079"}
- [X] T012 [US1] Append passing ToolBeHonest to C11-R2.contrary with "revision": 3, "merged_from": "scout-contra", "music_domain": false, "verified"
- [X] T013 [US1] Append passing CoIn to C11-R3.contrary (not C11-R2) with every candidate field, "revision": 3, "merged_from": "scout-llm", "target_reason_original": "C11-R2", "music_domain": false, "verified", and a `bearing` written from its finding (client cannot verify provider-reported hidden reasoning tokens)
- [X] T014 [US1] For any candidate failing T003-T009 (or ReasonIF failing the per-model condition): do not merge; record the reason for T017

## Phase 4: User Story 2 - Budget clause stated only as strongly as the evidence allows (P1)
Goal: C11-R2.argument_note, at most 4 sentences. Independent test: quickstart.md step 3.
- [X] T015 [US2] Rewrite C11-R2.argument_note in lit/C11.json per research.md D4: JSONSchemaBench, Chen, Gao (counted) and merged Verma entail per-provider and pinned-version checks; budget controls stay "documented, not measured" (Tran and Kiela, partial); concede that checks prevent unsupported requests, not weak answers (ToolBeHonest), that validation retries absorbed most of Verma's failures, and that some detected deviations were small in task terms (Gao); set "argument_note_revision": 4
- [X] T016 [US2] Count sentences (<= 4); confirm no budget statement cites ReasonIF, CoIn or any other non-measuring work; every named work is in C11-R2.links or C11-R2.contrary

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 4.
- [X] T017 [US3] Append one row per candidate to lit/screening-C11.csv (stage=full_text, decision include|exclude, reason starting "RP-079:", claim_reason = placement reason); CoIn's row also names "RP-080" and the reassignment
- [X] T018 [US3] Confirm every T003-T006 registry call has a line in lit/search-log-C11.jsonl tagged RP-079

## Phase 6: Polish
- [X] T019 Run quickstart.md steps 1-5 and fix any failure in the three lit files only
- [X] T020 Validate lit/C11.json parses; C11-R2 still has 3 counted links and 1 direct; status for the lead: "implemented, awaiting re-review"

## Dependencies
RP-078 done → T001 → T002 → T003..T007 [P] → T008 → T009 → T010 → T011..T014 → T015 → T016 → T017 → T018 → T019 → T020.
RP-080 (T-tasks touching C11-R3's note) runs after T013.

## Parallel opportunities
- T003-T006 (registry) and T007 (hashes) touch different resources.

## Implementation strategy
MVP = US1 (merge decisions). Then US2 note, US3 logs, polish. Writes limited to lit/C11.json,
lit/search-log-C11.jsonl, lit/screening-C11.csv; no git writes; `.specify/feature.json` untouched.

## Phase 7: Convergence
- [X] T021 Remove ReasonIF from C11-R2.links (fails the why test: reasoning-trace compliance of open models, not provider features); record the drop with its counterevidence "RIF raised GPT-OSS-20B from 0.11 to 0.27" in a screening row, per lit/review-round3-C11.json ReasonIF (weak) (contradicts)
- [X] T022 Correct Verma's failure-rate range to 3.5%-66.1% and add the author's caveat that per-model figures are unmatched in sampling (patterns, not a ranking) to its finding/limitations and to the C11-R2 argument_note; drop "pending re-review", per review-round3 Verma and argument_notes C11-R2 (partial)
- [X] T023 Reword ToolBeHonest's bearing in C11-R2.contrary as a qualifier (tool-use reliability differs several-fold and does not track size, so a passed feature check does not show the model can do the task), per review-round3 contrary ToolBeHonest (partial)
- [X] T024 Reword CoIn's finding in C11-R3.contrary as argued, not shown (94.7% detection on simulated inflation of DeepSeek-R1 traces with a trusted auditor), per review-round3 contrary CoIn (partial)
- [X] T025 Apply review directness labels in C11-R2 (Chen et al. and Gao et al. direct; old value in directness_worker) with lead_fix "directness per C11 rule (round-3 review)", per review-round3 totals.directness_changed (contradicts)
- [X] T026 Log the round-3 fixes for C11-R2 in lit/search-log-C11.jsonl and screening-C11.csv tagged RP-079, per lead message 2026-12-03 (missing)

## Phase 8: Convergence
- [X] T027 Concede in C11-R2 revised_text and argument_note that capability checks reduce rather than prevent unsupported requests, that checks are backed by empirical probes and output validation, and that silent serving failures (empty output returned as success) and identity substitution pass declaration-based checks, per lit/redteam-C11.json C11-R2 must_answer (contradicts)
- [X] T028 Add the declared-versus-empirical coverage half to the JSONSchemaBench finding (Definitions 5.1-5.2, Sec 5.2) and settle Chen et al. on one reading (served-behaviour change of the same named service) shared with R4, per redteam C11-R2 cherry_picking and overstated_links (partial)
- [X] T029 Verify and add Reddy 2026 and Zhang et al. CCS 2026 (MidiGenesis admits approved OpenAI-compatible HTTPS endpoints) to C11-R2.contrary, and receive Cai et al. from R1 with bearing "serving differences not verifiable from text outputs", revision 3, merged_from "redteam-RP-148", per redteam C11-R2 missed_contrary and review-round4 contrary_reviews (missing)
- [X] T030 Apply round-4 fixes: Verma "not attribute them to model capability alone" and the matched subset (Table A1); Gao et al. music_domain false, per lit/review-round4-C11.json (partial)
- [X] T031 Record redteam_response on C11-R2, wording_log entry, search-log and screening rows tagged RP-079 (missing)

## Phase 9: Convergence
- [X] T032 Reddy 2026 C11-R2 entry: add scope (one model, two providers, max_tokens 30-200, through OpenRouter, one snapshot; an existence example, not a rate) and that finish_reason "length" with nonzero completion tokens and empty content is an API-level signal; note says "one documented case", per review-round5 contrary_reviews C11-R2 and argument_notes (partial)
- [X] T033 Cai et al.: set target_reason C11-R2 (drop stale also_bears_on) and locator "Sec 4.1, Table 2; Sec 4.1.5, Fig. 3", per review-round5 contrary_reviews (partial)
- [X] T034 Zhang et al.: add CCS pages 4432-4446 and the authors' "consistent with" hedge; JSONSchemaBench: "primarily" due to timeouts, gap shown for open engines, closed engines offer fewer features with high compliance, per review-round5 links and contrary_reviews (partial)
- [X] T035 Add answer_type codes (a-d) to every C11-R2 redteam_response item, per reconcile-brief answer-code legend (missing)

## Phase 10: Convergence
- [X] T036 R2 revised_text: replace "which only validating each output can catch" with "which validating each output (or flagging finish_reason length with empty content) catches", per review-round6 claim_wording r2_revised_text (contradicts)

## Phase 11: Convergence
- [X] T037 Replace "pinned version" with "model version" in the Chen et al. limitations and the Gao et al. and Verma entailments of C11-R2, with wording_log entries, per lit/review-round7-C11.json issue 2 (contradicts)
- [X] T038 C11-R2 revised_text and argument_note: checks are made against provider-listed and documented capabilities and backed by output validation; empirical probes would add evidence but the build runs none (src/ai/provider.cpp:184-187; src/ai/claude_connect.cpp:175; src/ai/model_parameters.cpp:94-123), per review-round7 issue 4 (contradicts)
