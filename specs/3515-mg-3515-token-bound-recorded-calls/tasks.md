# Tasks: Token-bound summary over every recorded billed call (MG-3515)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/token-bound-summary.md

**Test regex**: `^backlog\.mg_3515\.` (new) plus the rerun `^evidence\.r8_token_bound`

## Phase 1: Setup

- [ ] T001 Read tools/evidence/token_bound.cpp (`runCheck` ~200-410, `tokenBoundCommand` ~412), tests/evidence/token_bound/check.cmake (byte-equal report at ~82-87, usage-line match at ~100) and the fixtures in tests/evidence/token_bound/fixtures/

## Phase 2: Foundational

- [ ] T002 In `tokenBoundCommand` add value options "expect-calls" and "summary-out"; append " [--expect-calls N] [--summary-out SUMMARY.json]" after "[--json]" in `usage`
- [ ] T003 In `runCheck` add "summary-out" (when given) to `paths` before the forbidden-path loop; parse "expect-calls" as a decimal integer >= 1, else exit 2 evidence.usage.argument

## Phase 3: User Story 1 - Summary for all recorded calls (P1)

- [ ] T004 [US1] After the no_rows refusal and before any write: `--expect-calls` != rows.size() → `refuse("token_bound.call_count", "expected N calls, the usage file has M; nothing was written")`
- [ ] T005 [US1] In the report loop collect over_bound (rows with boundFail) and no-usage ids (excluded rows, file order); after writing the report and before the none_compared / row_fail / class_unpriced throws, write the canonical summary per data-model.md ("share_over_bound_ppm | int | over_bound*1000000/compared rounded down; 0 when compared is 0"); add "summary_sha256" to the --json envelope only when written
- [ ] T006 [P] [US1] Add tests/evidence/token_bound/fixtures/summary-6.tsv (6 rows on ended lanes: 3 passing, 1 with E below B_ue, 2 with every usage field "-") and hand-written expected-summary-6.json
- [ ] T007 [US1] Add tests/evidence/token_bound/summary.cmake, CASE ac01: run with `--expect-calls 6 --summary-out`; exit 5 (one row over the bound); the summary equals expected-summary-6.json byte for byte and a second run is byte-equal; `--expect-calls 7` → exit 7 with "token_bound.call_count" and neither file exists; a summary path containing "holdout" → exit 7 token_bound.forbidden_path; on fixtures/pass.tsv with `--summary-out`, exit 0, share_over_bound_ppm 0, and the report still equals expected-pass.json byte for byte (the option never changes the MG-1153 report); prints "mg_3515 ac01: OK"

## Phase 4: User Story 2 - No-usage calls named (P1)

- [ ] T008 [US2] summary.cmake CASE ac02: no_usage.count 2 and request_ids equal the two ids in file order; on fixtures/all-excluded.tsv the summary is written with compared 0, share 0, min_margin null and every id named, while the exit stays MG-1153's none_compared; prints "mg_3515 ac02: OK"

## Phase 5: Polish

- [ ] T009 Register `backlog.mg_3515.ac01_summary_over_recorded_calls` and `backlog.mg_3515.ac02_no_usage_calls_named` in tests/evidence/CMakeLists.txt after the MG-1153 loop (~517), same EXE/SRC/WORK pattern plus -DCASE, LABELS evidence, PASS_REGULAR_EXPRESSION per case
- [ ] T010 Re-configure; build mg_evidence through the build token; run `^backlog\.mg_3515\.` and `^evidence\.r8_token_bound` (the MG-1153 byte-equal report must still pass)

## Dependencies

T001 → T002 → T003 → T004 → T005 → T007 → T008 → T009 → T010; T006 [P] any time before T007.
