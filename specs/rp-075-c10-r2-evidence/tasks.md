# Tasks: Evidence C10-R2 (RP-075)

**Input**: specs/rp-075-c10-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c10-r2-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c10/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" (another agent is editing lit/C10.json), and after RP-074 has
merged LLM-Redactor under C10-R1 (FR-014 consistency). No git writes.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Confirm the pre-merge snapshot of C10-R2 exists in sk-c10/before.json (written by RP-074 T001; counts: counted 4, direct 1, contrary 3), or write it from lit/C10.json
- [X] T002 [P] List the 4 candidates in lit/candidates/scout-sys/C10-R2.json with work_key, cache_file, cache_sha256, locator, verdict_proposed and directness in sk-c10/r2-candidates.txt

## Phase 2: Foundational (blocking)

- [X] T003 Re-read lit/C10.json just before editing; confirm "proceed" and that only C10-R2 will be touched by this feature in lit/C10.json
- [X] T004 Check for duplicates: compare each candidate's DOI, arXiv ID and title with every C10-R2 link and contrary entry, and note the cross-reason works (LLM-Redactor in C10-R1; arXiv 2610.41045 in C10-R4) in sk-c10/r2-candidates.txt

## Phase 3: User Story 1 - the "payloads exceed task needs" half rests on more than one method (P1)

Goal: C10-R2 gains verified LLM-application measurements beside Ngong's LLM-judged figure.

Independent test: quickstart.md steps 1, 2, 4 and 5.

- [X] T005 [P] [US1] Verify identity of the IMC 2025 study (Crossref 10.1145/3730567.3732912; OpenAlex W4415222863; arXiv 2408.13247), Rescriber (Crossref 10.1145/3706598.3713701; OpenAlex W4409870977; arXiv 2410.11876) and arXiv 2610.41045 (OpenAlex W7225114540), bearer header from the key file, never printed; log each lookup tagged RP-075 in lit/search-log-C10.jsonl
- [X] T006 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2408.13247.pdf (17e2cbd7...), docs/pdf/arxiv-2410.11876.pdf (2bd4f718...) and docs/pdf/arxiv-2610.41045.pdf (fb9112ba...) and record the comparison in sk-c10/r2-verify.json
- [X] T007 [US1] Read IMC Sec 1 contributions (p. 2), Sec 4.2.1 and Table 4 (pp. 5-6), Sec 4.2.2 (p. 6) in docs/pdf/arxiv-2408.13247.pdf; confirm 145 data types, 46.5% of GPTs with input-collecting Actions, whole-query forwarding, 9.1% credentials; note "inferred from specifications by an LLM classifier" in sk-c10/r2-verify.json
- [X] T008 [US1] Read Rescriber Abstract and Sec 1 (p. 1), Sec 5.1 (pp. 7-8) in docs/pdf/arxiv-2410.11876.pdf; confirm N=12 within-subjects, reduced unnecessary disclosure, local Llama3-8B detector perceived on par with GPT-4o in sk-c10/r2-verify.json
- [X] T009 [US1] Read arXiv 2610.41045 Abstract and Sec 1 (p. 1); confirm 240 synthetic conversations, 33-41% profile recovery, 239 of 240 exposing a sensitive attribute; decide directness by the C10 rule (default indirect) and log the reason in sk-c10/r2-verify.json
- [X] T010 [US1] Merge each passing supporting candidate into reasons[C10-R2].links keeping all scout fields and adding "revision": 3, "merged_from": "scout-sys", "music_domain": false (unless the text shows music) and a verification block {identity_source, identity_ok, sha256_ok, locator_read, notes}; arXiv 2610.41045 uses the same identity and cache fields it gets in C10-R4, in lit/C10.json
- [X] T011 [US1] Add one screening row per supporting candidate (stage full_text, decision, reason with verification result and RP-075, claim_reason C10-R2) to lit/screening-C10.csv

## Phase 4: User Story 2 - minimization's limits conceded with measured numbers (P1)

Goal: LLM-Redactor sits in C10-R2 contrary and the note concedes residual leakage and utility cost.

Independent test: quickstart.md step 3; contract item 4.

- [X] T012 [US2] Read LLM-Redactor Sec 7.2 (p. 8) and Sec 7.9 (p. 12) in docs/pdf/arxiv-2604.12064.pdf; confirm 43.6% combined leakage on implicit-identity prompts and the authors' meaning-versus-utility conclusion; reuse the identity and sha256 already verified by RP-074 (identical fields, FR-014) in sk-c10/r2-verify.json
- [X] T013 [US2] Merge LLM-Redactor into reasons[C10-R2].contrary with bearing, "revision": 3, "merged_from": "scout-sys", "music_domain": false and a verification block; add its screening row to lit/screening-C10.csv and the entry to lit/C10.json
- [X] T014 [US2] Rewrite reasons[C10-R2].argument_note in 4 sentences or fewer (research R5): (1) Hoepman MINIMISE and Staab inference; (2) prevalence by two methods (Ngong LLM-judged 25.2% on a judge-filtered subset; IMC tools receiving whole queries) plus Zhang and Rescriber; (3) entailment; (4) concede residual leakage (LLM-Redactor 43.6%, Staab) answered only as rationale (omit whole content classes), and the utility cost (BERTScore 0.57, partly metric artefacts; judge 0.82-0.86); keep revised_text unchanged (FR-013); set argument_note_revision to 4, in lit/C10.json
- [X] T015 [US2] Count the note's sentences and check that every work it names is counted (claim-evidence-matrix.csv) or merged by this feature; fix if not, in lit/C10.json

## Phase 5: Polish

- [X] T016 Check that every lookup from T005-T012 appears in lit/search-log-C10.jsonl (notes "RP-075") and every candidate in lit/screening-C10.csv
- [X] T017 Validate the JSON (parse), the CSV (constant column count), the unchanged other reasons (diff against sk-c10/before.json plus RP-074's C10-R1 changes) and LLM-Redactor's identical fields in C10-R1 and C10-R2, for lit/C10.json and lit/screening-C10.csv
- [X] T018 Run quickstart.md steps 1-6 and append the counts (counted / merged links / merged contrary / dropped, and whether SC-002 was met) under a "Results" heading in specs/rp-075-c10-r2-evidence/quickstart.md

## Dependencies

- RP-074 (C10-R1 merge) → Phase 2; Phase 1 → Phase 2 (needs "proceed") → US1 → US2 (the note depends on all merges)
  → Polish.
- Within US1: T005 and T006 in parallel; T007-T009 need T006; T010 needs T005-T009.

## Parallel example

- T005 and T006 (registries vs local hashes) run together; T002 runs alongside T001.

## Implementation strategy

MVP: US1 (verified supporting merges). Then US2 (contrary merge and note). Stop at "implemented, awaiting
re-review"; the lead re-reviews, counts and runs tools/integrate.py.

## Phase 6: Convergence

- [X] T019 Correct the LLM-Redactor C10-R2 contrary finding per lit/review-round3-C10.json: on implicit-identity prompts redaction alone left a 95.0% and redaction plus rephrasing a 94.1% combined leak (Table 5), and the 43.6% figure includes routing 54% of requests locally; keep identity, cache and sha256 identical to the C10-R1 entry; set review_status and lead_fix, in lit/C10.json per FR-003 (contradicts)
- [X] T020 Restate the IMC GPT Actions entailment: 46.5% is the share of GPTs whose Actions collect the search query (collection prevalence), not over-collection; rest over-collection on the paper's examples (whole-query collection, recipe case), the 9.1% of GPTs collecting prohibited credentials and the one-fifth of Actions collecting 10 or more items; set review_status, in lit/C10.json per FR-003 (contradicts)
- [X] T021 Mark Rescriber partial and context only (not counted): its prevalence premise is background cited from Zhang et al. (shared senior author), its scenarios were prepared by the researchers, there is no no-tool control, and the local model removed about half as much as GPT-4o (4.1 vs 8.0 items); correct the finding and set review_status, in lit/C10.json per FR-008 (contradicts)
- [X] T022 Relabel Zhang et al. (doi:10.1145/3613904.3642385) direct in C10-R2 under the C10 rule (real LLM payloads studied as Ngong's are) with lead_fix "directness per C10 rule (lead, round 3)"; set review_status on Wang et al. (supports, indirect), in lit/C10.json per FR-008 (partial)
- [X] T023 Rewrite the C10-R2 argument_note: no excess claim from 46.5%; excess rests on Ngong plus the IMC examples and 9.1%; Rescriber as context (feasibility of on-device minimisation), not agreement; the LLM-Redactor concession at 94-95%; keep 4 sentences, in lit/C10.json per FR-009 (contradicts)
- [X] T024 Log the round-3 fix pass (tag RP-075) in lit/search-log-C10.jsonl and update the quickstart Results, in specs/rp-075-c10-r2-evidence/quickstart.md per FR-012 (partial)

## Phase 7: Convergence

- [X] T025 Verify and merge Ganesh et al., FAccT 2025 (doi:10.1145/3715275.3732195) as a C10-R2 contrary entry (minimized data reconstructable from retained correlated features; equally compliant minimizations overlap at most 25.51%, Sec 4.3), merged_from "redteam-RP-147", revision 3, awaiting re-review, in lit/C10.json per redteam-C10.json R2 audit.missed_contrary (missing)
- [X] T026 Verify and merge Xin et al., SaTML 2026 (doi:10.1109/satml68715.2026.00065) as a C10-R2 contrary entry (commercial PII removal left 74% of information recoverable), same merge fields; record the directness decision under the C10 rule, in lit/C10.json per redteam-C10.json R2 audit.missed_contrary (missing)
- [X] T027 Concede in C10-R2 revised_text that minimization limits the volume and categories sent, not what can be inferred or reconstructed from what remains (Ganesh; Xin; Staab), state that the personal content of the MidiGenesis plan payload is unmeasured, and qualify Ngong's 25.2% as LLM-judged on a judge-filtered subset; wording_log entry citing RP-147, in lit/C10.json per redteam-C10.json R2 verdict concede and must_answer (contradicts)
- [X] T028 Rewrite the C10-R2 argument_note: the "omit whole content classes" concession no longer stands alone (Ganesh reconstructs omitted features); Rescriber feasibility only; Wang illustrative and synthetic; keep 4 sentences, in lit/C10.json per redteam-C10.json R2 audit.cherry_picking and overstated_links (contradicts)
- [X] T029 Record a redteam_response on C10-R2 answering every R2 audit item (missed_contrary x2, cherry_picking Ngong and Staab, overstated_links Rescriber and Wang, directness_disputes IMC, base_rate_comment), the verdict and must_answer, in lit/C10.json per redteam-C10.json R2 (missing)
- [X] T030 Add screening rows and a search-log line tagged RP-075 and update the quickstart Results, in lit/screening-C10.csv, lit/search-log-C10.jsonl and specs/rp-075-c10-r2-evidence/quickstart.md per FR-012 (partial)

## Phase 8: Convergence

- [X] T031 Correct the Ganesh et al. C10-R2 contrary entry: minimization is individualized (values removed per record, Sec 4.3), reconstruction is by imputation from correlations and dataset statistics in a breach model (Sec 3; Sec 5.1 and Fig. 4, p. 8); finding says different minimizations "may" carry different risk; fix entailment and bearing (not whole-class omission); add Sec 5.1/Fig. 4 to the locator; set round-4 review_status, in lit/C10.json per review-round4-C10.json contrary_reviews C10-R2 (contradicts)
- [X] T032 Rework RT2-02 (answer_type b): the concession is "values removed per record stay reconstructable from correlations and dataset statistics", not whole-feature omission, in lit/C10.json per review-round4-C10.json RT2-02 (contradicts)
- [X] T033 Rewrite the C10-R2 argument_note (rev 7): Ganesh attribution as in T031; Xin cited as 45-74% across datasets (74% for one commercial tool on MedQA); drop "(pending re-review)"; keep 4 sentences, in lit/C10.json per review-round4-C10.json argument_notes C10-R2 (contradicts)
- [X] T034 Fix the Xin et al. entry: indirect because the mechanism is dataset sanitization before release, although tested on WildChat chat logs with LLM-based sanitizers; add 45-74% vs 20-35% auxiliary-only (p. 16) to finding and locator; bearing without "barely bounds"; set round-4 review_status; update RT2-04, in lit/C10.json per review-round4-C10.json contrary_reviews C10-R2 (partial)
- [X] T035 Settle Zhang et al. (doi:10.1145/3613904.3642385) directness in C10-R2 as indirect, matching the counting reviewer (review-C10-C12-C13-C14.json), with the C10-rule reason (content analysis of human-written general chatbot logs that tests no minimization mechanism); record in lead_fix and the note, in lit/C10.json per FR-008 and review-round4-C10.json reasons C10-R2 (contradicts)
- [X] T036 Append the round-4 note to C10-R2.note, log the pass (tag RP-075, round 4) in lit/search-log-C10.jsonl and update the quickstart Results (6 countable, 2 direct), in specs/rp-075-c10-r2-evidence/quickstart.md per FR-012 (partial)

## Phase 9: Convergence

- [X] T037 Name the tool-result path in the C10-R2 argument_note: tool results are only clipped and checked for raw media (src/ai/privacy.cpp:250-258; src/ai/toolloop.cpp:183) and song.summary/song.notes, offered to every role, return track names unredacted (src/orchestration/song_tools.cpp:118-131, 194) although the prompt withholds them by default; neutral statement, reported to engineering; wording_log entry, in lit/C10.json per review-round5-C10.json code_fact_checks[0] and wording_proposals (contradicts)
- [X] T038 Fix Xin et al.: locator 'auxiliary-information baseline paragraph (PDF p. 11)', finding 'non-DP sanitization methods leaked 45-74% ... (p. 11)', R2 argument_note 'after non-DP sanitization', RT2-04 page; append a correcting search-log line (history unchanged), in lit/C10.json and lit/search-log-C10.jsonl per review-round5-C10.json contrary_reviews satml and RT2-04 (contradicts)
- [X] T039 Fix Ganesh et al.: finding states that risk fell with minimization but not in proportion to dataset size, reconstruction risk stayed significant at the highest minimization and feature selection did not reduce re-identification risk; locator Fig. 3(c) pp. 6-7, in lit/C10.json per review-round5-C10.json contrary_reviews doi:10.1145/3715275.3732195 (partial)
- [X] T040 Remove 'awaiting re-review' from RT2-03; record a round-5 review_response on C10-R2; round-5 review_status on Ganesh and Xin; append the round-5 note, log the pass (tag RP-075, round 5) and update the quickstart Results (6/2 unchanged), in lit/C10.json, lit/search-log-C10.jsonl and specs/rp-075-c10-r2-evidence/quickstart.md per review-round5-C10.json (partial)
