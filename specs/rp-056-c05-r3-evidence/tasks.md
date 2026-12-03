---

description: "Task list for RP-056 Evidence C05-R3"
---

# Tasks: Evidence C05-R3 (validation rejects invalid proposals)

**Input**: Design documents from `specs/rp-056-c05-r3-evidence/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/c05-r3-merge.md, quickstart.md

**Tests**: No automated tests requested; validation is the quickstart checks (T014).

**Organization**: by user story. `SCRATCH` =
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c05/`.
Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-056-c05-r3-evidence` and `SPECIFY_FEATURE_NO_PERSIST=1`.
Writes only to `docs/lab/paper/lit/C05.json`, `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`; no git writes.

## Phase 1: Setup

- [X] T001 Confirm the lead's "proceed" and that RP-055's edits to docs/lab/paper/lit/C05.json are finished
- [X] T002 [P] Extract docs/pdf/arxiv-2306.09541.pdf, docs/pdf/louie2020-chi-cococo-authorcopy.pdf, docs/pdf/arxiv-2404.12272.pdf and docs/pdf/arxiv-2406.12045.pdf with `pdftotext -layout` into SCRATCH/txt/ (reuse files already extracted by RP-054/RP-057)

## Phase 2: Foundational

- [X] T003 Recompute sha256 of the four cached PDFs and compare with the candidates' `cache_sha256` (lit/candidates/scout-hci/C05-R3.json, lit/candidates/scout-contra/C05.json); record in SCRATCH/verify-r3.md
- [X] T004 Resolve identities (Crossref 10.1145/3613904.3642495, 10.1145/3313831.3376739, 10.1145/3654777.3676450; OpenAlex for arXiv 2406.12045); log each lookup in docs/lab/paper/lit/search-log-C05.jsonl

## Phase 3: User Story 1 - Candidates screened against the mechanism (P1)

**Independent Test**: quickstart steps 2 and 4.

- [X] T005 [US1] Read Ferdowsi et al. Sec 5.1 RQ1 (p4) and Sec 5.2 RQ2 (p4-5) in SCRATCH/txt/arxiv-2306.09541.txt; confirm wrong acceptances and rejections occurred only without live runtime values — verified with correction: the 3 under-reliance cases were validation timeouts, not wrong rejections
- [X] T006 [US1] If verified, append Ferdowsi et al. to reasons[2].links of docs/lab/paper/lit/C05.json with all candidate fields, `revision: 3`, `merged_from: "scout-hci"`, `directness: "indirect"`, keeping the limitation "Human validation of code; small N; reliance difference not significant"
- [X] T007 [US1] Append screening rows (claim_reason C05-R3) to docs/lab/paper/lit/screening-C05.csv: Ferdowsi et al. (include as indirect, different method) and Cococo (exclude, "preference-based approval, not rejection of invalid proposals")

## Phase 4: User Story 2 - Counterevidence answered (P1)

**Independent Test**: quickstart steps 3 and 6.

- [X] T008 [US2] Read EvalGen Sec 1 (p1-2), Sec 5.2.2 (p6), Sec 7 (p7-9) in SCRATCH/txt/arxiv-2404.12272.txt; confirm criteria drift and the need to align LLM-implemented checks with human grades
- [X] T009 [US2] Read tau-bench Abstract and Sec 5.1 Table 2, Figure 4 in SCRATCH/txt/arxiv-2406.12045.txt; confirm under 50% success and pass^8 below 25% (retail)
- [X] T010 [US2] Append EvalGen (`merged_from: "scout-hci"`) and tau-bench (`merged_from: "scout-contra"`) to reasons[2].contrary of docs/lab/paper/lit/C05.json with all candidate fields and `revision: 3`; add their screening rows (include as contrary) to docs/lab/paper/lit/screening-C05.csv
- [X] T011 [US2] Rewrite reasons[2].argument_note in docs/lab/paper/lit/C05.json: at most 4 sentences; SWE-agent guardrail, Self-Debug, Kamoi et al. and Ferdowsi et al. (pending re-review); name EvalGen as the strongest contrary (validators reject only what their criteria capture) and concede tau-bench (validation bounds damage, not success or repeatability)

## Phase 5: User Story 3 - Directness recorded honestly (P2)

**Independent Test**: quickstart step 5.

- [X] T012 [US3] Run >= 6 no-direct queries over OpenAlex and Crossref ("LLM generated ABC notation syntax validity", "symbolic music generation constraint checking language model", "MIDI validity check LLM output", "music notation grammar constrained decoding", "music generation rule-based verifier feedback LLM", "self-correction symbolic music LLM"); log each in docs/lab/paper/lit/search-log-C05.jsonl — done as a music-domain gap trail
- [X] T013 [US3] Add reasons[2].no_direct_search to docs/lab/paper/lit/C05.json mirroring T012 (`{date, source, query, returned, examined, direct_found}`); log any plausible direct study in docs/lab/paper/lit/screening-C05.csv as "exclude: lead candidate, not merged in RP-056" — adapted per lead decision 2026-12-03: no `no_direct_search` field (SWE-agent and Self-Debug direct under the C04-C06 label); trail in search-log tagged RP-056; lead candidates StruSpec, Libretto, MusicConstraintBench screened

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

- [X] T016 Lead: reconcile FR-005/FR-007/SC-002 (umbrella music directness, mandatory `no_direct_search`) with the 2026-12-03 decision (review labels kept; SWE-agent and Self-Debug direct; music-domain trail of 6 queries logged in lit/search-log-C05.jsonl tagged RP-056); if a field is still wanted, add a one-line `no_direct_search` to reasons[2] of docs/lab/paper/lit/C05.json per FR-007 (contradicts) — closed by T022 (review-round3-C05: no field needed, trail adequate)

## Phase 8: Convergence

- [X] T017 Screen StruSpec (doi:10.31224/7995, docs/pdf/ding2026-engrxiv-struspec.pdf) at full text: identity via Crossref/OpenAlex, sha256, read Abstract, Sec 6.1, Sec 6.2 and Sec 9; if it bears on "validation rejects invalid proposals", merge it into reasons[2].links of docs/lab/paper/lit/C05.json (new, unreviewed: `revision: 4`, `merged_from: "rp-056-gap-search"`, `music_domain: true`) and update its screening row in docs/lab/paper/lit/screening-C05.csv per FR-012 (missing) — merged (revision 4, direct, music_domain)
- [X] T018 Correct the Ferdowsi entry in reasons[2].links of docs/lab/paper/lit/C05.json: both groups could run code; the manipulated factor is continuous display of runtime values; human validators; p = .206; partial, context only (not counted) per FR-002 (contradicts)
- [X] T019 Reword the tau-bench entry in reasons[2].contrary of docs/lab/paper/lit/C05.json: only some policy rules are API checks, so actions passing the available checks can still be wrong (gpt-4o FC pass^1 61.2% retail, 35.2% airline; pass^8 about 25% retail) per FR-002 (contradicts)
- [X] T020 Add N = 9 practitioners (tweet NER pipeline, subjective criteria) to the EvalGen entry in reasons[2].contrary of docs/lab/paper/lit/C05.json per FR-002 (partial)
- [X] T021 Rewrite reasons[2].argument_note in docs/lab/paper/lit/C05.json: counted SWE-agent, Self-Debug, Kamoi; StruSpec (if merged, unreviewed) as the one music validation study; Ferdowsi as context; EvalGen strongest contrary; tau-bench as scope limit per FR-006/FR-011 (partial)
- [X] T022 Close T016: review-round3-C05 rules no `no_direct_search` field is needed for C05-R3 and the trail is adequate per FR-007 (partial)
- [X] T023 Re-run verify.py C05-R3 and record in SCRATCH/verify-r3.md per SC-004 (partial)

## Phase 9: Convergence

- [X] T024 Verify (DataCite identity, sha256 of docs/pdf/arxiv-2306.09896.pdf, Abstract/Sec 1 read) and merge Olausson et al. ICLR 2024 into reasons[2].contrary of docs/lab/paper/lit/C05.json (merged_from "redteam-RP-142", revision 3, awaiting re-review); answer it per redteam-C05 R3 must_answer (missing)
- [X] T025 Verify and merge SWE-Bench+ (weak-test passes) into reasons[2].contrary of docs/lab/paper/lit/C05.json per redteam-C05 R3 missed_contrary (missing)
- [X] T026 Verify and merge Jiang et al. 2026 (16.5% of failures were the harness rejecting correct patches) into reasons[2].contrary of docs/lab/paper/lit/C05.json per redteam-C05 R3 must_answer (missing)
- [X] T027 Verify and merge MusicRLVR (key verifier: content-only 0.750, hybrid 0.890, header-only trivially 1.000) as a music contrary in reasons[2].contrary of docs/lab/paper/lit/C05.json per redteam-C05 R3 must_answer (missing)
- [X] T028 Verify and merge OrderBench (100% schema validity, about 80% semantic success) into reasons[2].contrary of docs/lab/paper/lit/C05.json per redteam-C05 R3 missed_contrary (missing)
- [X] T029 Verify and merge Done Is Not Correct (silent failures 14.1% to 3.2%; ablation attributes the cut to the claim contract) into reasons[2].links of docs/lab/paper/lit/C05.json, awaiting re-review, per redteam-C05 R3 missed_supporting and must_answer (missing)
- [X] T030 State in the Self-Debug link of reasons[2].links that its comparisons are not cost-matched (Olausson et al.) per redteam-C05 R3 cherry_picking (partial)
- [X] T031 State n for the SWE-agent linter link in reasons[2].links (300 instances, about 9 tasks, one run, weak-test benchmark) per redteam-C05 R3 overstated_links (partial)
- [X] T032 Keep StruSpec in reasons[2].links marked review_status "awaiting re-review" (merge from earlier fixes, not yet re-reviewed) per brief (partial)
- [X] T033 Apply verdict narrow: replace reasons[2].revised_text (was "same") with explicit-rule wording stating both error directions and that validation does not repair diagnoses; log in wording_log; rewrite argument_note (<= 4 sentences) per redteam-C05 R3 verdict/proposed_wording (contradicts)
- [X] T034 Write reasons[2].redteam_response covering every R3 audit item, base-rate comment, verdict and must_answer; add screening rows and a search-log entry; validate docs/lab/paper/lit/C05.json per brief (missing)
