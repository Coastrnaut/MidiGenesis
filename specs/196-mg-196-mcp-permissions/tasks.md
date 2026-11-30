# Tasks: MG-196 MCP permissions

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/permissions.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create include/midigenesis/mcp/permissions.h (PermissionPolicy, AuditEntry, AuditLog, defaultGrants, launchGrantable, registerPermissionTools) with stub src/mcp/permissions.cpp (FR-002, FR-005)

## Phase 2: Foundational

- [X] T002 Write failing tests tests/unit/test_mcp_permissions.cpp: `classesFollowCapabilities` (every built-in tool's class matches its capabilities); `defaultsAreReadOnly` (defaultGrants exactly mgl.read, score.read, catalog.read, workspace.session, audit.read); `unauthorizedMutationDenied` (server with defaults: `candidate.create`, `edit.apply`, `export.midi` and a synthetic `project_mutation` tool denied with `mcp.permission.denied` naming the missing capability, handlers not run, session unchanged; read tools allowed; with `candidate.write` granted candidates work and export is still denied; `project.mutate` not launch-grantable); `noShellNetworkOrCredentialTools` (registration of names/capabilities with credential, secret, password, token, apikey, network, web, fetch, upload, curl and the existing words refused; grants of such names refused; built-in names, capabilities and input properties free of them); `sessionRestriction` (restricted session read-only, another session writes; narrowing never widens; removed on close); `auditHasNoArguments` (entries in order with decision/outcome; capacity 256 with total; seeded argument text absent from audit and status; unknown tool audited as unknown_tool); `statusTool` (granted, not_granted, launch_grantable, session_restriction, audit limit); MG-196 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-196/red-phase-build.log (SC-001..SC-004)

## Phase 3: User Story 1 - Unauthorized mutation denied (P1)

- [X] T003 [US1] Implement PermissionPolicy (defaults, grantFromLaunch with `mcp.permission.not_grantable` / `mcp.permission.unknown_capability`, grant, revoke, missing) in src/mcp/permissions.cpp; add capability `audit.read` to `capabilitySet()` in src/mcp/tool_registry.cpp and docs/mcp/tool-registry.schema.json (maxItems 8) (FR-001, FR-003)
- [X] T004 [US1] Replace `ServerOptions::grantExport` with `ServerOptions::permissions`; enforce in `McpServer::toolsCall` before argument validation (denial result `mcp.permission.denied: ...`, stderr info line), set `ToolContext::exportAllowed` from the effective grants, in include/midigenesis/mcp/server.h and src/mcp/server.cpp; update tests/unit/test_mcp_export.cpp serverGrantPath (FR-002)
- [X] T005 [US1] `--grant candidate.write|export.render` (repeatable) in src/mcp/main.cpp, other values exit 2; CTest `mcp.stdio_grant_project_mutate` in tests/CMakeLists.txt (FR-003)

## Phase 4: User Story 2 - No shell/network/credential tool (P1)

- [X] T006 [US2] Extend `containsForbiddenToken` with credential, credentials, secret, secrets, password, passwd, token, tokens, apikey, keychain, keyring, vault, network, web, fetch, upload, curl, wget, browser in src/mcp/tool_registry.cpp and the header comment (FR-004)

## Phase 5: User Story 3 - Session narrowing, status, audit (P2)

- [X] T007 [US3] Add `Session::restriction` and `WorkspaceSessions::restrictSession` (unknown session, unknown capability; workspace.session and audit.read kept) in include/midigenesis/mcp/workspace.h and src/mcp/workspace.cpp; intersect in the server (FR-006)
- [X] T008 [US3] Implement AuditLog (capacity 256) and audit recording in the server; `ToolContext::permissions` / `::audit`; tool `permissions.status` (read_only, `audit.read`, `session_id`?, `audit_limit` 0..100 default 20) registered from builtinRegistry() (without server context the tool refuses with `mcp.permission.unavailable`) (FR-005)

## Phase 6: Polish

- [X] T009 Regenerate and review tools/list golden lines (permissions.status added only) in tests/fixtures/mcp/interop/*.expected.jsonl
- [X] T010 [P] Document permissions (classes, defaults, grants, denial, audit, status tool, registration recipes with `--grant`) in docs/mcp/protocol.md; mark the T04 MG-196 mitigation implemented with test citations and extend T03 in docs/security/threat-register.json; `python scripts/threat_check.py --write`
- [X] T011 Build Debug/Release, Release CTest `mcp|export`, core-only preset; save .autonomy/evidence/MG-196/feature-check.log (SC-004)

## Dependencies

T001 -> T002 (red) -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011.

## Implementation Strategy

MVP = US1 (default read-only, enforced denial); US2 hardening; US3 narrowing, status and audit.

## Phase 7: Convergence

- [X] T012 Test that `tools/list` is byte-identical under the default policy and a policy with every grant in tests/unit/test_mcp_permissions.cpp per research R3 (partial)
- [X] T013 Test that a denial writes one info log line naming the tool and missing capability and no argument values in tests/unit/test_mcp_permissions.cpp per contracts rule 3 (partial)
- [X] T014 Test that revoking a default grant through the embedding API denies its tools in tests/unit/test_mcp_permissions.cpp per Spec Edge Cases (partial)
