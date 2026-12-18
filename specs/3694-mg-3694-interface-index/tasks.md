# Tasks: Interface index with unsupported list (MG-3694)

**Input**: specs/3694-mg-3694-interface-index/ (spec.md, plan.md, data-model.md, contracts/interface-index.md)
**Tests**: requested by the spec (FR-009): live check and planted self-test.

## Phase 1: Setup

- [ ] T001 Add the `--print-json FILE` mode to tests/mcp/chart_cli_parity_check.cpp (writes chartCliParityJson(), exits 0)
- [ ] T002 Register the `interface-index` subcommand in tools/repo_check (repo_check.h/.cpp dispatch and tools/repo_check/CMakeLists.txt), new file tools/repo_check/checks/interface_index.cpp

## Phase 2: Foundational

- [ ] T003 Input readers in tools/repo_check/checks/interface_index.cpp: audit JSON (legacy, ia, mcp), parity-map commands, chart-parity JSON, ia-catalogue `feature`, map.json (`mg.interface.index.map/1`), ledger ids and spec_path; missing or unreadable input is exit 2
- [ ] T004 Source walk of src/ and include/ (.cpp, .h) collecting quoted `"mg.<name>/<n>"` literals with their files, and the spec walk of specs/*/spec.md collecting code spans with the lowest folder number per span key; both skip any path containing `holdout`
- [ ] T005 Matcher enumeration from midi::modeName/matcherOf (stop at the first repeated name)

## Phase 3: User Story 1 - owners (P1)

- [ ] T006 [US1] Row builder: kinds cli, studio, mcp (main and review-stdio), mcp-route, ia, schema/sidecar/binding/trace (map families), matcher; identity (kind, program, name) unique; rows sorted by kind, program, name
- [ ] T007 [US1] Owner resolution per FR-005 (map, registry, source-header, spec, implementing-file header) with owner_source; spec_path from the ledger spec_path, else the existing specs/NNN-mg-XXX-* folder; `OWNER unresolved` / `OWNER unknown` defects
- [ ] T008 [US1] Writer: `mg.interface.index/1` with generated_by, counts and rows; LF, two-space indent, trailing newline; `--write`
- [ ] T009 [US1] Hand-edited map tests/governance/interface_index/map.json with the owners derivation cannot find, families (mg.export.occurrences sidecar, mg.binding binding, mg.edit.trace and mg.auto_trace trace) and support entries

## Phase 4: User Story 2 - the check (P1)

- [ ] T010 [US2] Check mode: compare with the committed index; `INDEX missing|extra|changed`, `MAP unknown`; summary line; exit 0/1/2
- [ ] T011 [US2] `--self-test` with six planted cases (missing, extra, changed, unresolved owner, unknown map entry, unsupported row listed) printing `interface-index self-test: OK (<n> cases)`
- [ ] T012 [US2] Driver tests/governance/interface_index/interface_index.cmake (MODE check|write|selftest) and CTest governance.interface_index (label generated-staleness) and governance.interface_index_selftest in tests/mcp/CMakeLists.txt; names in MG_GATE_GOVERNANCE of tests/gate_scope.cmake

## Phase 5: User Story 3 - unsupported listing (P2)

- [ ] T013 [US3] mcp-route rows for chart parity rows with status cli-only (support unsupported, reason the parity note); map support entries (mg.memory.event/1 read-only) applied with reasons

## Phase 6: Polish

- [ ] T014 Generate tests/resources/generated/reference/interfaces/interface-index.json, build Release, run the targeted tests (governance.interface_index*, mcp.chart_cli_parity, governance.r6_studio_action_audit, governance.r8_repo_check_subcommands*, build.tiers)
- [ ] T015 One line in docs/cli/README.md naming the index and how to regenerate it

## Dependencies

T001, T002 → T003-T005 → US1 (T006-T009) → US2 (T010-T012) → US3 (T013) → T014, T015. US3 rows can be built alongside US1.

## Implementation strategy

MVP is US1 plus US2 (index and check); US3 adds the support rows. One file holds the check, so tasks run in order.
