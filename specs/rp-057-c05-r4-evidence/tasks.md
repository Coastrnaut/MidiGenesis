---

description: "Task list for RP-057 Evidence C05-R4"
---

# Tasks: Evidence C05-R4 (traces permit error attribution)

**Input**: Design documents from `specs/rp-057-c05-r4-evidence/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/c05-r4-merge.md, quickstart.md

**Tests**: No automated tests requested; validation is the quickstart checks (T013).

**Organization**: by user story. `SCRATCH` =
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c05/`.
Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-057-c05-r4-evidence` and `SPECIFY_FEATURE_NO_PERSIST=1`.
Writes only to `docs/lab/paper/evidence/literature/C05.json`, `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`; no git writes.

## Phase 1: Setup

- [X] T001 Confirm the lead's "proceed" and that RP-056's edits to docs/lab/paper/evidence/literature/C05.json are finished
- [X] T002 [P] Extract docs/pdf/arxiv-2110.01691.pdf, docs/pdf/arxiv-2503.02068.pdf, docs/pdf/louie2020-chi-cococo-authorcopy.pdf and docs/pdf/arxiv-2311.13057.pdf with `pdftotext -layout` into SCRATCH/txt/ (reuse existing extractions)

## Phase 2: Foundational

- [X] T003 Recompute sha256 of the four cached PDFs and compare with `cache_sha256` in lit/candidates/scout-hci/C05-R4.json; record in SCRATCH/verify-r4.md
- [X] T004 Resolve identities via Crossref (10.1145/3491102.3517582, 10.1145/3706598.3713581, 10.1145/3313831.3376739, 10.1145/3613904.3641895); confirm the Cococo copy's source URL (youralien.github.io, author page) is an author-posted copy; log each lookup in docs/lab/paper/evidence/literature/search-log-C05.jsonl

## Phase 3: User Story 1 - A music-domain attribution link, if it holds (P1)

**Independent Test**: quickstart steps 2 and 5.

- [X] T005 [US1] Read Cococo "Identifying and Debugging Problematic AI Output" (p8) and "Building Up, Bit-by-Bit" (p7) in SCRATCH/txt/louie2020-chi-cococo-authorcopy.txt; confirm novices could attribute a discordant passage to one separately generated voice or chunk, but not when several voices were generated at once
- [X] T006 [US1] If verified, append Cococo to reasons[3].links of docs/lab/paper/evidence/literature/C05.json with all candidate fields, `revision: 3`, `merged_from: "scout-hci"`, `directness: "direct"`, and an `entailment` stating the analogy ("separately inspectable generation steps, not recorded traces"); otherwise drop, log, and run T012 — merged with `directness: "indirect"` per lead decision 2026-12-03 (C04-C06 label: LLM agents/applications; Cococo uses a non-LLM model), `music_domain: true`

## Phase 4: User Story 2 - Supporting and weak candidates sorted (P1)

**Independent Test**: quickstart steps 2-4.

- [X] T007 [US2] Read AI Chains Sec 5.2 (p10), Sec 5.3.4 (p12), Sec 5.3.6 (p13) in SCRATCH/txt/arxiv-2110.01691.txt; confirm step-as-unit-test debugging and ratings 5.4 vs 3.8
- [X] T008 [US2] If verified, append AI Chains to reasons[3].links of docs/lab/paper/evidence/literature/C05.json with all candidate fields, `revision: 3`, `merged_from: "scout-hci"`, `directness: "indirect"` (scout proposed "direct"; correction noted in `limitations`); C05-R4 links must stay <= 5 — merged with `directness: "direct"` per lead decision 2026-12-03 (LLM application), restoring the scout label; links = 5
- [X] T009 [US2] Read AGDebugger Sec 4 (p5), Sec 6 (p9-10), Sec 6.5 (p11) in SCRATCH/txt/arxiv-2503.02068.txt; confirm long logs were hard to review and only 2 of 8 steered to the exact answer; append it to reasons[3].contrary of docs/lab/paper/evidence/literature/C05.json with `bearing` "trace inspection helps localize failures but stays laborious", `revision: 3`, `merged_from: "scout-hci"`
- [X] T010 [US2] Append 4 screening rows (claim_reason C05-R4) to docs/lab/paper/evidence/literature/screening-C05.csv: Cococo (include, direct), AI Chains (include, indirect, label corrected), AGDebugger (include as contrary), HaLLMark (exclude, "attributes authorship, not failures")

## Phase 5: User Story 3 - Argument note keeps the step-attribution concession (P1)

**Independent Test**: quickstart step 6.

- [X] T011 [US3] Rewrite reasons[3].argument_note in docs/lab/paper/evidence/literature/C05.json: at most 4 sentences; ReAct, MAST, Who&When, plus Cococo and AI Chains (pending re-review); concede Who&When step-level accuracy and AGDebugger's cost of inspection

## Phase 6: Polish

- [X] T012 Only if Cococo was dropped: run >= 6 no-direct queries over OpenAlex and Crossref (music co-creation debugging; symbolic music generation provenance; music AI explainability step attribution; interactive music generation inspect intermediate; MIDI generation trace; music agent failure analysis), log them in docs/lab/paper/evidence/literature/search-log-C05.jsonl and add reasons[3].no_direct_search — not needed: Cococo verified; MAST, Who&When, AI Chains direct under the label in use
- [X] T013 Run quickstart.md checks 1-7; record in SCRATCH/verify-r4.md — PASS (evidence.md 14 open by lead design)
- [X] T014 Report to the lead: merges and drops for C05-R4, the AI Chains relabel, MAST/Who&When label discrepancy; status "implemented, awaiting re-review"

## Dependencies & Execution Order

- T001 blocks all; T002-T004 after T001.
- US1 T005 → T006; US2 T007 → T008, T009, then T010; US3 T011 after T006, T008, T009.
- T012 only on Cococo failure; T013-T014 last.

## Parallel Example

```text
T005 Cococo locator || T007 AI Chains locator || T009 AGDebugger locator
```

## Implementation Strategy

MVP = US1 (music link). Then US2, US3.

## Phase 7: Convergence

- [X] T015 Lead: reconcile FR-005/SC-002 and the RP-057 clarify defaults (Cococo direct, AI Chains indirect) with the 2026-12-03 decision as applied in reasons[3] of docs/lab/paper/evidence/literature/C05.json (Cococo indirect + music_domain true; AI Chains direct under the C04-C06 label); confirm or swap the labels at re-review (contradicts) — closed by T021 (review-round3-C05 confirms the labels)

## Phase 8: Convergence

- [X] T016 Move AGDebugger from reasons[3].contrary to reasons[3].links of docs/lab/paper/evidence/literature/C05.json with `stance: "mixed"` and bearing "log inspection localizes errors (Part 1: six participants identified the main errors; about 10 of 15 minutes spent reading) but is slow, and steering to the exact answer is harder still (2 of 8)"; update its screening row in docs/lab/paper/evidence/literature/screening-C05.csv per FR-002 (contradicts)
- [X] T017 Mark Cococo in reasons[3].links of docs/lab/paper/evidence/literature/C05.json as a labelled music analogy, not countable (generation granularity, non-LLM Coconet, two quotes) per FR-002 (partial)
- [X] T018 Restrict the AI Chains entailment in reasons[3].links of docs/lab/paper/evidence/literature/C05.json to qualitative attribution by inspection (steps as unit tests); drop the transparency and preference numbers from the entailment per FR-002 (partial)
- [X] T019 Rewrite reasons[3].argument_note in docs/lab/paper/evidence/literature/C05.json: counted ReAct, MAST, Who&When, AI Chains; Cococo only as labelled analogy; AGDebugger as mixed (inspection works but is slow); concede Who&When step accuracy per FR-007 (contradicts)
- [X] T020 Log at least one music trace-diagnosis query (OpenAlex) in docs/lab/paper/evidence/literature/search-log-C05.jsonl tagged RP-057 per FR-008 (missing)
- [X] T021 Close T015: review-round3-C05 confirms Cococo indirect (music_domain true) and AI Chains direct per FR-005 (partial)
- [X] T022 Re-run verify.py C05-R4 and record in SCRATCH/verify-r4.md per SC-004 (partial)

## Phase 9: Convergence

- [X] T023 Lead: accept or cap the C05-R4 link count in docs/lab/paper/evidence/literature/C05.json (6 entries: 4 countable ReAct, MAST, Who&When, AI Chains; 2 context Cococo analogy and AGDebugger mixed, moved from contrary per review-round3-C05) against FR-006's limit of 5 (contradicts)

## Phase 10: Convergence

- [X] T024 Verify (DataCite identity, sha256 of docs/pdf/2509.03312.pdf, Table 1 read from pdftotext -raw) and merge AgenTracer into reasons[3].contrary of docs/lab/paper/evidence/literature/C05.json (merged_from "redteam-RP-142", revision 3, awaiting re-review) per redteam-C05 R4 missed_contrary (missing)
- [X] T025 Verify and merge AgentHallu (best step localization 41.1%, tool-use 11.6%) into reasons[3].contrary of docs/lab/paper/evidence/literature/C05.json and answer it per redteam-C05 R4 must_answer (missing)
- [X] T026 Verify and merge the cross-dataset label-noise audit (Zenodo 10.5281/zenodo.23072657; V = 0.708; 13.5% empty labels) into reasons[3].contrary of docs/lab/paper/evidence/literature/C05.json per redteam-C05 R4 must_answer (missing)
- [X] T027 Verify and merge Turpin et al. NeurIPS 2023 (unfaithful CoT) as a mixed contrary in reasons[3].contrary of docs/lab/paper/evidence/literature/C05.json per redteam-C05 R4 missed_contrary (missing)
- [X] T028 Verify and merge Wallat et al. (57% post-rationalized citations) and Repair or Resample (replay repaired 20.15% vs 6.90%; reproduction 67.97%) as mixed contrary entries in reasons[3].contrary of docs/lab/paper/evidence/literature/C05.json per redteam-C05 R4 evidence (missing)
- [X] T029 Report MAST kappa 0.88 as development agreement on refinement rounds by the authors and add the Sec 3.4 out-of-domain round with the finalized taxonomy (kappa 0.79, same team) in the MAST link of reasons[3].links per redteam-C05 R4 cherry_picking/must_answer (contradicts)
- [X] T030 Move ReAct in reasons[3].links of docs/lab/paper/evidence/literature/C05.json to context only (authors' own error analysis, no agreement or accuracy measured) per redteam-C05 R4 directness_disputes (contradicts)
- [X] T031 Restate AI Chains in reasons[3].links as qualitative attribution by inspection without counts per redteam-C05 R4 overstated_links (partial)
- [X] T032 Apply verdict concede: replace reasons[3].revised_text with coarse-classification wording (step attribution unreliable, labels noisy, reasoning text not causal); log in wording_log; rewrite argument_note (<= 4 sentences) per redteam-C05 R4 verdict/proposed_wording (contradicts)
- [X] T033 Write reasons[3].redteam_response covering every R4 audit item, the link-vs-contrary balance and base rate (6:1 to counted 4 : 7), verdict and must_answer; add screening rows and a search-log entry; validate docs/lab/paper/evidence/literature/C05.json per brief (missing)

## Phase 11: Convergence

- [X] T034 CRITICAL: Restore source_url (versioned arXiv PDF URL verified against docs/pdf copy, sha256 recomputed) on the MAST (arxiv:2503.13657) and ReAct (arxiv:2210.03629) C05-R4 entries in docs/lab/paper/evidence/literature/C05.json per review-round4-C05 provenance_regression and brief "Never break counting" (contradicts)
- [X] T035 Resolve T023 by capping C05-R4.links at 5: move ReAct (context per review-round4-C05) and Cococo (labelled music analogy) to a context list, keep MAST, Who&When, AI Chains, AGDebugger, and move Repair or Resample from contrary to links per review-round4-C05 t023_recommendation and FR-006 (contradicts)
- [X] T036 Rewrite the Repair or Resample entry with its human step-attribution data (Sec 4.3: three annotators, exact node agreement 73.88%, 95.90% for two of three, Fleiss kappa 0.62 category / 0.81 node type; agreement not accuracy; 21.08% final labels changed; Fig 1 single illustrative case) and correct RT4-06 and RT4-11 per review-round4-C05 links arxiv:2608.25920 (contradicts)
- [X] T037 Fix MAST wording ('three expert annotators' during taxonomy development; 0.79 round annotators and trace count not stated) and correct RT4-07 per review-round4-C05 links arxiv:2503.13657 (contradicts)
- [X] T038 Put Claude-Sonnet-4 40.65% in the AgenTracer finding (drop worker_correction) and add agent-level accuracy 37.9-56.9% handcrafted / 37.3-66.7% automated per review-round4-C05 contrary_reviews arxiv:2509.03312 (partial)
- [X] T039 Fix the Zenodo label-audit bearing (dataset gap cannot isolate a taxonomy effect; only the 13.5% empty labels show noise) and correct RT4-01; fix the Wallat entailment label (direct) per review-round4-C05 contrary_reviews (partial)
- [X] T040 Adopt the reviewer's r4_revised_text (human node agreement 74%, kappa 0.62; MAST expert annotators), log in wording_log, rewrite argument_note (<= 4 sentences, counted links) and correct RT4-09 counts per review-round4-C05 because_tests R4, argument_notes C05-R4, redteam_response_review RT4-09 (contradicts)

## Phase 12: Convergence

- [X] T041 Add to the Repair or Resample limitations that the adjudicated final annotation was supported by none of the three initial annotations in 100 of 536 cases (18.66%, App. B.3), mention it in the R4 argument_note and record the R4 contrary review outcomes, per review-round5-C05 fixes_needed 7 and argument_notes C05-R4 (partial)

## Phase 13: Convergence

- [X] T042 Correct the AgentHallu attribution in docs/lab/paper/evidence/literature/C05.json (11.6% = five-proprietary-model average on tool-use hallucinations, Table 4; best tool-use 19.4% Claude-4.5-Sonnet; Gemini-2.5-Pro 14.6%; open models 6.3%; random 7.2%; 103 of 693 trajectories tool-use, Table 7) in the C05-R4 revised_text, argument_note and the contrary finding, bearing, locator and verified.locator_read, with wording_log entries, per review-round6-C05 fixes_needed 1 and FR-002/FR-007 (contradicts)
- [X] T043 Set Turpin et al. directness to "indirect" and name both biasing features in its context (Answer is Always A; Suggested Answer, source of the -36.3 drop; 1 of 426 explanations mentioned the bias), with wording_log entries, per review-round6-C05 fixes_needed 4 and FR-005 (partial)
- [X] T044 Set review_status of AgentHallu and Turpin et al. to "reviewed (review-round6-C05)" per review-round6-C05 fixes_needed 3 and FR-009 (partial)
- [X] T045 Pin the Repair or Resample link source_url to https://arxiv.org/pdf/2608.25920v2 after checking sha256 equals cache_sha256 (v1 is a different text), with a wording_log entry, and log the round in lit/search-log-C05.jsonl (no OpenAlex call: 429, openalex pending) per review-round6-C05 fixes_needed 5 and FR-002 (partial) Follow-up 2026-12-04: openalex verified W7204456034 (title, 2026, DOI agree); search-log entry 2026-12-04.

## OpenAlex identity follow-up (2026-12-03)

- [X] T046 Confirm the OpenAlex IDs of the AgentHallu (W7123625959; 5 authors, 2026) and Turpin et al. (W7133228402; 4 authors, 2023) contraries with the bearer key, closing review-round6-C05 unreviewed item 1 for R4; RV6-08 response updated in docs/lab/paper/evidence/literature/C05.json; logged in lit/search-log-C05.jsonl Re-checked 2026-12-04: W7123625959, W7133228402 (and W7170064029) openalex verified, no mismatch.
