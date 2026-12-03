# Tasks: Evidence C11-R4 (RP-081)

**Input**: specs/rp-081-c11-r4-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/reason-check.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" and after RP-078..RP-080's writes to lit/C11.json.
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c11/
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Ensure the scratch dir sk-c11/ exists (files prefixed rp-081-)

## Phase 2: Foundational
- [X] T002 Re-read lit/C11.json and save C11-R4's links (with `directness`), contrary keys and argument_note as sk-c11/rp-081-before.json

## Phase 3: User Story 1 - Directness labels match the review (P1)
Goal: StableToolBench and Tam et al. "indirect", Chen et al. "direct". Independent test: quickstart.md steps 1-2.
- [X] T003 [US1] Read the C11-R4 rows of claim-evidence-matrix.csv (label and reviewer column) and record the expected labels in sk-c11/rp-081-labels.md
- [X] T004 [US1] In lit/C11.json C11-R4.links, for each link whose `directness` differs from the matrix label: move the old value to `directness_worker`, write the matrix label to `directness`, and add `change`: "directness set to review label (standing lead decision, RP-081)"; leave Chen et al. unchanged
- [X] T005 [P] [US1] Recompute sha256 of docs/pdf/acl-2024.findings-acl.664.pdf, docs/pdf/arxiv-2307.09009.pdf, docs/pdf/arxiv-2408.02442.pdf and compare with `cache_sha256` (b74e974d..., 7b77f272..., 172930a8...); if Tam et al.'s matches, add `cache_file`: "arxiv-2408.02442.pdf"; a mismatch is logged and escalated, not fixed
- [X] T006 [US1] Append a screening note row to lit/screening-C11.csv for StableToolBench: reason "RP-081: review label indirect kept; may qualify as direct under the C10-C12 definition, for lead re-review", claim_reason=C11-R4

## Phase 4: User Story 2 - Argument note follows and concedes its limits (P1)
Goal: note <= 4 sentences, concedes Atil et al. and Cemri et al., Tam et al. used only for its locator finding. Independent test: quickstart.md step 4.
- [X] T007 [US2] Read Tam et al. Sec 5.3 / Table 3 in the extracted text of docs/pdf/arxiv-2408.02442.pdf and check the note's Tam clause ("separate parsing errors from accuracy effects") matches; confirm no Tam effect size is cited
- [X] T008 [US2] If T007 or the concession check fails, rewrite C11-R4.argument_note in lit/C11.json (<= 4 sentences; StableToolBench, Chen et al., Tam et al. entail the reason; concede Atil et al. and Cemri et al.) and set "argument_note_revision": 4; otherwise leave it unchanged and log "verified"

## Phase 5: User Story 3 - Empty candidate set logged (P2)
Independent test: quickstart.md step 5.
- [X] T009 [P] [US3] List every lit/candidates/scout-*/ folder and confirm no file targets C11-R4; append to lit/search-log-C11.jsonl `{"date","source":"local","query":"list candidates/scout-*/ for C11-R4","filters":"","returned":0,"examined":8,"notes":"...","rp":"RP-081"}` and one line for the label reconciliation

## Phase 6: Polish
- [X] T010 Run quickstart.md steps 1-5 and fix any failure in the three lit files only
- [X] T011 Validate lit/C11.json parses; C11-R4 has 3 counted links and 1 direct; status for the lead: "implemented, awaiting re-review"

## Dependencies
RP-080 done → T001 → T002 → T003 → T004 → T006; T005 [P] after T002; T007 → T008; T009 [P] after T002; T010 → T011 last.

## Parallel opportunities
- T005 (hashes) and T009 (folder listing) are independent reads.

## Implementation strategy
MVP = US1 (labels). Then US2 note check, US3 log, polish. Writes limited to lit/C11.json, lit/search-log-C11.jsonl,
lit/screening-C11.csv; no git writes; `.specify/feature.json` untouched.

## Phase 7: Convergence
- [X] T012 Apply the round-3 review labels in C11-R4 (StableToolBench and Tam et al. direct; keep the prior value in directness_worker) with lead_fix "directness per C11 rule (round-3 review)", superseding the RP-081 round-2 relabel, per lit/review-round3-C11.json totals.directness_changed (contradicts)
- [X] T013 Verify HAL Sec 4.2 finding 7 (environmental barriers in about 40% of failed tasks) and App. A3 hurdle 5 (silent rate-limit errors scored as wrong answers) in docs/pdf/arxiv-2510.11977.pdf; if they hold, add HAL to C11-R4.links as revision 3 with merged_from "rereview-RP-081", direct, verified, per review-round3 claim_wording.r4_candidate (missing)
- [X] T014 Update the C11-R4 argument_note only if HAL is merged (add it as a provider-side example, <= 4 sentences), and log the round-3 fixes in lit/search-log-C11.jsonl and screening-C11.csv tagged RP-081, per review-round3 argument_notes C11-R4 (partial)

## Phase 8: Convergence
- [X] T015 Concede in C11-R4 revised_text and argument_note that format adherence is partly a model capability (report format failures both separately and inside model results) and that empty or truncated responses returned as success are checked explicitly, per lit/redteam-C11.json C11-R4 must_answer (contradicts)
- [X] T016 Resolve the double use of Chen et al. (one reading shared with R2: a served-behaviour change whose format part is shown both ways); mark Tam et al. partial with its entailment limited to separate parse-error counting, per redteam C11-R4 cherry_picking and overstated_links (contradicts)
- [X] T017 Verify and add Reddy 2026, Fraile Navarro et al. 2026 and Who&When (Zhang et al. 2025) to C11-R4.contrary (revision 3, merged_from "redteam-RP-148"); note Cemri et al.'s supportive kappa 0.88, per redteam C11-R4 missed_contrary (missing)
- [X] T018 Apply round-4 HAL R4 fixes (limitations "encountered", hurdle 5 an experience report; note "encountered" and "reports"); record redteam_response, wording_log, search-log and screening rows tagged RP-081, per review-round4 links and argument_notes C11-R4 (partial)

## Phase 9: Convergence
- [X] T019 Rewrite the Reddy 2026 C11-R4 bearing (an empty response fails MGL parsing and would be booked as a model format failure; finish_reason "length" is returned) and classify empty or truncated success with nonzero completion tokens as a provider failure in revised_text and note, per review-round5 contrary_reviews C11-R4 and claim_wording r4_revised_text (contradicts)
- [X] T020 Align Tam et al. with the round-5 partial verdict (review_verdict partial; R4 3 countable, 3 direct) and the R4 note, per review-round5 links C11-R4 (partial)
- [X] T021 Fraile Navarro et al.: bearing = sign of a format's effect on accuracy depends on the model (not adherence), directness indirect; Who&When: openalex W6948524426, remove "not in OpenAlex", directness indirect, per review-round5 contrary_reviews (partial)
- [X] T022 Add answer_type codes (a-d) to every C11-R4 redteam_response item, per reconcile-brief answer-code legend (missing)

## Phase 10: Convergence
- [X] T023 Recode the Tam et al. redteam_response item answer_type from d to c (Tam stays as a partial link), per review-round6 redteam_answer_types (contradicts)

## Phase 11: Convergence
- [X] T024 C11-R4 revised_text and argument_note: empty output at the output limit is typed as an output-limit failure (response.truncated, raise the limit; src/ai/resilience.cpp:95-99, 148-156) and truncated replies are not parsed (structured.cpp:372-373); the infrastructure/format/task categories are the analysis rule, per lit/review-round7-C11.json issue 5 (contradicts)
- [X] T025 Atil et al. record: also_bears_on ["C11-R1"], locator "Abstract; Sec 7.1, Fig. 1, Table 2", cache_file, cache_sha256 (recomputed), source_url, openalex W4402385990, verified block, per review-round7 issue 7 (partial)
