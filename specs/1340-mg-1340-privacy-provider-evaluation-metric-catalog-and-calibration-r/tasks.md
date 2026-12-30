# Tasks: Arm D registration check before a paid run (MG-1340)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/arm-registration-check.md

**Test regex (targeted run)**: `^(backlog\.cap_0054\.ac01_check_paid_arm_d_registration|governance\.(interface_index|r6_test_honesty))$`

Operator/researcher-only (never an agent, never in a test): writing a real registration, running the frozen tool's dry
run, any paid arm D call. Every task below is offline and uses planted records.

## Phase 1: Setup

- [X] T001 Write RESUME.md (stage, open tasks) in specs/1340-mg-1340-privacy-provider-evaluation-metric-catalog-and-calibration-r/RESUME.md (moved out of the repository to C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-1340/RESUME.md)

Notes from the hand-over note of 2026-12-22, word for word:

- T004's helper sits in arm_registration.cpp (`micros`, comment naming worstMicrosOf at real_validation.cpp:471); the
  task text names the source line, not a second copy there.
- `per_brief` is a JSON object (data-model.md); canonical JSON sorts its keys, so "registration order" cannot hold.
- `--json` prints the tool's usual envelope; the compact canonical report with a final LF is the `--out` file.
- Honesty: the test program keys are base names, and `check.cmake` is already reasoned by the r8-s2-ne6-token-bound
  entry (a program may stand in one entry only), so T011's "reviewed entry" is that existing one; renaming the driver
  would give it its own entry.

## Phase 2: Foundational

- [X] T002 Create tools/evidence/arm_registration.cpp with `Command armRegistrationCommand()` (name "arm-registration check", schema `mg.evidence.arm_registration_check/1`, valueOptions registration, dry-run, out; flag json); add it to mg_evidence_lib in tools/evidence/CMakeLists.txt and `all.push_back(armRegistrationCommand())` in tools/evidence/commands.cpp beside the MG-2092 rows
- [X] T003 In tools/evidence/arm_registration.cpp read both files with `readInput` (exit 3 `evidence.io.read` when unreadable) and validate the registration per data-model.md: schema `mg.evidence.arm_registration/1`; "k 1..100"; "1..200 brief ids, each unique"; "repairs must be 0"; arm, model, effort non-empty; "registered_worst_usd >= 0, finite"; "cap_usd > 0, finite"; validate the dry run (schema `mg.real.dry_run/1`, non-empty `cells` array); any failure exit 3 `evidence.arm_registration.malformed` naming the field
- [X] T004 `micros(x) = ceil(x * 1e6 - 1e-6)` helper with a comment naming `worstMicrosOf` in tests/tools/real_validation.cpp:470

## Phase 3: User Story 1 - plan count per brief (P1)

**Independent test**: `backlog.cap_0054.ac01_check_paid_arm_d_registration` (count cases)

- [X] T005 [US1] Rules R1..R10 of data-model.md in tools/evidence/arm_registration.cpp, in order: command "bench", not mock, sent 0 and every transport_spy counter 0, verdict "accepted", model and effort equal, dry-run repairs 0, every cell's arm equals the registration arm, no unregistered prompt, per registered brief cell count == k (each failing brief with found and expected), no repeated seed within a brief; brief and cell order ignored
- [X] T006 [P] [US1] Planted fixtures in tests/evidence/arm_registration/fixtures/: `match` (6 briefs P001..P006 x 10 seeds, matching budget), `k-minus-1` (P004 has 9 cells), `seed-repeat`, `other-arm`, `unregistered-brief`, `repairs-1`, `model-differs`, `mock`, `sent-1`, `verdict-refused`, `not-bench`, plus malformed `dup-brief`, `k-0`, `no-cells`, `wrong-schema`; each a `<name>.registration.json` + `<name>.dry-run.json` pair

## Phase 4: User Story 2 - budget matches (P1)

**Independent test**: `backlog.cap_0054.ac01_check_paid_arm_d_registration` (budget cases)

- [X] T007 [US2] Rules R11..R13 in tools/evidence/arm_registration.cpp: |micros(run_worst_usd) - sum micros(cell worst_usd)| <= cell count (`budget_sum`); |micros(run_worst_usd) - micros(registered_worst_usd)| <= cell count (`budget_registration`); micros(run_worst_usd) <= micros(cap_usd) (`budget_cap`)
- [X] T008 [P] [US2] Budget fixtures in tests/evidence/arm_registration/fixtures/: `sum-off` (total 2 micro-dollars per cell above the sum), `rounding-ok` (60 cells, total off by 60 micros: accepted), `registered-differs`, `over-cap`
- [X] T009 [US2] Report and exits in tools/evidence/arm_registration.cpp per contracts/arm-registration-check.md: report fields of data-model.md (compact canonical JSON with `--json`, else the one-line text plus one line per reason), `--out` written with `atomicWrite`, exit 0 accepted, 7 refused with every failing code `evidence.arm_registration.<rule>` in rule order; no program start, no environment or credential read, no network

## Phase 5: Polish

- [X] T010 tests/evidence/arm_registration/check.cmake (first line `cmake_minimum_required(VERSION 3.25)`): runs every fixture pair, expects exit 0 for `match` and `rounding-ok`, exit 7 with the named code for each fault (`k-minus-1` must name P004, found 9, expected 10), exit 3 for the malformed ones; byte-identical inputs before and after; also fails when tools/evidence/arm_registration.cpp includes proc.h or a network header or calls `launch` or `std::system` (SC-004); collects failures, ends with message(FATAL_ERROR) on any, else prints "arm registration: OK"
- [X] T011 Register `backlog.cap_0054.ac01_check_paid_arm_d_registration` in tests/evidence/CMakeLists.txt (`-DEXE=$<TARGET_FILE:mg_evidence> -DSRC=${CMAKE_CURRENT_LIST_DIR}/arm_registration -DTOOLSRC=${PROJECT_SOURCE_DIR}/tools/evidence -DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0054_arm_d`, LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION "arm registration: OK"); add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted) and a reviewed entry to tests/r6/end_user_paths/honesty-reasons.json
- [X] T012 (2026-12-25: gate 4c, run 20261225T034316Z, and windows-ci run 51726190600; see plan.md Results) Run `interface_index.cmake -DMODE=check` (regenerate tests/resources/generated/reference/interfaces/interface-index.json only if it reports the new schema or command); `mg_repo_check cmake-script-policy` OK; build `mg_evidence`, run the test regex above; fill plan Results in specs/1340-mg-1340-privacy-provider-evaluation-metric-catalog-and-calibration-r/plan.md

## Dependencies

T002 -> T003 -> T004 -> US1 (T005) and US2 (T007) -> T009 -> T010 -> T011 -> T012. Fixtures T006 and T008 [P] can be
written beside the code (separate files).

## Strategy

MVP is US1 (the k-1 planted fault). US2 adds the budget rules. No splits.

## Phase 6: Convergence

- [x] T013 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: backlog.cap_0054.ac01_check_paid_arm_d_registration no. 5046 Passed, pair effort-differs) Plant a dry run whose effort alone differs from the registration and expect evidence.arm_registration.model per FR-003 (partial)
- [x] T014 (the same log and test, no. 5046, pair two-faults) Plant a record with two faults and check that both reasons are listed per FR-006 (partial)

## Gate 4c review (2026-12-25)

- T012 (closed later the same day, plan.md Results): the regex tests (backlog.cap_0054.ac01_check_paid_arm_d_registration, governance.interface_index, governance.r6_test_honesty) passed in gate 4c, but governance.cmake_script_policy is not in the gate's product run and plan.md has no Results section.
- T013, T014 open: the effort-only and two-fault plants are not written.
