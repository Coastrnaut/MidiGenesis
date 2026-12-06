# Tasks: Diagnostic code registry and diagnostic-quality census (MG-735)

**Input**: spec.md, plan.md, data-model.md, contracts/diagnostic-registry.md
**Tests**: required (test-first): core.r6_mgl_diag_registry, core.r6_mgl_diag_quality, governance.r6_mgl_diag_registry_fresh

## Phase 1: Setup

- [X] T001 Register the three tests in tests/core/CMakeLists.txt (programs r6_mgl_diag_registry, r6_mgl_diag_quality, r6_mgl_diag_registry_fresh from tests/r6/mgl/diagnostics/*.cpp, linked to mg_core, PASS_REGULAR_EXPRESSION "<name>: OK", TIMEOUT 900) (src/mgl sources are globbed: re-configure only)

## Phase 2: Foundational

- [X] T002 Declare the API in include/midigenesis/mgl/diagnostic_registry.h: DiagnosticCodeInfo (code unique; stage one of the 18 plan stages; severity error|warning|note; hint always|sometimes|never; rule; templ; unreachable "" or reason, `dead:` prefix when no emitter), DiagnosticSeed, diagnosticRegistry(), findDiagnosticCode(), diagnosticStages(), scanDiagnosticCodes(text), nonDiagnosticKeys(), checkRegistry(entries), diagnosticRegistryJson(), CensusReport and runDiagnosticCensus()

## Phase 3: User Story 1 - every emitted code is registered (P1)

- [X] T003 [US1] Write tests/r6/mgl/diagnostics/registry_check.cpp first: scan ROOT/src/mgl/*.cpp and *.h, every code registered; planted unregistered code detected by name; duplicate code and unknown stage detected; every entry has a seed or an `unreachable` note; every field non-empty
- [X] T004 [US1] Implement the registry table, scan, check and JSON export in src/mgl/diagnostic_registry.cpp (production from the MG-724 table codes/follow lists, else rule family)

## Phase 4: User Story 2 - diagnostic quality is a number (P1)

- [X] T005 [US2] Write tests/r6/mgl/diagnostics/quality_check.cpp first: every seeded code reached >= 25 times; Q1..Q4 rates with Wilson 95% intervals per code and per stage; a seed without span is reported malformed and Q2 not scored; a seed whose code is not produced counts as unreached; warnings and notes in their own block; two runs byte-identical; registry severity and hint flags agree with the observation; committed table equal to the generated one (`--write` regenerates)
- [X] T006 [US2] Implement the seed table, pipelines (plan, jsonschema, migrate, format, tx, midi), MG-726 invalid-case attribution, scoring and report in src/mgl/diagnostic_census.cpp
- [X] T007 [US2] Generate docs/lab/engineering/rounds/round6/mgl-diagnostic-quality.md with `mg_core_tests r6_mgl_diag_quality ROOT --write`

## Phase 5: User Story 3 - published files stay fresh (P2)

- [X] T008 [US3] Write tests/r6/mgl/diagnostics/fresh_check.cpp: committed docs/mgl/grammar/diagnostics.json equals diagnosticRegistryJson().dump(2)+LF; planted one-byte difference detected with the regeneration command; `--write` regenerates
- [X] T009 [US3] Generate docs/mgl/grammar/diagnostics.json with `mg_core_tests r6_mgl_diag_registry_fresh ROOT --write`

## Phase 6: Polish

- [X] T010 Test-count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_mgl_diag_registry|core\.r6_mgl_diag_quality|governance\.r6_mgl_diag_registry_fresh)"` gives Total Tests: 3; run them
- [X] T011 Update the pins manifest if governance.r6_pin_manifest classes the new generated files (cmake goldens_update CLASS=pins), and any count markers that list MGL docs
- [X] T012 Write evidence under .autonomy/evidence/MG-735/ (command, exit code, log sha256, revision); checklists 0 unchecked; full Release ctest at the group end

## Dependencies

T001-T002 before all; US1 (T003-T004) before US2 (T005-T007, the census needs the registry) and US3 (T008-T009, the export needs seeds); Polish last.

## Parallel examples

T003 and T005 and T008 are disjoint test files ([P] possible once T002 exists).

## Implementation strategy

MVP = US1 (registry and scan); then the census; then the published files.

## Converge (2026-12-06)

Assessed the code against spec, plan and tasks after the group merge of main: no unbuilt requirement remains; no task appended. Full Release ctest at the merged revision 1435/1439 (failures not from this group: research.r6_e15 fails on main; test_local_detect and test_campaign pass alone; governance.r6_pin_manifest fixed by the MG-734 pins rule, governance and docs 216/216 after). Evidence: .autonomy/evidence/<id>/agent-slot4/.
