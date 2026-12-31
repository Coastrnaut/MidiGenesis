# Tasks: Tokenizer bound report, E >= billed (compared as B_ue)

**Input**: Design documents from `specs/1153-mg-1153-tokenizer-bound-report-e-billed/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/token-bound.md, quickstart.md

**Tests**: required (spec FR-007, constitution V). Planted fixtures only; never the holdout, the frozen bin-root, the
freeze worktree, reserve-build binaries or MidiGenesis-out run folders. No provider call, no key file.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Compare the 14-column list in specs/1153-mg-1153-tokenizer-bound-report-e-billed/data-model.md with the usage and E fields specified by MG-1134 (its specs/ folder once it exists); record "same" or the differences in specs/1153-mg-1153-tokenizer-bound-report-e-billed/research.md D1, and edit data-model.md and contracts/token-bound.md before any parser code if names differ; if MG-1134 is not yet specified, record "MG-1134 unspecified, provisional list kept" and continue (plan, Dependencies)
- [X] T002 Create the fixture folder tests/evidence/token_bound/fixtures/ with prices.json (`mg.token_bound.prices/1`, `dated` 2026-12-01, input 15000000 and output 75000000 micro-USD per Mtok, allowed classes `input`, `cache_read`, `cache_write_5m`, `output`, allowed tiers `standard`/`none`, fee `web_search` 10000) and ended-lanes.tsv (header `lane<TAB>end_record_sha256`, lanes `L1` and `L2` with 64-lowercase-hex planted hashes); both formats exactly as in contracts/token-bound.md and data-model.md

## Phase 2: Foundational

- [X] T003 Add tools/evidence/token_bound.cpp with `Command tokenBoundCommand()` (name `token-bound`, options `--check`, `--in`, `--prices`, `--ended-lanes`, `--out`, `--json`), argument checks (exit 2 `evidence.usage.argument`, including a missing `--check`) and the forbidden-path refusal (exit 7 `token_bound.forbidden_path` when a lower-cased path contains `holdout`, `bin-root`, `freeze` or `reserve-build`, before any file is opened), per contracts/token-bound.md steps 1-2
- [X] T004 Register `tokenBoundCommand()` in tools/evidence/commands.cpp (`builtinCommands()`, comment `// MG-1153 (token_bound.cpp)`) and add token_bound.cpp to the mg_evidence sources in tools/evidence/CMakeLists.txt
- [X] T005 Add the test scaffolding in tests/evidence/CMakeLists.txt: `evidence.r8_token_bound` running tests/evidence/token_bound/check.cmake (PASS_REGULAR_EXPRESSION `r8_token_bound: OK`) and `evidence.r8_token_bound_refusals` running tests/evidence/token_bound/refusals.cmake (`r8_token_bound_refusals: OK`), label `evidence`, TIMEOUT 300, each with `-DEXE=$<TARGET_FILE:mg_evidence>`, `-DSRC` and its own `-DWORK` under `${CMAKE_BINARY_DIR}/evidence/`

**Checkpoint**: `mg_evidence --help` lists `token-bound`; the command refuses forbidden paths and missing options.

## Phase 3: User Story 1 - Check that the bound covers B_ue on every row (P1) MVP

**Goal**: per-row B_ue, check (i), margins, exit 0/5 naming failing rows.
**Independent Test**: all-pass fixture exits 0 with margins and the minimum-margin row; one-row-fail exits 5 naming `r03`; the planted cache-write premium fails check (i) naming `cache_write_1h`.

### Tests for User Story 1

- [X] T006 [P] [US1] Write planted usage fixtures in tests/evidence/token_bound/fixtures/: pass.tsv (4 rows, every margin > 0, lane L1), one-fail.tsv (row `r03` with E one micro-USD under B_ue), tie.tsv (E = B_ue), cache-write-1h.tsv (non-zero `cache_write_1h`), size-tier.tsv (`size_tier` = `long_context`), fee.tsv (`fees` = `web_search:2`, E covers the fee exactly), no-usage.tsv (one compared row plus one row of all `-` usage, tier and fee fields), all-excluded.tsv (only `-` rows); header exactly the 14 columns of data-model.md in order, B_ue values computed by hand in a comment-free companion file expected-margins.txt
- [X] T007 [US1] Write tests/evidence/token_bound/check.cmake: run each T006 fixture and assert exit code and error code per quickstart.md (0 pass, tie, fee, no-usage; 7 `token_bound.row_fail` naming `r03` for one-fail; 7 `token_bound.class_unpriced` naming `cache_write_1h` and `size_tier=long_context`; 7 `token_bound.none_compared` for all-excluded), assert the per-row margins equal expected-margins.txt, and print `r8_token_bound: OK`; it must fail before T008-T010 exist

### Implementation for User Story 1

- [X] T008 [US1] In tools/evidence/token_bound.cpp parse prices.json strictly (`mg.token_bound.prices/1`; unknown or missing keys exit 7 `token_bound.prices_invalid`) and the ended-lanes list ("sha256 64 lowercase hex; duplicate lanes refused", exit 7 `token_bound.lanes_invalid`)
- [X] T009 [US1] In tools/evidence/token_bound.cpp parse usage rows per data-model.md ("decimal digits only; no sign, no point"; `request_id` "non-empty, unique in the file"; `fees` "`none`, `-` or `name:count;name:count`") and classify each row as compared or excluded (all usage, tier and fee fields `-`)
- [X] T010 [US1] In tools/evidence/token_bound.cpp implement check (i) (non-zero count of a class outside `allowed_usage_classes`, a tier value outside `allowed_tiers`, or an unknown fee name fails the row with the class named) and B_ue per contracts/token-bound.md (per-class ceil, checked uint64 multiply/add, signed checked margin), then exit 0 / 5 with `token_bound.row_fail`, `token_bound.class_unpriced` or `token_bound.none_compared`, listing every failing request id and reason in the message

**Checkpoint**: `evidence.r8_token_bound` outcome cases pass (report content checked in US3).

## Phase 4: User Story 2 - Only pre-fixed cost fields are read, never outcomes (P1)

**Goal**: any column outside the list, and every invalid input, is refused before computation.
**Independent Test**: extra `q10` column refused with the column named; missing column refused; unended lane refused.

### Tests for User Story 2

- [X] T011 [P] [US2] Write refusal fixtures in tests/evidence/token_bound/fixtures/: extra-q10.tsv, extra-score.tsv, missing-column.tsv (no `cache_read`), unended-lane.tsv (lane `L9`), overflow.tsv (count 18446744073709551615 at a non-zero rate), negative.tsv, non-integer.tsv (`12.5`), empty.tsv (header only), duplicate-id.tsv, field-count.tsv, partial-usage.tsv (some usage fields `-`)
- [X] T012 [US2] Write tests/evidence/token_bound/refusals.cmake: each T011 fixture gives the exit code and error code of contracts/token-bound.md step 6-8 (7 `token_bound.extra_column` naming `q10`/`score`, 7 `token_bound.missing_column`, 7 `token_bound.lane_not_ended`, 7 `token_bound.overflow`, 7 `token_bound.bad_value`, 7 `token_bound.no_rows`, 7 `token_bound.partial_usage`), a missing `--check` exits 2, a `--in` path containing `holdout` exits 7 `token_bound.forbidden_path`, and no `--out` file exists after any refusal; print `r8_token_bound_refusals: OK`

### Implementation for User Story 2

- [X] T013 [US2] In tools/evidence/token_bound.cpp check the header against the exact 14-column list in order (extra column exit 7 `token_bound.extra_column`, missing exit 7 `token_bound.missing_column`, each naming the column) before reading any row, and refuse rows per contract step 7 (bad value, partial usage, duplicate id, field count, unended lane exit 7 `token_bound.lane_not_ended`) and overflow per step 8, with no report written on any refusal

**Checkpoint**: `evidence.r8_token_bound_refusals` passes.

## Phase 5: User Story 3 - The report states its scale reference and is not a tuning tool (P2)

**Goal**: deterministic report with label, field list, input hashes and bound versions; no writing option.
**Independent Test**: report carries the label, field list, three input sha256 values and bound versions; reruns are byte-equal; `--help` shows no writing option other than `--out`.

- [X] T014 [P] [US3] Add tests/evidence/token_bound/fixtures/expected-pass.json (the canonical `mg.token_bound.report/1` for pass.tsv, written by hand from data-model.md) and extend tests/evidence/token_bound/check.cmake: the pass.tsv report equals expected-pass.json byte for byte, two runs give byte-equal reports, the report holds `label` "scale reference, not tuning", `field_list`, `inputs` with three sha256 values and base names only, and `bound_versions`; `mg_evidence token-bound --help` lists only the options of T003
- [X] T015 [US3] In tools/evidence/token_bound.cpp write the report per data-model.md (canonical JSON via canonjson.h, rows in input order, `min_margin`, `counts`, `result`, no timestamps, no absolute paths) on exit 0 and 5 only, and put `result`, `counts`, `min_margin` and the report sha256 in the `--json` envelope

**Checkpoint**: both CTests pass; quickstart.md table holds.

## Phase 6: Polish and cross-cutting

- [X] T016 Run the targeted tests (cycle-time rule 2) through the test token: `ctest --preset agent-ninja-release -R "^evidence\.r8_token_bound|^evidence\.r7_skeleton$|^governance\.r7_evidence_no_qt$" --timeout 900` and `-R "^(governance|docs)\."`; record logs for the gate; repeat the T001 column comparison against MG-1134 and stop for a spec edit if it now differs
- [X] T017 Update specs/1153-mg-1153-tokenizer-bound-report-e-billed/quickstart.md if any fixture name or code changed during implementation

## Dependencies

- T001 before T009/T013 (column names). T002 before T006/T011.
- T003 -> T004 -> T005 (foundation) before every story phase.
- US1 (T006-T010) before US3 (report content builds on rows). US2 (T011-T013) needs only Phase 2 and T009.
- Polish after all stories.

## Parallel opportunities

- T006, T011 and T014 (fixture files, disjoint) can be written in parallel once T002 is done.
- Code tasks share tools/evidence/token_bound.cpp and run in order.

## Implementation strategy

MVP = Phases 1-3 (bound check with exit 0/5). Then US2 refusals, then US3 report determinism. One commit per task
group; the feature's own tests plus the targeted set before handing back.

## Implement notes (2026-12-10, slot-1 group S2)

- T007's text says "7 `token_bound.row_fail`"; the contract, the quickstart and the MG-1023 table (lead decision:
  5 fail, 7 refusal) say 5. The test asserts 5 for `row_fail`, `class_unpriced` and `none_compared`, and 7 for every
  input refusal.
- The tests read error codes from the `--json` envelope (`"code": ...`). Without `--json`, the CLI prints only
  `error: <message>` (MG-906 output rules).
- T017: quickstart.md needed no change.


**Finish notes (2026-12-11):** targeted run after `git merge origin/main` (log build/s2_targeted.log in slot-1, 1587 tests, regex `^(core|cli|listen|studio|evidence|oracle|ne5|ne6|governance|docs|mcp)\.`): every test of this feature passed. The 8 failures were load timeouts (r6_ledger_cpp_record_diff, r6_repo_check_helpers, r7_tests_no_holdout_names; all pass on rerun), a stale README status count from round8/specs (fixed in 788ba6f8b), missing pin classes and test-honesty reasons for the S2 fixtures (fixed), the MG-1140 listen error rows not read by core.r6_exit_table_unified (one-line parse fix), and governance.r6_evidence_build_record (build inputs changed after the freeze by commits outside this group; not caused by S2).

**T016 note:** MG-1134 is still not in the tree, so the T001 column comparison is unchanged (research.md D1); repeat it when MG-1134 lands.

## Phase 7: Convergence

- [x] T018 (2026-12-30; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-g22-c.md, second part, sha256 e1ab6dd818, read at 7d63e7d777; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt: research.md D1, "T018": the lists are the same, no gap; the sentence below on run totals is out of date) Repeat the T001 comparison of the 14-column list with MG-1134, whose spec now exists (specs/1134-mg-1134-fullsong-records-resume). It records only run totals in `generation.usage` and no per-request bound E, lane, cache-write duration, tier or fee field. Record the differences in research.md D1 and raise the missing per-request fields to the lead as an MG-1134 acceptance gap, per the spec Assumptions and plan "Dependencies and divergence" (partial)
