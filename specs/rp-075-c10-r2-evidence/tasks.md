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
