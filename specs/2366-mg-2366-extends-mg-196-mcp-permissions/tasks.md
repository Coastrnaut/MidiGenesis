---

description: "Task list for MG-2366"
---

# Tasks: MCP resources offered and read only under a read-only grant (MG-2366)

**Input**: Design documents from `specs/2366-mg-2366-extends-mg-196-mcp-permissions/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/resource-grants.md

**Tests**: requested by the spec (FR-007, test `backlog.r8_093.ac01`).

## Phase 1: Setup

- [X] T001 Write `RESUME.md` in specs/2366-mg-2366-extends-mg-196-mcp-permissions/ (done, next step, commands)

## Phase 2: Foundational

- [X] T002 Add `std::string capability;` to `StaticResource`, the constant `kSummaryTemplateCapability` ("score.read"), and the policy overloads `resourceListJson(const PermissionPolicy&)` and `resourceTemplateListJson(const PermissionPolicy&)` in include/midigenesis/mcp/resources.h ("capability: exactly one of the default read grants")
- [X] T003 Set `capability = "catalog.read"` on the four fixed resources and make the read path use `r.capability` and `kSummaryTemplateCapability` in src/mcp/resources.cpp

## Phase 3: User Story 1 - A client is offered only what it may read (P1)

**Goal**: lists contain only granted entries; reads answer only offered URIs.
**Independent Test**: in-process server with `catalog.read` withdrawn, then granted.

- [X] T004 [US1] Filter the fixed list by `policy.granted(r.capability)` and the template list by `kSummaryTemplateCapability`; keep the no-argument forms on the default policy, in src/mcp/resources.cpp
- [X] T005 [US1] Pass `options_.permissions` to both list calls in src/mcp/protocol/server.cpp
- [X] T006 [US1] Write tests/mcp/resource_grant_check.cpp mode `check`: withdrawn/granted `catalog.read` (list 0/4, reads refused with `mcp.permission.denied` / content), withdrawn `score.read` (template absent, summary refused), listed-set equals readable-set for each policy, unknown URI plain not-found, default list identical to the no-argument list
- [X] T007 [US1] Add mode `planted` (the MG-196 unfiltered list fed to the same assertions must fail) and print `resource_grant_check: OK` only when the real list passes and the planted list is caught, in tests/mcp/resource_grant_check.cpp

## Phase 4: User Story 2 - Restricted session without score.read (P2)

- [X] T008 [US2] Add the restricted-session case (restriction `workspace.session` only; summary read refused with `mcp.permission.denied`) in tests/mcp/resource_grant_check.cpp

## Phase 5: User Story 3 - Every resource needs only a read-only grant (P2)

- [X] T009 [US3] Add the table walk (each of the 5 entries declares exactly one capability in {catalog.read, score.read}; none of candidate.write, export.render, project.mutate) in tests/mcp/resource_grant_check.cpp

## Phase 6: Polish

- [X] T010 Register `resource_grant_check` (mg_core_tests, links mg_mcp) and `backlog.r8_093.ac01` with PASS_REGULAR_EXPRESSION "resource_grant_check: OK" in tests/mcp/CMakeLists.txt; add the honesty entry in tests/r6/end_user_paths/honesty-reasons.json and the core-step-dropped row if the core filter drops it
- [X] T011 Build `mg_core_tests midigenesis_mcp` and run `^(backlog\.r8_093\.ac01|mcp\.)` plus `^governance\.(interface_index|r6_test_honesty)$`; confirm 0 golden files changed
- [ ] T012 Delete RESUME.md in the last commit of MG-2366

## Dependencies

T002 → T003 → T004 → T005 → T006..T009 → T010 → T011 → T012. US2 and US3 extend the same test file after US1.

## Parallel Example

T008 and T009 edit the same file and run after T006; no parallel tasks (single small change).

## Implementation Strategy

MVP is US1 (T002..T007); US2 and US3 add assertions only.

## Implementation notes

- T010: the driver `mg_core_tests` is not new, so no honesty entry is needed; `backlog.r8_093.ac01` is added to
  tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted).
- T011: `backlog.r8_093.ac01`, `mcp.stdio_resources` and the other `mcp.stdio_*`/`mcp.end_to_end`/`mcp.lane_id_fields`
  tests pass; 0 golden files changed. `mcp.stdio_legacy` and `mcp.stdio_modern` fail on this branch before and after the
  change with "changed [evaluate.adherence]" in tools.catalog.txt (the G095 baseline already on the branch, not MG-2366).
- Planted fault: the product list reverted to the unfiltered MG-196 list makes the test exit 1 (2 failures).
