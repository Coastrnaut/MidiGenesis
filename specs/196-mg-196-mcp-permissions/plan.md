# Implementation Plan: MG-196 MCP permissions

**Branch**: `worktree-agent-a6be11ea8ebfa5468` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a permission layer to the MCP server: `PermissionPolicy` (closed capability set; read-only defaults; user grants of
`candidate.write` and `export.render` at launch; `project.mutate` only through the embedding API), per-session restrictions in
`WorkspaceSessions`, enforcement in `McpServer::toolsCall` before argument validation and handler execution (typed
`mcp.permission.denied` tool result), a bounded `AuditLog` of every tool call without arguments or results, and the read-only
`permissions.status` tool (`audit.read`). The MG-195 export confirmation becomes the `export.render` grant
(`ServerOptions::grantExport` replaced by `ServerOptions::permissions`). The forbidden-token list grows with credential, secret,
password, token and web/network words.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` only (registry, server, workspace)

**Storage**: none (policy and audit in memory, per process)

**Testing**: `tests/unit/test_mcp_permissions.cpp` (QtTest); MG-196 step in `tests/core_standalone/mcp_check.cpp`; CTests
`mcp.stdio_grant_project_mutate` (exit 2) and the existing `mcp.stdio_bad_grant`; existing server/workspace/registry suites as
regressions

**Target Platform**: Windows x64 Debug/Release/core-only

**Constraints**: no Qt, no I/O; deterministic decisions; audit capacity 256; ASCII tool text

**Scale/Scope**: 2 new sources (permissions.h/.cpp), server/main/workspace/registry edits, 1 QtTest, docs, goldens, threat register

## Constitution Check

I PASS. II offline, no new surface PASS. III toolservice only, mg_mcp still links only mg_core PASS. IV unauthorized writes denied
before anything runs; locks unchanged PASS. V test-first PASS. VI no claims PASS. VII logs and audit contain no secrets or argument
values PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/permissions.h   # NEW: PermissionPolicy, AuditEntry, AuditLog, defaultGrants, launchGrantable
src/mcp/permissions.cpp                 # NEW: policy, audit, permissions.status tool (registerPermissionTools)
include/midigenesis/mcp/tool_registry.h # ToolContext: permissions, audit pointers; capabilitySet + audit.read; forbidden tokens doc
src/mcp/tool_registry.cpp               # capability audit.read; extended forbidden tokens; registers permissions tools
include/midigenesis/mcp/server.h        # ServerOptions::permissions (replaces grantExport); McpServer::audit()
src/mcp/server.cpp                      # enforcement + audit in toolsCall
include/midigenesis/mcp/workspace.h     # Session::restriction; restrictSession()
src/mcp/workspace.cpp                   # restrictSession
src/mcp/main.cpp                        # --grant candidate.write|export.render (repeatable); others exit 2
tests/support/mcp_workspace_fixture.h   # fixture keeps a policy (all grants by default for tool-level tests) + exportAllowed
tests/unit/test_mcp_permissions.cpp     # NEW
tests/unit/test_mcp_export.cpp          # serverGrantPath uses ServerOptions::permissions
docs/mcp/tool-registry.schema.json      # capability enum + audit.read, maxItems 8
docs/mcp/protocol.md, docs/security/threat-register.json, goldens (permissions.status added)
```

## Migration

`ServerOptions::grantExport` (introduced in MG-195 on this branch, unreleased) is replaced by `ServerOptions::permissions`; the
`--grant export.render` command line is unchanged. Behaviour change: candidate-writing tools now need `--grant candidate.write`
when called through the server (documented in docs/mcp/protocol.md, registration recipes updated). Tool-level tests that call the
registry directly are unaffected. Goldens: only the added `permissions.status` entry; existing tools byte-identical.

## Fixtures and oracles

Session snapshots (candidate counts and revisions) before/after denied calls; a test registry with a synthetic `project_mutation`
tool (`project.mutate`) whose handler sets a flag (must stay unset when denied); seeded argument text searched for in audit/status
output; expected decision table (class x grant).

## Negative tests

Default policy: candidate write, export, project mutation denied; `--grant project.mutate`, `--grant shell.exec`, unknown grant ->
exit 2; registry refuses credential/network/web names and capabilities; narrowing cannot widen; restriction removed with session;
unknown tool remains `-32602` and is audited as `unknown_tool`.

## Research citations

MCP tools page (docs/mcp/protocol.md P6, accessed 2026-11-30): tool execution errors are reported in the result with `isError`;
servers MUST validate inputs and implement access controls; hosts SHOULD ask users before invoking tools (host-side, not relied on
here). MCP security best practices (register S076): least privilege, explicit consent for sensitive operations.

## Gate

Unauthorized mutation denied, no shell/network/credential tool: `test_mcp_permissions::unauthorizedMutationDenied`,
`test_mcp_permissions::noShellNetworkOrCredentialTools`, `test_mcp_permissions::auditHasNoArguments`, `mcp.stdio_bad_grant`,
`mcp.stdio_grant_project_mutate`, `core.mcp_standalone`; Debug/Release; Release + core-only CTest.

## Complexity Tracking

No violations.
