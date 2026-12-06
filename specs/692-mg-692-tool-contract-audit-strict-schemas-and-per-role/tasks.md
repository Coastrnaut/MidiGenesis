# Tasks: Tool contract audit: strict schemas and per-role subsets (MG-692)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/toolsafety-audit.md, quickstart.md
**Tests**: requested (three named tests, written first)

## Phase 1: Setup

- [x] T001 Create tests/cli/studio/toolsafety/toolsafety.cmake (included from tests/CMakeLists.txt after provider.cmake) registering `core.r6_tool_contract_audit` (mg_core_tests r6_toolsafety_audit_check core), `governance.r6_role_subset_census` (mode census with tests/cli/studio/toolsafety/census.golden.json, labels governance) and, when midigenesis_ws is a target, `cli.r6_toolsafety_audit` (mode cli, Qt bin folder on PATH); PASS regex "r6_toolsafety_audit_check: OK <mode>"

## Phase 2: Foundational

- [x] T002 Add src/cli/studio_toolsafety.h: `ToolView` (name, source "registry"|"song", hosts, grant ""|"merge", sideEffect name, capabilities, inputSchema, description), `ToolAuditInput` (tools, roles, roleRegistry pointer), `shippedAuditInput()`, `runToolAudit(const ToolAuditInput&)`, census format constant `mg.toolsafety.census` v1; declare `void addToolSafetyCommands(Registry&)` in src/cli/studio_core.h and call it once in src/cli/studio_commands.cpp

## Phase 3: User Story 1 - census of every reachable tool (P1)

- [x] T003 [US1] Write mode `core` in tests/cli/studio/toolsafety/toolsafety_audit_check.cpp: shipped input passes (0 findings, pass true), 20 roles, every registry tool of both hosts and every song tool listed exactly once, merge tools with grant "merge", two runs give equal bytes
- [x] T004 [US1] Implement `shippedAuditInput()` and the tool rows of `runToolAudit` (fields of data-model.md: hosts sorted, class from side effect, song class mapping read/analyze -> read_only and propose -> candidate_write, mutating = project_mutation, schema_sha256 and description_sha256 of canonical dumps) in src/cli/studio_toolsafety_audit.cpp

## Phase 4: User Story 2 - role subset rules (P1)

- [x] T005 [US2] Add role cases to mode `core`: planted role entry `song.merge` gives `role.mutating` naming role and tool; 21 entries give `role.too_many_strict`; unknown tool gives `role.unknown_tool`
- [x] T006 [US2] Implement role rows (kind, workspace_tools, session_tools, strict_count = max, classes, tools) and the role checks (`role.unknown_tool`, `role.class`, `role.mutating` for project_mutation/export class or project.mutate/export.render capability, `role.too_many_strict` per binding > 20, `role.contract` from mcp::validateRoleToolSets) in src/cli/studio_toolsafety_audit.cpp

## Phase 5: User Story 3 - open or unbounded schemas fail (P1)

- [x] T007 [US3] Add schema cases to mode `core`: injected tool with an open nested object gives `tool.open_schema` with tool and path; unbounded string gives `tool.unbounded`; required name missing gives `tool.required_missing`; `auditFailure` on the failing census gives code `studio.toolsafety.audit_failed` whose message starts with the finding count
- [x] T008 [US3] Implement the independent schema walk (root, properties, items, anyOf/oneOf; additionalProperties false, maxLength, maxItems, required names; unbounded_numbers count) and the `toolsafety audit` command row (song optional, exit codes 0 1 2 5, exit 5 `studio.toolsafety.audit_failed` with "N finding(s): ..." first ten, human summary line, catalog record with example) in src/cli/studio_toolsafety_audit.cpp

## Phase 6: User Story 4 - golden census and drift (P2)

- [x] T009 [US4] Write modes `census` (in-process census vs golden bytes; first differing line and the update command on mismatch; `--write` regenerates) and `cli` (midigenesis_ws studio toolsafety audit --json: exit 0, envelope ok, result equals the golden census) in tests/cli/studio/toolsafety/toolsafety_audit_check.cpp
- [x] T010 [US4] Generate and commit tests/cli/studio/toolsafety/census.golden.json with the `--write` mode

## Phase 7: Polish

- [x] T011 [P] Docs: command-group sentence in docs/cli/README.md, command row in docs/lab/reference/cli/studio-cli.md, regenerate docs/lab/reference/cli/command-catalog.md (`mg_core_tests r6_studio_catalog_check docs ... --write`)
- [x] T012 Test-count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_tool_contract_audit|cli\.r6_toolsafety_audit|governance\.r6_role_subset_census)"` lists 3
- [X] T013 Run the three named tests, then (after the final merge of the feature group) the full Release ctest through the build token; evidence under .autonomy/evidence/MG-692/
- [x] T014 Checklists 0 unchecked; converge

## Dependencies

T001, T002 first; US1 (T003-T004) before US2/US3 (they extend the same audit function); US4 after US1-US3 (golden reflects the final census); T011-T014 last.

## Parallel examples

T011 (docs) can run beside T009/T010. Story tests T003, T005, T007 are in one file and run sequentially.

## Implementation strategy

MVP: US1 (census). Then US2 and US3 (the failure paths), then the golden census (US4) and docs.
