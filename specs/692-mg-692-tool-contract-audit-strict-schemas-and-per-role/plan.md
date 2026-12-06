# Implementation Plan: Tool contract audit: strict schemas and per-role subsets

**Branch**: `692-mg-692-tool-contract-audit-strict-schemas-and-per-role` (work branch `feat/mg-685-provider-consent-budget`) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/692-mg-692-tool-contract-audit-strict-schemas-and-per-role/spec.md`

## Summary

Add `studio toolsafety audit` to the studio command family (MG-662). The handler builds one audit input from the
compiled-in tables (the plain MCP registry, the song-workspace MCP registry with the merge-grant tools, the core song
tool specs and the 20 role tool sets), runs a pure audit function and returns the census `mg.toolsafety.census` v1.
The audit re-checks every input schema on its own (closed objects, string and array bounds, required names), checks
every role entry and binding against the propose-only and 20-strict-tool rules and reuses the existing role-tool
validation for the offered strict projections. A committed golden census is compared byte for byte by a governance
test; tests inject defective tools and role tables into the same function.

## Technical Context

**Language/Version**: C++20 (MSVC, `/W4 /WX`, no C4127 sites)

**Primary Dependencies**: mg_core (json, sha256Hex, orchestration role tools and song tool specs), mg_mcp (tool registry, song workspace tools, role-tool validation)

**Storage**: none at run time; the golden census is a committed file read only by its tests

**Testing**: C++ check program on the mg_core_tests runner plus CTest registrations; the CLI test runs midigenesis_ws

**Target Platform**: Windows x64

**Project Type**: CLI command in the studio family (both hosts)

**Performance Goals**: the audit runs in well under one second (about 80 tools, 20 roles)

**Constraints**: offline, no file writes, no process launch, deterministic bytes; mg_studio_cli links only mg_core and mg_mcp (MG-662 guard)

**Scale/Scope**: one command, one census format, three tests, one golden file

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: C++ and CMake only; no Python, no PowerShell |
| II Offline deterministic core | Pass: reads compiled-in tables only; sorted rows, no times or paths |
| III Optional integrations, no telemetry | Pass: no provider, no network |
| IV Qt-free core | Pass: code in mg_studio_cli (mg_core + mg_mcp); `governance.qt_free_core` unchanged |
| V Test-first, evidence | Pass: the three named tests come first; evidence under `.autonomy/evidence/MG-692/` |
| VI Honest claims | Pass: the census states what the tables declare; it does not claim any model behaviour |
| VII Privacy | Pass: the census holds tool names, classes, counts and hashes only |

Re-check after design: no violation; no complexity tracking needed.

## Design

### Command row (src/mcp/studio/studio_toolsafety_audit.cpp, registered by `addToolSafetyCommands(Registry&)`)

| Command | Side effect | Song | Exit codes |
|---|---|---|---|
| `toolsafety audit` | read | optional (ignored) | 0 1 2 5 |

`addToolSafetyCommands` is the one registration hook for the toolsafety group; MG-704 (`toolsafety limits`) and
MG-700 (`toolsafety inject`) add their rows in their own source files through the same hook declared in
`src/cli/studio_toolsafety.h`, so `studio_commands.cpp` and `studio_core.h` change by one line each.

### Audit input and function (src/cli/studio_toolsafety.h)

- `ToolView`: name, source (`registry` or `song`), hosts (sorted), grant (`""` or `merge`), side effect name,
  capabilities, input schema, description.
- `ToolAuditInput`: tool views, role sets (`orch::RoleToolSet`), the registry the role projections are validated against.
- `ToolAuditInput shippedAuditInput()`: plain registry `mcp::builtinRegistry()` (host `midigenesis_mcp`); song-workspace
  registry = builtin + `registerSongWorkspaceTools` (host `midigenesis_ws_mcp`); merge tools from
  `registerSongMergeTools` on a copy (host `midigenesis_ws_mcp`, grant `merge`); `orch::songToolSpecs()` (source song,
  host `in_app`); role sets `orch::roleToolSets()`; role registry `mcp::inAppRegistry()`.
- `Json runToolAudit(const ToolAuditInput&)`: returns the census.

### Checks

| Check | Code | Names |
|---|---|---|
| object schema without `additionalProperties: false` (root, `properties/*`, `items`, nested) | `tool.open_schema` | tool, path |
| string without `maxLength`, array without `maxItems` | `tool.unbounded` | tool, path |
| `required` name not in `properties` | `tool.required_missing` | tool, path |
| role entry not found among the tool views | `role.unknown_tool` | role, tool |
| role entry class not read/analyze/propose, or song tool class differs from the entry | `role.class` | role, tool |
| role entry side effect project_mutation or export, or capability project.mutate or export.render | `role.mutating` | role, tool |
| more than 20 entries in one binding | `role.too_many_strict` | role |
| `mcp::validateRoleToolSets` issue (projection, identity fields, core table rules) | `role.contract` | role, tool |

Numeric properties lacking `minimum` or `maximum` add to `unbounded_numbers` (information only).
Song tool class mapping: read and analyze to `read_only`, propose to `candidate_write` (no capabilities).
A role's `classes` lists the declared entry classes; `strict` on a tool row is true when at least one role offers it.

### Exit and output

Pass: exit 0, result = census. Fail: exit 5, `studio.toolsafety.audit_failed`, message "N finding(s): code tool role path; ..."
(first ten). Human output (no `--json`): one summary line.

### Golden census and tests

| Test | Runner | Checks |
|---|---|---|
| `core.r6_tool_contract_audit` | `mg_core_tests r6_toolsafety_audit_check core` | shipped input passes, 20 roles, counts; every planted defect gives its code naming tool/role; deterministic (two runs equal) |
| `cli.r6_toolsafety_audit` | `mg_core_tests r6_toolsafety_audit_check cli <midigenesis_ws> <golden>` | envelope ok, exit 0, result equals the golden census |
| `governance.r6_role_subset_census` | `mg_core_tests r6_toolsafety_audit_check census <golden>` | in-process census equals the golden bytes; first differing line and the update command on mismatch |

Golden: `tests/cli/studio/toolsafety/census.golden.json` (`dump(1)` plus newline, LF). Update command:
`mg_core_tests r6_toolsafety_audit_check census tests/cli/studio/toolsafety/census.golden.json --write`.
Files: `tests/cli/studio/toolsafety/toolsafety.cmake` (included from tests/CMakeLists.txt),
`tests/cli/studio/toolsafety/toolsafety_audit_check.cpp`.

### Documentation

`docs/cli/README.md` command-group sentence, `docs/lab/reference/cli/studio-cli.md` command row, the generated catalog page.

## Assumptions

- A1: midigenesis_ws_mcp registers the song-workspace tools unconditionally and the merge tools only under the person's
  merge grant (src/cli_ws/mcp_main.cpp); both are reachable by an agent and listed.
- A2: Song tools are reached only in-app through role sessions; their host is `in_app`.
- A3: The registry already refuses open or unbounded input schemas at registration; the audit re-checks independently
  so injected views and song tools (which bypass the registry) are covered.
- A4: `role.contract` findings may accompany `role.mutating` for the same planted entry; tests assert presence of the
  documented code, not the absence of others.
- A5: The census excludes output schemas (not model-facing input).

## Known issues

- Analyze C1 (LOW): the shipped tables pass, so the exit-5 path is not reachable on a product build; the error is built by one helper (`auditFailure(census)`) that the core test calls on an injected failing census.
- Analyze C2 (LOW): no outbound-connection probe for this command; the audit is a pure in-process function over compiled-in tables (FR-010 is met by construction and by the MG-685 census pattern not being needed here).
- Lead decision (implementation, reversible): the audit includes midigenesis/mcp/ headers, which rule cli-core-only
  (ADR 0006) keeps out of src/cli. The source therefore lives in the tool-service layer folder src/mcp/studio/ and is
  compiled into mg_studio_cli (whose link to mg_mcp ADR 0006 already allows); the rule is unchanged and both studio hosts
  keep the same command table. The mg_mcp glob (src/mcp/*.cpp) does not descend into src/mcp/studio/.
- Lead decision (implementation, reversible): song tools fail a length-bound rule by design (the provider strict subset
  forbids length bounds, MG-174); the census reports `bounds: handler` for them (spec Clarifications).
- The golden census carries sha256 literals; tests/fixtures/pins-manifest.json classes it `behaviour` with the property
  check governance.r6_role_subset_census.
- Analyze T1 (LOW): the spec says "permission class", the census field is `class`; same MG-196 side-effect class.

## Project Structure

```text
src/cli/studio_toolsafety.h                   # group hook, audit input and function (registry type forward-declared)
src/mcp/studio/studio_toolsafety_audit.cpp    # audit, census, command row; built into mg_studio_cli (src/cli/studio_sources.cmake)
src/cli/studio_commands.cpp            # + addToolSafetyCommands(r)
src/cli/studio_core.h                  # + declaration
tests/cli/studio/toolsafety/           # check program, cmake, golden census
```
