# Tasks: Evidence C11-R3 (RP-080)

**Input**: specs/rp-080-c11-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/reason-check.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" and after RP-079 (which may place CoIn in C11-R3.contrary).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c11/
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Ensure the scratch dir sk-c11/ exists (files prefixed rp-080-)

## Phase 2: Foundational
- [X] T002 Re-read lit/C11.json and save C11-R3's links, contrary keys and argument_note as sk-c11/rp-080-before.json; note whether RP-079 merged CoIn into C11-R3.contrary

## Phase 3: User Story 1 - The argument note claims no latency evidence (P1)
Goal: note states per-call cost records are needed, latency descriptive only, caveats conceded. Independent test: quickstart.md step 2.
- [X] T003 [US1] Compare C11-R3.argument_note in lit/C11.json with the round-2 verdict in lit/review-round2-C10-C11-C12-C14.json (cost, not latency; "latency is recorded descriptively"); record pass or the failing phrase in sk-c11/rp-080-note-check.md
- [X] T004 [US1] If CoIn is in C11-R3.contrary, add one clause conceding that provider-reported hidden reasoning tokens cannot be verified by the client (CoIn; Tran and Kiela), so cost records state their source; keep <= 4 sentences; set "argument_note_revision": 4. If CoIn is absent and T003 passed, leave the note unchanged
- [X] T005 [US1] Count sentences (<= 4); confirm every named work is in C11-R3.links or C11-R3.contrary and no latency claim is attributed to FrugalGPT, Kapoor et al. or Hybrid LLM

## Phase 4: User Story 2 - Empty candidate set and labels confirmed (P2)
Goal: logged empty candidate set; labels match the matrix. Independent test: quickstart.md steps 1-4.
- [X] T006 [P] [US2] List every lit/candidates/scout-*/ folder (8 folders) and confirm no file targets C11-R3; append a search-log line to lit/search-log-C11.jsonl `{"date","source":"local","query":"list candidates/scout-*/ for C11-R3","filters":"","returned":0,"examined":8,"notes":"...","rp":"RP-080"}`
- [X] T007 [P] [US2] Compare each C11-R3 link's `directness` in lit/C11.json with its claim-evidence-matrix.csv label (FrugalGPT direct, Kapoor direct, Hybrid LLM indirect); if any differs, write the review label to `directness` and keep the worker value in `directness_worker`; log the check with RP-080
- [X] T008 [P] [US2] Recompute sha256 of docs/pdf/arxiv-2305.05176.pdf, docs/pdf/arxiv-2407.01502.pdf, docs/pdf/arxiv-2404.14618.pdf and compare with `cache_sha256` (035ae8b9..., 1681013e..., c0ebc210...); a mismatch is logged and escalated to the lead, not silently fixed

## Phase 5: Polish
- [X] T009 Run quickstart.md steps 1-5 and fix any failure in the three lit files only
- [X] T010 Validate lit/C11.json parses; C11-R3 has 3 counted links and 2 direct; record the latency gap for the lead; status "implemented, awaiting re-review" if anything changed, otherwise "verified, no change"

## Dependencies
RP-079 done → T001 → T002 → T003 → T004 → T005; T006-T008 [P] after T002; T009 → T010 last.

## Parallel opportunities
- T006 (folder listing), T007 (labels) and T008 (hashes) are independent reads.

## Implementation strategy
MVP = US1 (note correctness). Then US2 confirmations, then polish. Writes limited to lit/C11.json,
lit/search-log-C11.jsonl, lit/screening-C11.csv; no git writes; `.specify/feature.json` untouched.

## Phase 6: Convergence
- [X] T011 Record the bounded latency search (>= 6 queries over OpenAlex and Crossref, tagged RP-080) in lit/search-log-C11.jsonl and screening rows for examined candidates, add a latency-scoped `no_direct_search` to C11-R3, and narrow C11-R3 `revised_text` and `argument_note` to cost records with latency descriptive only, per lead decision 2026-12-03 (2) superseding the spec's "no latency search" clarification (unrequested)
- [X] T012 Report status "implemented, awaiting re-review" regardless of change, per lead decision 2026-12-03 (3) superseding T010's "verified, no change" branch (contradicts)

## Phase 7: Convergence
- [X] T013 Verify Lumer et al. (arXiv 2601.06007) and Gu et al. (arXiv 2502.07776): identity via DataCite/Crossref (OpenAlex budget may be exhausted; record the source), cache the open-access PDFs in docs/pdf with sha256, read full-text locators; merge passing items into C11-R3.links as revision 3 with merged_from "rereview-RP-080", per lit/review-round3-C11.json missed_contrary and lead option (a) (missing)
- [X] T014 If both verify, restore C11-R3 revised_text to cost-and-latency records exposing trade-offs with the caveat that latency depends on provider cache state and load (option a); otherwise keep cost-only with "latency is recorded descriptively; the counted links do not measure it" (option b), per review-round3 claim_wording (contradicts)
- [X] T015 Remove the falsified latency no_direct_search on C11-R3 (replace or delete), log the wording change in C11.json wording_log, and rewrite the C11-R3 argument_note (latency clause; CoIn "argue", not "show"), per review-round3 no_direct_search_review and argument_notes C11-R3 (contradicts)
- [X] T016 Log identity calls, cache hashes and the RP-080 search shortcomings noted by the reviewer (per-page 15 above the limit of 10) in lit/search-log-C11.jsonl and screening rows tagged RP-080, per review-round3 no_direct_search_review (missing)

## Phase 8: Convergence
- [X] T017 Narrow C11-R3 revised_text: cost records expose cost-quality trade-offs within a stated configuration; latency shows the cheapest setting is not always the fastest (one preprint); latency depends on local runtime, weight precision and hardware and on provider cache state and load, so it is recorded with the stated configuration and reported cache counts, kept descriptive and not compared as a property of locality, per lit/review-round4-C11.json r3_revised_text_proposal and lit/redteam-C11.json C11-R3 must_answer (contradicts)
- [X] T018 Set Gu et al. review_verdict partial (cited qualifier for cache state only); add Lumer et al. caveats (TTFT 13-31% in Abstract vs 6-31% in Table 1; trade-off between cache strategies within one model; n = 40 per condition; industry preprint; load attribution by the authors); fill openalex W7123254368 and W4407425893; fix CoIn limitations to "argued, not shown", per review-round4 links and contrary_reviews (partial)
- [X] T019 Verify Rajesh et al. 2025 and Li et al. 2024 and add them to C11-R3.contrary (revision 3, merged_from "redteam-RP-148"); log the SSRN works (Vahidi 2026; Economic Integrity) as leads only, not merged, per redteam C11-R3 missed_contrary (missing)
- [X] T020 Rewrite the C11-R3 argument_note: the review's latency sentence, "Kapoor et al. 2024", "cost must be recorded" (not "per call" as entailed), Rajesh and Li conceded; record redteam_response, wording_log, search-log and screening rows tagged RP-080, per review-round4 argument_notes C11-R3 and redteam overstated_links (contradicts)

## Phase 9: Convergence
- [X] T021 Rewrite the Rajesh et al. bearing and the R3 note concession: runtimes also differ in weight format and PyTorch MPS ran at its 4 GB tensor cap, so speed differs up to about 30x across runtime and weight-format configurations (throughput only); drop "depends mainly on the runtime", per review-round5 contrary_reviews C11-R3 and argument_notes (contradicts)
- [X] T022 Add the Li et al. qualifier (4-bit loss negligible for basic tasks; emergent abilities need >= 13B at 4 bits, 8 bits below; trustworthiness >= 7B; dialogue 8 bits) and note wording "close to full precision at 4 bits for larger models but drops below 4 bits and for small models", per review-round5 (partial)
- [X] T023 Add answer_type codes (a-d) to every C11-R3 redteam_response item, per reconcile-brief answer-code legend (missing)

## Phase 10: Convergence
- [X] T024 Rajesh et al.: "the paper does not hold the weight format fixed across runtimes, which support different formats"; extend locator and verified.locator_read to setup (p. 2) and Table 1, per review-round6 contrary_reviews (partial)

## Phase 11: Convergence
- [X] T025 C11-R3 revised_text and argument_note: latency reports state the configuration and provider-reported cache counts, stay descriptive and compare only interleaved repeated runs; the build records per-call cost and cache counts but no per-call latency (include/midigenesis/ai/audit.h:40-57; include/midigenesis/ai/budget.h:97-110), per lit/review-round7-C11.json issue 3 (contradicts)
- [X] T026 Rajesh et al. finding: "the paper does not report which weight format each ranking figure used"; add the MLC ablation (about 210 tok/s AWQ 4-bit vs 190 tok/s FP16); align limitations, per review-round7 issue 8 (partial)
