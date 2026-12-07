---

description: "Task list for RP-056 Evidence C05-R3"
---

# Tasks: Evidence C05-R3 (validation rejects invalid proposals)

**Input**: Design documents from `specs/rp-056-c05-r3-evidence/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/c05-r3-merge.md, quickstart.md

**Tests**: No automated tests requested; validation is the quickstart checks (T014).

**Organization**: by user story. `SCRATCH` =
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c05/`.
Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-056-c05-r3-evidence` and `SPECIFY_FEATURE_NO_PERSIST=1`.
Writes only to `docs/lab/paper/evidence/literature/C05.json`, `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`; no git writes.

## Phase 1: Setup

- [X] T001 Confirm the lead's "proceed" and that RP-055's edits to docs/lab/paper/evidence/literature/C05.json are finished
- [X] T002 [P] Extract docs/pdf/arxiv-2306.09541.pdf, docs/pdf/louie2020-chi-cococo-authorcopy.pdf, docs/pdf/arxiv-2404.12272.pdf and docs/pdf/arxiv-2406.12045.pdf with `pdftotext -layout` into SCRATCH/txt/ (reuse files already extracted by RP-054/RP-057)

## Phase 2: Foundational

- [X] T003 Recompute sha256 of the four cached PDFs and compare with the candidates' `cache_sha256` (lit/candidates/scout-hci/C05-R3.json, lit/candidates/scout-contra/C05.json); record in SCRATCH/verify-r3.md
- [X] T004 Resolve identities (Crossref 10.1145/3613904.3642495, 10.1145/3313831.3376739, 10.1145/3654777.3676450; OpenAlex for arXiv 2406.12045); log each lookup in docs/lab/paper/evidence/literature/search-log-C05.jsonl

## Phase 3: User Story 1 - Candidates screened against the mechanism (P1)

**Independent Test**: quickstart steps 2 and 4.

- [X] T005 [US1] Read Ferdowsi et al. Sec 5.1 RQ1 (p4) and Sec 5.2 RQ2 (p4-5) in SCRATCH/txt/arxiv-2306.09541.txt; confirm wrong acceptances and rejections occurred only without live runtime values — verified with correction: the 3 under-reliance cases were validation timeouts, not wrong rejections
- [X] T006 [US1] If verified, append Ferdowsi et al. to reasons[2].links of docs/lab/paper/evidence/literature/C05.json with all candidate fields, `revision: 3`, `merged_from: "scout-hci"`, `directness: "indirect"`, keeping the limitation "Human validation of code; small N; reliance difference not significant"
- [X] T007 [US1] Append screening rows (claim_reason C05-R3) to docs/lab/paper/evidence/literature/screening-C05.csv: Ferdowsi et al. (include as indirect, different method) and Cococo (exclude, "preference-based approval, not rejection of invalid proposals")

## Phase 4: User Story 2 - Counterevidence answered (P1)

**Independent Test**: quickstart steps 3 and 6.

- [X] T008 [US2] Read EvalGen Sec 1 (p1-2), Sec 5.2.2 (p6), Sec 7 (p7-9) in SCRATCH/txt/arxiv-2404.12272.txt; confirm criteria drift and the need to align LLM-implemented checks with human grades
- [X] T009 [US2] Read tau-bench Abstract and Sec 5.1 Table 2, Figure 4 in SCRATCH/txt/arxiv-2406.12045.txt; confirm under 50% success and pass^8 below 25% (retail)
- [X] T010 [US2] Append EvalGen (`merged_from: "scout-hci"`) and tau-bench (`merged_from: "scout-contra"`) to reasons[2].contrary of docs/lab/paper/evidence/literature/C05.json with all candidate fields and `revision: 3`; add their screening rows (include as contrary) to docs/lab/paper/evidence/literature/screening-C05.csv
- [X] T011 [US2] Rewrite reasons[2].argument_note in docs/lab/paper/evidence/literature/C05.json: at most 4 sentences; SWE-agent guardrail, Self-Debug, Kamoi et al. and Ferdowsi et al. (pending re-review); name EvalGen as the strongest contrary (validators reject only what their criteria capture) and concede tau-bench (validation bounds damage, not success or repeatability)

## Phase 5: User Story 3 - Directness recorded honestly (P2)

**Independent Test**: quickstart step 5.

- [X] T012 [US3] Run >= 6 no-direct queries over OpenAlex and Crossref ("LLM generated ABC notation syntax validity", "symbolic music generation constraint checking language model", "MIDI validity check LLM output", "music notation grammar constrained decoding", "music generation rule-based verifier feedback LLM", "self-correction symbolic music LLM"); log each in docs/lab/paper/evidence/literature/search-log-C05.jsonl — done as a music-domain gap trail
- [X] T013 [US3] Add reasons[2].no_direct_search to docs/lab/paper/evidence/literature/C05.json mirroring T012 (`{date, source, query, returned, examined, direct_found}`); log any plausible direct study in docs/lab/paper/evidence/literature/screening-C05.csv as "exclude: lead candidate, not merged in RP-056" — adapted per lead decision 2026-12-03: no `no_direct_search` field (SWE-agent and Self-Debug direct under the C04-C06 label); trail in search-log tagged RP-056; lead candidates StruSpec, Libretto, MusicConstraintBench screened

## Phase 6: Polish

- [X] T014 Run quickstart.md checks 1-7; record in SCRATCH/verify-r3.md — PASS (step 4 superseded by lead decision; evidence.md 15 open by lead design)
- [X] T015 Report to the lead: merges and drops for C05-R3, the SWE-agent/Self-Debug label discrepancy; status "implemented, awaiting re-review"

## Dependencies & Execution Order

- T001 blocks all; T002-T004 after T001.
- US1: T005 → T006 → T007. US2: T008, T009 → T010 → T011 (T011 also after T006). US3 independent.
- Polish last.

## Parallel Example

```text
T005 Ferdowsi locator || T008 EvalGen locator || T009 tau-bench locator || T012 queries
```

## Implementation Strategy

MVP = US1 + US2 (both P1). US3 trail last.

## Phase 7: Convergence

- [X] T016 Lead: reconcile FR-005/FR-007/SC-002 (umbrella music directness, mandatory `no_direct_search`) with the 2026-12-03 decision (review labels kept; SWE-agent and Self-Debug direct; music-domain trail of 6 queries logged in lit/search-log-C05.jsonl tagged RP-056); if a field is still wanted, add a one-line `no_direct_search` to reasons[2] of docs/lab/paper/evidence/literature/C05.json per FR-007 (contradicts) — closed by T022 (review-round3-C05: no field needed, trail adequate)

## Phase 8: Convergence

- [X] T017 Screen StruSpec (doi:10.31224/7995, docs/pdf/ding2026-engrxiv-struspec.pdf) at full text: identity via Crossref/OpenAlex, sha256, read Abstract, Sec 6.1, Sec 6.2 and Sec 9; if it bears on "validation rejects invalid proposals", merge it into reasons[2].links of docs/lab/paper/evidence/literature/C05.json (new, unreviewed: `revision: 4`, `merged_from: "rp-056-gap-search"`, `music_domain: true`) and update its screening row in docs/lab/paper/evidence/literature/screening-C05.csv per FR-012 (missing) — merged (revision 4, direct, music_domain)
- [X] T018 Correct the Ferdowsi entry in reasons[2].links of docs/lab/paper/evidence/literature/C05.json: both groups could run code; the manipulated factor is continuous display of runtime values; human validators; p = .206; partial, context only (not counted) per FR-002 (contradicts)
- [X] T019 Reword the tau-bench entry in reasons[2].contrary of docs/lab/paper/evidence/literature/C05.json: only some policy rules are API checks, so actions passing the available checks can still be wrong (gpt-4o FC pass^1 61.2% retail, 35.2% airline; pass^8 about 25% retail) per FR-002 (contradicts)
- [X] T020 Add N = 9 practitioners (tweet NER pipeline, subjective criteria) to the EvalGen entry in reasons[2].contrary of docs/lab/paper/evidence/literature/C05.json per FR-002 (partial)
- [X] T021 Rewrite reasons[2].argument_note in docs/lab/paper/evidence/literature/C05.json: counted SWE-agent, Self-Debug, Kamoi; StruSpec (if merged, unreviewed) as the one music validation study; Ferdowsi as context; EvalGen strongest contrary; tau-bench as scope limit per FR-006/FR-011 (partial)
- [X] T022 Close T016: review-round3-C05 rules no `no_direct_search` field is needed for C05-R3 and the trail is adequate per FR-007 (partial)
- [X] T023 Re-run verify.py C05-R3 and record in SCRATCH/verify-r3.md per SC-004 (partial)

## Phase 9: Convergence

- [X] T024 Verify (DataCite identity, sha256 of docs/pdf/arxiv-2306.09896.pdf, Abstract/Sec 1 read) and merge Olausson et al. ICLR 2024 into reasons[2].contrary of docs/lab/paper/evidence/literature/C05.json (merged_from "redteam-RP-142", revision 3, awaiting re-review); answer it per redteam-C05 R3 must_answer (missing)
- [X] T025 Verify and merge SWE-Bench+ (weak-test passes) into reasons[2].contrary of docs/lab/paper/evidence/literature/C05.json per redteam-C05 R3 missed_contrary (missing)
- [X] T026 Verify and merge Jiang et al. 2026 (16.5% of failures were the harness rejecting correct patches) into reasons[2].contrary of docs/lab/paper/evidence/literature/C05.json per redteam-C05 R3 must_answer (missing)
- [X] T027 Verify and merge MusicRLVR (key verifier: content-only 0.750, hybrid 0.890, header-only trivially 1.000) as a music contrary in reasons[2].contrary of docs/lab/paper/evidence/literature/C05.json per redteam-C05 R3 must_answer (missing)
- [X] T028 Verify and merge OrderBench (100% schema validity, about 80% semantic success) into reasons[2].contrary of docs/lab/paper/evidence/literature/C05.json per redteam-C05 R3 missed_contrary (missing)
- [X] T029 Verify and merge Done Is Not Correct (silent failures 14.1% to 3.2%; ablation attributes the cut to the claim contract) into reasons[2].links of docs/lab/paper/evidence/literature/C05.json, awaiting re-review, per redteam-C05 R3 missed_supporting and must_answer (missing)
- [X] T030 State in the Self-Debug link of reasons[2].links that its comparisons are not cost-matched (Olausson et al.) per redteam-C05 R3 cherry_picking (partial)
- [X] T031 State n for the SWE-agent linter link in reasons[2].links (300 instances, about 9 tasks, one run, weak-test benchmark) per redteam-C05 R3 overstated_links (partial)
- [X] T032 Keep StruSpec in reasons[2].links marked review_status "awaiting re-review" (merge from earlier fixes, not yet re-reviewed) per brief (partial)
- [X] T033 Apply verdict narrow: replace reasons[2].revised_text (was "same") with explicit-rule wording stating both error directions and that validation does not repair diagnoses; log in wording_log; rewrite argument_note (<= 4 sentences) per redteam-C05 R3 verdict/proposed_wording (contradicts)
- [X] T034 Write reasons[2].redteam_response covering every R3 audit item, base-rate comment, verdict and must_answer; add screening rows and a search-log entry; validate docs/lab/paper/evidence/literature/C05.json per brief (missing)

## Phase 10: Convergence

- [X] T035 CRITICAL: Restore source_url (versioned arXiv PDF URL verified against docs/pdf copy, sha256 recomputed) on the SWE-agent (arxiv:2405.15793) and Self-Debug (arxiv:2304.05128) links in reasons[2].links of docs/lab/paper/evidence/literature/C05.json per review-round4-C05 provenance_regression and brief "Never break counting" (contradicts)
- [X] T036 Correct Done Is Not Correct entailment and counterevidence (contract ablation marginal: 14 vs 5, Fisher p=0.056, qwen reversed 0 vs 2, sonnet/qwen legacy arms three months later, sonnet via another gateway; feedback alone lowered 22 to 14; claim precision 67.6% vs 96.0% strong; mechanism = tool measurements plus a claim rule) and correct RT3-06 per review-round4-C05 links arxiv:2611.10063 (contradicts)
- [X] T037 Fix the MusicRLVR R3 entry (0.890 = content with tolerance = hybrid; locator Appendix C.1/C.3) and add the explicit meter check agreeing on all 400 tunes plus exact single-property mutations; correct RT3-04 per review-round4-C05 contrary_reviews arxiv:2609.23665 C05-R3 (contradicts)
- [X] T038 Set Jiang 2026 R3 directness to indirect (rejecting validator is the benchmark harness, not an in-loop check; 'semantically correct' is the authors' judgement) and correct RT3-03 per review-round4-C05 contrary_reviews arxiv:2605.12270 C05-R3 (contradicts)
- [X] T039 Reframe Olausson (both arms use unit tests; repair vs resampling under the same validator; 'feedback is the bottleneck' is the authors' attribution; StruSpec RQ2 counterpoint) and correct RT3-01 per review-round4-C05 contrary_reviews arxiv:2306.09896 (partial)
- [X] T040 Fix the SWE-Bench+ R3 limitation (Lite audit covers SWE-agent's default linting configuration) and name SWE-Bench+ in the SWE-agent R3 link counterevidence per review-round4-C05 (partial)
- [X] T041 Record StruSpec's round-4 review (counted; first music-domain link; RQ2 compares verifier feedback formats after rejection; Strudel DSL not MIDI; 'sat' is explicit-obligation satisfaction) and drop "awaiting re-review" per review-round4-C05 links doi:10.31224/7995 (partial)
- [X] T042 Adopt the reviewer's r3_revised_text, log in wording_log, rewrite argument_note (<= 4 sentences, counted links, StruSpec RQ2, meter 400/400, Jiang harness) and correct RT3-09 counts per review-round4-C05 because_tests R3, argument_notes C05-R3, redteam_response_review RT3-09 (contradicts)

## Phase 11: Convergence

- [X] T043 Correct the Done Is Not Correct authors field ('Carson Rodrigues', PDF p1) per review-round5-C05 fixes_needed 4 (contradicts)
- [X] T044 Replace stale "awaiting/pending re-review" and "not yet counted" for Done Is Not Correct in its review_status and verdict_round3, the R3 note and argument_note, RT3-06 and RT3-09 (R3 now 5 counted, 4 direct), with wording_log entries, per review-round5-C05 fixes_needed 3 (contradicts)
- [X] T045 Add the legacy-contract arm's success (64.1% vs 77.6%, p=0.013) to the Done Is Not Correct finding and record the R3 contrary review outcomes, per review-round5-C05 fixes_needed 7 and contrary_reviews (partial)

## Phase 12: Convergence

- [X] T046 Correct the OrderBench contrary (arxiv:2607.18261) in docs/lab/paper/evidence/literature/C05.json: finding with Table 1 per-model semantic success (81.3-83.0% strongest; 30.7%, 36.0%, 2.0% under schema mode; unsafe 14.3% and 41.7%), "toy" replaced by small synthetic single-turn domain in entailment, limitations and RT3-05, stance mixed, bearing, locator and locator_read; C05-R3 argument_note "2-83% semantically right across four open models"; wording_log entries, per review-round6-C05 fixes_needed 2 and FR-002/FR-011 (contradicts)
- [X] T047 Set OrderBench review_status to "reviewed (review-round6-C05)" per review-round6-C05 fixes_needed 3 and FR-009 (partial)
- [X] T048 Pin the Done Is Not Correct link source_url to https://arxiv.org/pdf/2611.10063v1 after checking sha256 equals cache_sha256, with a wording_log entry, per review-round6-C05 fixes_needed 5 and FR-002 (partial)

## OpenAlex identity follow-up (2026-12-03)

- [X] T049 Confirm the OpenAlex ID of the OrderBench contrary (W7170064029; title exact, 1 author, 2026) with the bearer key, closing review-round6-C05 unreviewed item 1 for R3; verified.identity extended in docs/lab/paper/evidence/literature/C05.json; logged in lit/search-log-C05.jsonl
