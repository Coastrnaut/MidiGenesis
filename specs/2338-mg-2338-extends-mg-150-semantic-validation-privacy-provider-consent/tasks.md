# Tasks: MG-2338 Close threats T01 and T20 (extends MG-150)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/threat-register-change.md

**Feature test regex**: `^(backlog\.r8_065\.ac01|governance\.threat_model(_negative)?|docs\.guide_privacy_security)$`

**Planted faults** (research.md R3):
- V1 the compile path skips `validateSemantics` -> `backlog.r8_065.ac01` fails.
- V2 the MGL transaction stages without validation -> ac01 fails.
- V3 the register cites an unregistered test name -> `governance.threat_model` fails.
- V4 the guide's threat-table row for T01 or T20 cites a test that is not a register test of that threat ->
  `docs.guide_privacy_security` fails (tools/repo_check/checks/guide_facts.cpp threatRule).

Tests are requested (FR-008).

## Phase 1: Audit

- [X] T001 Confirm the R1 path table in `specs/2338-mg-2338-extends-mg-150-semantic-validation-privacy-provider-consent/research.md` by reading src/mgl/compiler.cpp, src/mgl/transaction.cpp, src/mcp/tools/authoring_tools.cpp, src/mcp/workspace.cpp, src/orchestration/state.cpp and src/orchestration/autonomy/autonomy_loop.cpp, and by listing every caller of the two functions; record each path's validation point (file:line) or "missing" (reader tick01, 2026-12-24: research.md:3-21, no path missing)

## Phase 2: User Story 1 - No unvalidated model change reaches the score (P1)

- [X] T002 [US1] For each path marked "missing" in T001 (the audit found none, so nothing was added), add one `mgl::validateSemantics` call before staging (error diagnostics refuse, warnings travel with the proposal); if a fix is larger than one guard, stop and propose a split id in spec Notes (reader tick01, 2026-12-24: no path missing per research.md:20; backlog.r8_065.ac01 Passed on all five paths)
- [X] T003 [US1] Write `tests/core_standalone/model_mgl_validation_check.cpp`: per path, a mock model change naming an unknown track and one with contradictory constraints are refused with diagnostics and leave branch heads unchanged; a valid control becomes a proposal; a stored workspace with an earlier accepted change opens and replays unchanged (FR-010); prints `model_mgl_validation_check: OK` (reader tick01, 2026-12-24: tests/core_standalone/model_mgl_validation_check.cpp; backlog.r8_065.ac01 Passed)
- [X] T004 [US1] Register in `tests/workspace_bridges.cmake` (beside the MCP authoring check, which links mg_mcp): `mg_test_program(mg_core_tests model_mgl_validation_check core_standalone/model_mgl_validation_check.cpp)`, `add_test(NAME backlog.r8_065.ac01 ...)` with `PASS_REGULAR_EXPRESSION "model_mgl_validation_check: OK"` (reader tick01, 2026-12-24: tests/workspace_bridges.cmake:77-82; backlog.r8_065.ac01 Passed)

## Phase 3: User Story 2 - Register and guide report the truth (P1)

- [X] T005 [US2] In `docs/architecture/threat-register.json` reword the T01 mitigation to "MGL semantic validation of every model-authored MGL plan or patch before it reaches the score" and set it to `implemented` with test `backlog.r8_065.ac01`; set T20 "Transactional MGL patches" to `implemented` with `test_mgl_transaction::atomicityAtEveryPosition`, `test_mgl_transaction::randomTransactionsProperty`, `test_mgl_patch::randomPatchProperty`, and "MGL robustness fuzzing" to `implemented` with `test_mgl_robustness::adversarialCasesFailBounded`, `test_mgl_robustness::textAndJsonFuzzCampaign`, `cli.r6_mgl_fuzz_modes`; remove their `feature` keys (reader tick01, 2026-12-24: docs/architecture/threat-register.json:18-23, :132-137; governance.threat_model Passed)
- [X] T006 [US2] Regenerate `tests/resources/generated/engineering/security/threat-model.md` with `mg_repo_check threat-model --root <slot> --write` (reader tick01, 2026-12-24: threat-model.md:74; governance.threat_model Passed)
- [X] T007 [US2] Update `docs/guides/privacy-security.md` (the "Open threats" paragraph at line 399 and the "Threat model alignment" table rows for T01 and T20) to name them as mitigated, citing only register tests of each threat (reader tick01, 2026-12-24: docs/guides/privacy-security.md:691, :695, :705; docs.guide_privacy_security Passed)

## Phase 4: Polish

- [X] T008 Run the feature regex through the test token; add a `core-step-dropped-tests.tsv` row only if the core filter drops ac01 (reader PL, 2026-12-24: plant log spec-handover/MG-2338-plants-run-2026-12-24/baseline-524b996a.log: the feature regex, 4 of 4 passed)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008. T005-T007 must land only after T003 passes (no claim before proof).

## Implementation Strategy

Audit first; if every path already validates, US1 is a test-only increment and the feature is about 2 hours.
