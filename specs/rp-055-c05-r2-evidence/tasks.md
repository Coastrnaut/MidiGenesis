---

description: "Task list for RP-055 Evidence C05-R2"
---

# Tasks: Evidence C05-R2 (bounded edit actions)

**Input**: Design documents from `specs/rp-055-c05-r2-evidence/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/c05-r2-merge.md, quickstart.md

**Tests**: No automated tests requested; validation is the quickstart checks (T013).

**Organization**: by user story. `SCRATCH` =
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c05/`.
Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-055-c05-r2-evidence` and `SPECIFY_FEATURE_NO_PERSIST=1`.
Writes only to `docs/lab/paper/evidence/literature/C05.json`, `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`; no git writes.

## Phase 1: Setup

- [X] T001 Confirm the lead's "proceed" and that RP-054's edits to docs/lab/paper/evidence/literature/C05.json are finished (merges into C05.json run sequentially across RP-054..RP-057)
- [X] T002 [P] Extract docs/pdf/arxiv-2510.12487.pdf and docs/pdf/arxiv-2604.27296.pdf with `pdftotext -layout` into SCRATCH/txt/

## Phase 2: Foundational

- [X] T003 Recompute sha256 of docs/pdf/arxiv-2510.12487.pdf and compare with the Diff-XYZ `cache_sha256` in lit/candidates/scout-llm/C05-R2.json; record in SCRATCH/verify-r2.md
- [X] T004 Resolve Diff-XYZ identity (OpenAlex W4415270561 or arXiv 2510.12487 via OpenAlex) and confirm arXiv 2604.27296 is the preprint of doi:10.18653/v1/2026.findings-acl.1483 (same title and authors via OpenAlex/Crossref); log each lookup in docs/lab/paper/evidence/literature/search-log-C05.jsonl

## Phase 3: User Story 1 - Reason reaches 3 verified links (P1)

**Goal**: Diff-XYZ merged (indirect); Cheng preprint skipped as duplicate.
**Independent Test**: quickstart steps 2, 3, 5.

- [X] T005 [US1] Read Diff-XYZ locators (Sec 4 Tables 1-2; Sec 5 Table 5) in SCRATCH/txt/arxiv-2510.12487.txt; confirm that anchored search-replace formats are applied and generated best by large models and that small models gain little; decide the "why" test for the clause "can be applied and checked mechanically" only
- [X] T006 [US1] If T003-T005 pass: append Diff-XYZ to reasons[1].links of docs/lab/paper/evidence/literature/C05.json with all candidate fields, `revision: 3`, `merged_from: "scout-llm"`, `directness: "indirect"`, and an `entailment` limited to applicability and format dependence ("must not be cited for task resolution"); else record the drop and add the shortfall to reasons[1].note
- [X] T007 [US1] Add `"arxiv": "2604.27296"` to the existing contrary entry doi:10.18653/v1/2026.findings-acl.1483 in reasons[1].contrary of docs/lab/paper/evidence/literature/C05.json (no other field change)
- [X] T008 [US1] Append screening rows to docs/lab/paper/evidence/literature/screening-C05.csv: Diff-XYZ (include or exclude with reason) and arxiv:2604.27296 (exclude, "duplicate of doi:10.18653/v1/2026.findings-acl.1483"), claim_reason C05-R2

## Phase 4: User Story 2 - Argument note reflects the anchoring concession (P1)

**Independent Test**: quickstart step 6.

- [X] T009 [US2] Rewrite reasons[1].argument_note in docs/lab/paper/evidence/literature/C05.json: at most 4 sentences; SWE-agent and SWE-bench for resolution, Diff-XYZ (pending re-review) for applicability and format dependence; concede Cheng et al. (line-number diffs far below full code) and Andrejev 2026; no general win over regeneration

## Phase 5: User Story 3 - Directness recorded honestly (P2)

**Independent Test**: quickstart step 4.

- [X] T010 [US3] Run >= 6 no-direct queries over OpenAlex and Crossref ("LLM symbolic music editing", "music infilling bar range language model", "ABC notation edit large language model", "MIDI editing instruction language model", "symbolic music inpainting edit operation", "music score diff patch"); examine top 10 each; log every query in docs/lab/paper/evidence/literature/search-log-C05.jsonl — done as a music-domain gap trail (6 queries, OpenAlex + Crossref)
- [X] T011 [US3] Add reasons[1].no_direct_search to docs/lab/paper/evidence/literature/C05.json as a list of `{date, source, query, returned, examined, direct_found}` mirroring T010; add any plausible direct hit to docs/lab/paper/evidence/literature/screening-C05.csv as "exclude: lead candidate, not merged in RP-055" — adapted per lead decision 2026-12-03: no `no_direct_search` field (SWE-agent is direct under the C04-C06 label); trail kept in search-log tagged RP-055; lead candidates arXiv 2609.34994 and 2611.29225 screened

## Phase 6: Polish

- [X] T012 [P] Count OpenAlex calls used across RP-054..RP-057 so far in SCRATCH/verify-r2.md (cap 60) — 19 of 60
- [X] T013 Run quickstart.md checks 1-7; record results in SCRATCH/verify-r2.md — PASS; step 4 superseded by lead decision (trail in search-log); evidence.md 16 open by lead design
- [X] T014 Report to the lead: Diff-XYZ merged or dropped, Cheng duplicate skip, no-direct trail, SWE-agent label discrepancy; status "implemented, awaiting re-review"

## Dependencies & Execution Order

- T001 blocks all. T002-T004 after T001. US1 T005 → T006; T007, T008 after T004.
- US2 T009 after T006 and T007. US3 T010 → T011, independent of US1.
- Polish last.

## Parallel Example

```text
T005 Diff-XYZ locator  ||  T010 no-direct queries
```

## Implementation Strategy

MVP = US1 (third link). Then US2 note, US3 trail.

## Phase 7: Convergence

- [X] T015 Lead: reconcile FR-005/FR-007/SC-002 (umbrella music directness, mandatory `no_direct_search`) with the 2026-12-03 decision (review labels kept; SWE-agent direct; music-domain trail of 6 queries logged in lit/search-log-C05.jsonl tagged RP-055); if a field is still wanted, add a one-line `no_direct_search` to reasons[1] of docs/lab/paper/evidence/literature/C05.json per FR-007 (contradicts) — closed by T018 (review-round3-C05: no field needed, trail adequate)

## Phase 8: Convergence

- [X] T016 Rewrite reasons[1].argument_note in docs/lab/paper/evidence/literature/C05.json without "MidiGenesis edits are bounded by bar ranges": state that the commit path tested in X4 replaces the whole score (experiments.md deviation 7), so the analogy to range-bounded edits must name a bounded path or not be claimed; Diff-XYZ cited only for "can be applied mechanically" per FR-006 (contradicts)
- [X] T017 Update the Diff-XYZ entry in reasons[1].links of docs/lab/paper/evidence/literature/C05.json: venue "NeurIPS 2025 Workshop: Deep Learning for Code in the Agentic Era"; finding cites Diff Generation EM for search-replace (Claude 4 Sonnet 0.94, GPT-4.1 0.95, GPT-4o 0.73, Qwen2.5-Coder-7B 0.28, raw Table 5 read by the worker); entailment limited to "can be applied mechanically" and to search-replace vs udiff (not a general line-number rule) per FR-011 (partial)
- [X] T018 Close T015: review-round3-C05 rules that C05-R2 needs no `no_direct_search` field (SWE-agent direct) and that the RP-055 music-gap trail is adequate per FR-007 (partial)
- [X] T019 Re-run verify.py C05-R2 and record in SCRATCH/verify-r2.md per SC-004 (partial)

## Phase 9: Convergence

- [X] T020 Verify (DataCite identity, sha256 of docs/pdf/2410.06992.pdf, Abstract read) and merge SWE-Bench+ into reasons[1].contrary of docs/lab/paper/evidence/literature/C05.json (merged_from "redteam-RP-142", revision 3, awaiting re-review) and answer it for both task-resolution links per redteam-C05 R2 must_answer (missing)
- [X] T021 Verify and merge Jiang et al. 2026 (implementation failures 1.6% of 243; docs/pdf/2605.12270.pdf Sec IV.A) into reasons[1].contrary of docs/lab/paper/evidence/literature/C05.json per redteam-C05 R2 must_answer (missing)
- [X] T022 Verify and merge Tao et al. 2026 (search-and-replace 23.3% overall, 11.3% multi-span; Table 1) as a mixed contrary in reasons[1].contrary of docs/lab/paper/evidence/literature/C05.json per redteam-C05 R2 missed_contrary (missing)
- [X] T023 Verify and merge Nashid et al. ASE 2025 (no model repairs the Fragment class) as a mixed contrary in reasons[1].contrary of docs/lab/paper/evidence/literature/C05.json per redteam-C05 R2 missed_contrary (missing)
- [X] T024 Verify Nguyen et al. 2026 and record it against the Tam et al. contrary entry in reasons[1] of docs/lab/paper/evidence/literature/C05.json (context link, not counted) per redteam-C05 R2 evidence (missing)
- [X] T025 Add the SWE-agent Table 3 arms that hurt (iterative search 12.0 vs 15.7; full-file viewer 12.7 vs 18.0), n = 300 and the single run to the SWE-agent link in reasons[1].links of docs/lab/paper/evidence/literature/C05.json per redteam-C05 R2 cherry_picking and overstated_links (partial)
- [X] T026 State one model (Claude 2), oracle retrieval, 2023, about 2.6 points for the SWE-bench link in reasons[1].links of docs/lab/paper/evidence/literature/C05.json and record the representativeness dispute (label kept indirect) per redteam-C05 R2 overstated_links/directness_disputes (partial)
- [X] T027 Apply verdict narrow: revise reasons[1].revised_text so task resolution is not claimed for scores and the benchmark caveats are stated; log old text in wording_log; rewrite argument_note (<= 4 sentences) per redteam-C05 R2 verdict/proposed_wording (contradicts)
- [X] T028 Write reasons[1].redteam_response covering every R2 audit item, the base-rate comment, the verdict and must_answer; add screening rows and a search-log entry; validate docs/lab/paper/evidence/literature/C05.json per brief (missing)

## Phase 10: Convergence

- [X] T029 CRITICAL: Restore source_url (versioned arXiv PDF URL verified against docs/pdf copy, sha256 recomputed) on the SWE-agent (arxiv:2405.15793) and SWE-bench (arxiv:2310.06770) links in reasons[1].links of docs/lab/paper/evidence/literature/C05.json per review-round4-C05 provenance_regression and brief "Never break counting" (contradicts)
- [X] T030 Relabel the SWE-bench link direct (mechanism tested in an LLM application; dispute is representativeness) and correct RT2-09 per review-round4-C05 links arxiv:2310.06770 (contradicts)
- [X] T031 Add to the SWE-agent R2 link that default summarized search (18.0) beat no search (15.7) and that SWE-Bench+ audited this configuration's Lite run (54 passes: 18 leaked, 5 incorrect, 3 incomplete), leakage inflating both arms per review-round4-C05 links arxiv:2405.15793 (partial)
- [X] T032 Fix the SWE-Bench+ R2 entailment and limitation (Table 2 audits SWE-agent's Lite run; leakage inflates levels in both arms; 7-14 task differences unverified) and correct RT2-01 per review-round4-C05 contrary_reviews arxiv:2410.06992 (contradicts)
- [X] T033 Fix the Jiang 2026 limitation (mini-SWE-agent, plain bash, no edit tool; SWE-agent gain may be model-dated) and correct RT2-02 per review-round4-C05 contrary_reviews arxiv:2605.12270 (contradicts)
- [X] T034 Verify Tao et al. 2026 Table 1 (search-and-replace 23.3/48.5/11.3 vs whole-file rewrite 11.4/27.9/3.5) and move it from contrary to reasons[1].links (indirect, awaiting re-review, mixed mostly supporting) and correct RT2-03 per review-round4-C05 contrary_reviews arxiv:2609.38257 (partial)
- [X] T035 Set Nashid et al. ASE 2025 directness to indirect for R2 (no patch-vs-whole-file contrast; Fragment class 11 bugs) per review-round4-C05 contrary_reviews doi:10.1109/ase63991.2025.00137 (contradicts)
- [X] T036 Move Nguyen et al. 2026 out of reasons[1].links and record it on the Tam et al. contrary entry as context per review-round4-C05 links arxiv:2610.35328 (partial)
- [X] T037 Adopt the reviewer's r2_revised_text (bounded edits fail visibly when malformed; Tao controlled comparison), log in wording_log, rewrite argument_note (<= 4 sentences, counted links, Tao and bash concessions, leakage on both arms) and correct RT2-10 counts per review-round4-C05 because_tests R2, argument_notes C05-R2, redteam_response_review RT2-10 (contradicts)

## Phase 11: Convergence

- [X] T038 Drop "controlled" for Tao et al. (recipes not fully matched; rows are operating points, Sec 4 and Table 1 caption) in the R2 revised_text, argument_note, Tao entailment and RT2-03, using the reviewer's wording and logging each change, per review-round5-C05 fixes_needed 1 (contradicts)
- [X] T039 Add the search-and-replace parse 89% / apply 75% rates (Sec 5.1) to the Tao finding per review-round5-C05 fixes_needed 5 (partial)
- [X] T040 Replace stale "awaiting re-review" for Tao (link review_status, argument_note, RT2-10: R2 now 4 counted, 2 direct) and record the R2 contrary review outcomes, per review-round5-C05 fixes_needed 3 (contradicts)
- [X] T041 Record that the optional source_url pin to abs/2609.38257v1 is not applied (lead brief forbids source_url changes) in the claim-level review_response, per review-round5-C05 fixes_needed 7 (partial) — pin not applied (lead rule: never change source_url); recorded as RV5-07

## Phase 12: Convergence

- [X] T042 Pin the Tao et al. link source_url to https://arxiv.org/pdf/2609.38257v1 after checking its sha256 equals cache_sha256 (cache unchanged) in docs/lab/paper/evidence/literature/C05.json, with a wording_log entry, per review-round6-C05 fixes_needed 5 and FR-002 (partial)
- [X] T043 Soften "instead of corrupting the file" in the C05-R2 argument_note to what Sec 5.1 states (anchor failures distinct from Python syntax errors), with a wording_log entry, per review-round6-C05 fixes_needed 7 and FR-006 (partial)

## Phase 13: Convergence

- [X] T044 Add the IteraSong (arxiv:2611.29225) proposed_entry to C05-R2.links exactly as given (uncounted: review verdict partial, direct, scope partial) in docs/lab/paper/evidence/literature/C05.json per review-round7-C05 fixes_needed 1 and FR-001/FR-002 (partial)
- [X] T045 Add the Fernandes et al. (doi:10.48550/arxiv.2609.34994) proposed_entry to C05-R2.contrary exactly as given (stance mixed, indirect, never counted) per review-round7-C05 fixes_needed 2 and FR-001 (partial)
- [X] T046 Update the two screening-C05.csv lead rows to full_text/include citing review-round7-C05, with Fernandes keyed doi:10.48550/arxiv.2609.34994, per review-round7-C05 fixes_needed 3 and FR-012 (partial)
- [X] T047 Extend the C05-R2 argument_note final sentence with the review's wording_proposals text naming both music studies (still 4 sentences), per review-round7-C05 fixes_needed 4 and FR-006 (partial)
- [X] T048 Add a wording_log entry recording the round-7 screening and the argument_note change, leaving the RP-055 and review-round3 history as is, and confirm by simulated integrate.py counting that C05-R2 stays 4 counted / 2 direct, per review-round7-C05 fixes_needed 5 and FR-009 (partial)

## OpenAlex identity follow-up (2026-12-03)

- [X] T049 Resolve the two 'openalex pending (429)' markers in docs/lab/paper/evidence/literature/C05.json with the bearer key: IteraSong arxiv:2611.29225 -> W7239380243, Fernandes et al. doi:10.48550/arxiv.2609.34994 -> W7214754139 (titles exact; same ID as C07); re-screen both at full text via the arXiv API and the cached PDFs (sha256 equal): decisions unchanged (include); log in lit/search-log-C05.jsonl Re-checked 2026-12-04: openalex verified (batched works call, ids/titles/years/DOIs agree); arXiv abs pages re-read, screening unchanged; review-round7/8-C05 markers replaced.
