# Tasks: MG-2632 Omitted-target baseline for adherence attainment

**Input**: Design documents from `specs/2632-mg-2632-extends-mg-668-adherence-instrument-in-the-studio-cli-and-mc/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/baseline.md

**Tests**: requested (`backlog.r8_359.ac02`, planted fault: baseline absent).

**Lead note (implement)**: the test is registered in tests/adherence.cmake beside the MG-668 checks instead of tests/cli/CMakeLists.txt (it links mg_studio_cli and mg_mcp like them).

## Phase 1: Setup

- [ ] T001 Confirm AC-1/AC-8 coverage in the MG-668 tests: `cli.r6_studio_adherence` (harmony_up: declared key C major kept, notes-only key margin non-zero; realised_key evidence notes_only) and `mcp.r6_evaluate_adherence` (realised_key notes_only beside shipped label) in tests/cli/studio/adherence/r6_studio_adherence.cmake and tests/core_standalone/r6_evaluate_adherence_check.cpp

## Phase 2: Foundational

- [ ] T002 Declare `Json adherenceBaselineJson(const Json& instrumentReport)` and the default constants (tempo 120, metre "4/4", key "C major") in include/midigenesis/analysis/brief_adherence.h
- [ ] T003 Implement it in src/analysis/adherence/adherence_baseline.cpp: parts plan_vs_brief then score_vs_plan; for each field with `given: true` count `given`/`passed`; tempo/metre/key fields get an entry `{part, field, requested, default, target_is_default, pass}`; "pass: null counts as given, not passed"; tempo compared numerically, metre and key as text; `given_beyond_default`/`passed_beyond_default` exclude default-valued targets; `defaults` and `note`

## Phase 3: User Story 1 - see which passes would have happened anyway (P1)

- [ ] T004 [US1] `--baseline` (boolean param `baseline`) in src/cli/studio/studio_adherence.cpp: `j["baseline"] = adherenceBaselineJson(j)` after the report is built (before inputs/findings are attached; computed from the report fields only); catalog params, output `baseline` object and one example
- [ ] T005 [US1] MCP `evaluate.adherence`: input `baseline` (boolean) and `instrument.baseline` in the output schema, src/mcp/tools/evaluation_tools.cpp (only when `plan` is given)
- [ ] T006 [US1] Acceptance check tests/core_standalone/adherence_baseline_check.cpp (mg_core_tests program `adherence_baseline_check`): (a) plan TEMPO 120, METER 4/4 realised from itself with --baseline -> tempo and metre entries target_is_default true, pass true, not counted beyond default; (b) METER 3/4 plan -> metre target_is_default false and counted; (c) a brief stating key C major -> key entry target_is_default true; (d) MCP evaluate.adherence with plan and baseline true gives the same baseline object as the CLI; register `backlog.r8_359.ac02` in tests/cli/CMakeLists.txt

## Phase 4: User Story 2 - reports unchanged without the flag (P1)

- [ ] T007 [US2] In the same check: without the flag no `baseline` key and the report equals the flagged report minus `baseline`; outcome and failed_fields equal with and without the flag; existing `cli.r6_studio_adherence`, `mcp.r6_evaluate_adherence`, `core.r6_adherence_planted` pass unchanged

## Phase 5: Polish

- [ ] T008 Regenerate the studio catalogs (command-catalog.md, cli-reference.md) and any generated MCP tool reference with their tools
- [ ] T009 Document `--baseline` in docs/cli/README.md (adherence section)
- [ ] T010 Governance: core-step dropped row for backlog.r8_359.ac02 (tests/governance/gate_core_step/core-step-dropped-tests.tsv), honesty reason if needed, interface index regenerated if needed
- [ ] T011 Build and run the targeted tests (quickstart.md); planted fault (baseline call removed) fails (a)

## Dependencies

T001 -> T002 -> T003 -> T004/T005 -> T006/T007 -> T008-T011.

## Parallel examples

- T004 (studio_adherence.cpp) and T005 (evaluation_tools.cpp) after T003.

## Implementation strategy

MVP = T002-T004 + T006; MCP parity (T005) in the same pass; split items stay unbuilt.
