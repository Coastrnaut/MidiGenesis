---

description: "Task list for RP-055 Evidence C05-R2"
---

# Tasks: Evidence C05-R2 (bounded edit actions)

**Input**: Design documents from `specs/rp-055-c05-r2-evidence/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/c05-r2-merge.md, quickstart.md

**Tests**: No automated tests requested; validation is the quickstart checks (T013).

**Organization**: by user story. `SCRATCH` =
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c05/`.
Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-055-c05-r2-evidence` and `SPECIFY_FEATURE_NO_PERSIST=1`.
Writes only to `docs/lab/paper/lit/C05.json`, `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`; no git writes.

## Phase 1: Setup

- [ ] T001 Confirm the lead's "proceed" and that RP-054's edits to docs/lab/paper/lit/C05.json are finished (merges into C05.json run sequentially across RP-054..RP-057)
- [ ] T002 [P] Extract docs/pdf/arxiv-2510.12487.pdf and docs/pdf/arxiv-2604.27296.pdf with `pdftotext -layout` into SCRATCH/txt/

## Phase 2: Foundational

- [ ] T003 Recompute sha256 of docs/pdf/arxiv-2510.12487.pdf and compare with the Diff-XYZ `cache_sha256` in lit/candidates/scout-llm/C05-R2.json; record in SCRATCH/verify-r2.md
- [ ] T004 Resolve Diff-XYZ identity (OpenAlex W4415270561 or arXiv 2510.12487 via OpenAlex) and confirm arXiv 2604.27296 is the preprint of doi:10.18653/v1/2026.findings-acl.1483 (same title and authors via OpenAlex/Crossref); log each lookup in docs/lab/paper/lit/search-log-C05.jsonl

## Phase 3: User Story 1 - Reason reaches 3 verified links (P1)

**Goal**: Diff-XYZ merged (indirect); Cheng preprint skipped as duplicate.
**Independent Test**: quickstart steps 2, 3, 5.

- [ ] T005 [US1] Read Diff-XYZ locators (Sec 4 Tables 1-2; Sec 5 Table 5) in SCRATCH/txt/arxiv-2510.12487.txt; confirm that anchored search-replace formats are applied and generated best by large models and that small models gain little; decide the "why" test for the clause "can be applied and checked mechanically" only
- [ ] T006 [US1] If T003-T005 pass: append Diff-XYZ to reasons[1].links of docs/lab/paper/lit/C05.json with all candidate fields, `revision: 3`, `merged_from: "scout-llm"`, `directness: "indirect"`, and an `entailment` limited to applicability and format dependence ("must not be cited for task resolution"); else record the drop and add the shortfall to reasons[1].note
- [ ] T007 [US1] Add `"arxiv": "2604.27296"` to the existing contrary entry doi:10.18653/v1/2026.findings-acl.1483 in reasons[1].contrary of docs/lab/paper/lit/C05.json (no other field change)
- [ ] T008 [US1] Append screening rows to docs/lab/paper/lit/screening-C05.csv: Diff-XYZ (include or exclude with reason) and arxiv:2604.27296 (exclude, "duplicate of doi:10.18653/v1/2026.findings-acl.1483"), claim_reason C05-R2

## Phase 4: User Story 2 - Argument note reflects the anchoring concession (P1)

**Independent Test**: quickstart step 6.

- [ ] T009 [US2] Rewrite reasons[1].argument_note in docs/lab/paper/lit/C05.json: at most 4 sentences; SWE-agent and SWE-bench for resolution, Diff-XYZ (pending re-review) for applicability and format dependence; concede Cheng et al. (line-number diffs far below full code) and Andrejev 2026; no general win over regeneration

## Phase 5: User Story 3 - Directness recorded honestly (P2)

**Independent Test**: quickstart step 4.

- [ ] T010 [US3] Run >= 6 no-direct queries over OpenAlex and Crossref ("LLM symbolic music editing", "music infilling bar range language model", "ABC notation edit large language model", "MIDI editing instruction language model", "symbolic music inpainting edit operation", "music score diff patch"); examine top 10 each; log every query in docs/lab/paper/lit/search-log-C05.jsonl
- [ ] T011 [US3] Add reasons[1].no_direct_search to docs/lab/paper/lit/C05.json as a list of `{date, source, query, returned, examined, direct_found}` mirroring T010; add any plausible direct hit to docs/lab/paper/lit/screening-C05.csv as "exclude: lead candidate, not merged in RP-055"

## Phase 6: Polish

- [ ] T012 [P] Count OpenAlex calls used across RP-054..RP-057 so far in SCRATCH/verify-r2.md (cap 60)
- [ ] T013 Run quickstart.md checks 1-7; record results in SCRATCH/verify-r2.md
- [ ] T014 Report to the lead: Diff-XYZ merged or dropped, Cheng duplicate skip, no-direct trail, SWE-agent label discrepancy; status "implemented, awaiting re-review"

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
