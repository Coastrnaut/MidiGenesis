# Tasks: Six records of the engineering source register are corrected (MG-3535)

**Input**: spec.md, plan.md, research.md (corrected texts), data-model.md, quickstart.md
**Tests**: the existing register checks; no new test (spec Clarifications).

## Phase 1: Setup

- [x] T001 Record the parent revision of tools/repo_check/data/research/register/sources.jsonl and tools/repo_check/data/research/source-register.md for the AC-2 comparison (quickstart.md step 2)

## Phase 2: User Story 1 - each of the six records states a current, sourced fact (P1)

**Independent test**: each corrected field reads as research.md's table and ends with "Corrected by MG-3535 (2026-12-18): ...".

- [x] T002 [US1] Replace the `decision` of S170, S171 and S172 in tools/repo_check/data/research/register/sources.jsonl with research.md's texts, keeping each line's key order and JSON style ("the key order and the other fields of the line stay as they are")
- [x] T003 [US1] Append research.md's sentence to the `limitations` of S431 and replace the `test` of S453 and S971 in tools/repo_check/data/research/register/sources.jsonl
- [x] T004 [US1] Make the matching `- Decision:`, `- Limitations / opposing findings:` and `- Test:` lines of the six records in tools/repo_check/data/research/source-register.md carry the same text

## Phase 3: User Story 2 - nothing else in the register moves (P1)

**Independent test**: quickstart.md steps 1 and 2.

- [x] T005 [US2] Run the scratch field-by-field comparison of sources.jsonl, source-register.md, feature-map.jsonl and header.json against T001's revision; only the six fields differ
- [x] T006 [US2] Run mg_repo_check research-register, source-register and source-register --self-test (their CTest registrations were retired by phase 2 D3) and ctest research.review_gate(_negative) through the test token; expect 652 sources, 165/165 features, 0 errors, 10 unchanged warnings

## Phase 4: Polish

- [x] T007 Write the results of T005 and T006 into specs/3535-mg-3535-source-register-corrections/quickstart.md "## Result"

## Dependencies

T001 -> T002, T003 (same file, sequential) -> T004 -> T005, T006 -> T007. US2 depends on US1. No parallel tasks (two shared files).

## Implementation strategy

One pass: US1 is the change, US2 is its proof; both are needed before merge.
