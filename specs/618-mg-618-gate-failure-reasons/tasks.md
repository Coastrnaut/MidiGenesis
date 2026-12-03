# Tasks: Gate failure reasons (MG-618)

**Input**: Design documents from `specs/618-mg-618-gate-failure-reasons/` (spec, plan, research, data-model,
contracts/gate-reasons.md, quickstart)
**Tests**: Required (constitution V, test-first). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Create MGL gate fixtures `tests/fixtures/mgl/gate/bass_d1.mgl` (bass THEME reaching D1, PROGRAM 38, REGISTER D1..D3) and `tests/fixtures/mgl/gate/bass_e1.mgl` (same, lowest E1, REGISTER E1..D3)

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write Qt-free check `tests/core_standalone/gate_reasons_check.cpp`: instrumentForTrack (bass+38 → synth_bass Program; strings+42 → cello Program; bass+39 → synth_bass RoleDefault; bass+0 (piano program) → RoleDefault), D1 fails naming `28..67` and `PROGRAM 38`, E1 passes, cello note 80 fails naming `cello`, declared REGISTER quoted, multi-reason (missing role + range) both reported, 40 out-of-range notes → 32 note reasons + 1 summary with count 40, drums/exception/enforce=false give no range reason, reversed register ignored, gateReasonsJson empty on pass and lists errors on fail (FR-001..FR-005, FR-010)
- [X] T003 Register `core.gate_reasons` (PASS_REGULAR_EXPRESSION `gate_reasons_check: OK`) and CLI tests `cli.mgl_gate_d1_compile` (regex `gate: fail` and `synth_bass`), `cli.mgl_gate_d1_analyze` (regex `hardGateReasons`), `cli.mgl_gate_e1_compile`, `cli.mgl_gate_e1_analyze` (regex `hardGatePassed.: true`) in `tests/CMakeLists.txt` (FR-006, FR-008)
- [X] T004 [P] Extend `tests/unit/test_mcp_evaluation.cpp` with a gate case: two out-of-range bass notes in one call, every track diagnostic has `track` and `track_index` matching `score.summary` (FR-009)
- [X] T005 Build Release, run the new tests, save the failing output as `.autonomy/evidence/MG-618/red-phase.log`

## Phase 3: User Story 2 - range honours PROGRAM and names the range (P1)

- [X] T006 [US2] Add `RangeSource`, `ResolvedInstrument`, `instrumentForTrack(TrackRole, int program)` to `include/midigenesis/theory/theory.h` and `src/theory/voice_counterpoint_instruments.cpp` (role AND program match, else role default)
- [X] T007 [US2] Add `DeclaredRegister {low, high, text}` ("low <= high (otherwise ignored)"), `GateConfig::declaredRegisters` (by track name) and `maxRangeReasonsPerTrack = 32` to `include/midigenesis/analysis/analysis.h`
- [X] T008 [US2] Rework the range block of `hardGate` in `src/analysis/analysis.cpp`: every out-of-range note up to the cap, then one summary; message per contracts/gate-reasons.md

## Phase 4: User Story 1 - a failed gate explains itself (P1)

- [X] T009 [US1] Add `gateReasonsJson(const Composition&, const GateResult&)` (error diagnostics: code, message, track, tick) in `include/midigenesis/analysis/analysis.h` / `src/analysis/analysis.cpp`
- [X] T010 [US1] `analyze` adds `hardGateReasons` when the gate fails in `src/cli/main.cpp`
- [X] T011 [US1] Export quality report adds `hardGateReasons` when the gate fails in `src/export/package.cpp`
- [X] T012 [US1] `mgl compile` runs the gate with the plan's REGISTERs and prints `gate: fail (N reasons)` plus each reason on failure in `src/cli/mgl_cli.cpp`; exit code unchanged

## Phase 5: User Story 3 - MCP lists every range error with consistent ids (P2)

- [X] T013 [US3] Add `track` and `track_index` to each `evaluate.gate` diagnostic and to its output schema in `src/mcp/evaluation_tools.cpp`; update the description
- [X] T014 [US3] Refresh the tool-list lines of `tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl` and `modern_2026-07-28.expected.jsonl` from the built server and record old/new hashes

## Phase 6: Polish and verification

- [X] T015 Build Release and run `ctest --preset windows-msvc-release -R "gate_reasons|mgl_gate|mcp\.|McpEvaluation|analysis|cli\.mgl|reference_song|export"` (save log)
- [X] T016 Build and run the Qt-free core release (`windows-msvc-core-release`) `core.gate_reasons` and core MGL CLI tests (save log)
- [X] T017 [P] Document gate reasons in the user-facing CLI guide where `hardGatePassed` is shown (`docs/guides/tutorial.md`)
- [ ] T018 Run `ctest --preset windows-msvc-release -R "^(governance|docs)\."`, save evidence summary `.autonomy/evidence/MG-618/README.md`, commit

## Dependencies

T001 → T002..T004 → T005 → T006 → T007 → T008 → T009..T012 → T013 → T014 → T015..T018.
US2 is the foundation of US1's range reasons; US3 depends only on T008.

## Parallel examples

T002 and T004 (different test files); T010 and T011 (different source files) after T009; T017 any time after T012.

## Implementation strategy

MVP = US2 + US1 (the D1 bass explains itself on the CLI). Then US3 for MCP agents.

## Requirement map

FR-001 T002/T008 · FR-002 T002/T006 · FR-003 T002/T008 · FR-004 T002/T012 · FR-005 T002/T008 · FR-006 T003/T010 ·
FR-007 T011/T015 · FR-008 T003/T012 · FR-009 T004/T013 · FR-010 T016

## Phase 7: Convergence

- [ ] T019 Assert in tests/core_standalone/gate_reasons_check.cpp that an exported bundle's quality_report.json carries hardGateReasons for a failing song and omits it for a passing one per FR-007 (partial)
