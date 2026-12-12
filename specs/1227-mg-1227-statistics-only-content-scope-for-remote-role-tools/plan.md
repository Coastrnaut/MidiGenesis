# Implementation Plan: Statistics-only content scope for remote role tools

**Branch**: `feat/mg-1227-1254-provider-audit` (group G-D) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1227-mg-1227-statistics-only-content-scope-for-remote-role-tools/spec.md`

## Summary

Add a per-task content scope (`literal_notes` default, `statistics_only`) for tool-using role tasks. Under statistics
only the withheld tools (`song.notes`, `song.plan`, `song.motifs`, `song.propose`) are left out where the role's tool list is built (session binding and workspace
binding), so a call to it is refused by the existing strict tool loop as a tool that was not offered. The privacy
summary gains one `content_scope` statement only for statistics only; `studio role run` gets `--content-scope`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: none new; mg_core (orchestration, ai), mg_mcp (workspace binding), mg_studio_cli
**Storage**: none (the scope is a per-task setting, not stored)
**Testing**: CTest; Qt-free check programs with scripted/recording mock providers (0 real sends)
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Project Type**: desktop app + CLI over a Qt-free core
**Performance Goals**: no change (filtering a list of at most 16 entries)
**Constraints**: mg_core Qt-free; default behaviour and existing goldens byte-identical
**Scale/Scope**: 4 source files, 1 new test program

## Constitution Check

- I Native toolchains: C++/CMake only. PASS
- II Local-first, offline, deterministic core: no network; mocks only; deterministic filtering. PASS
- III Modular engines: the scope is an optional policy field with a default; no engine change. PASS
- IV MIDI correctness: no MIDI output change. PASS
- V Test-first: new check program covers AC-1..AC-4 before the feature is reported. PASS
- VI Honest claims: the summary statement is derived from the setting, tested against the offered list. PASS
- VII Privacy: strengthens minimization; default unchanged; no credential or prompt text touched. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1227-mg-1227-statistics-only-content-scope-for-remote-role-tools/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/content-scope.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/role_tools.h       # ContentScope, names, withheld-tool lists, entryUnderScope
src/orchestration/roles/role_tools.cpp               # name functions, entryUnderScope
include/midigenesis/orchestration/song_tools.h, src/orchestration/song_tools.cpp  # drafts checked on songWithoutNotes
include/midigenesis/orchestration/role_tool_session.h # RoleToolPolicy::contentScope
src/orchestration/roles/role_tool_session.cpp        # clientTools filter
include/midigenesis/mcp/role_tools.h, src/mcp/tools/role_tools.cpp  # buildRoleClientTools(..., scope)
src/mcp/studio/studio_roles.cpp                      # studio role run --content-scope, content_scope in result
include/midigenesis/ai/privacy_summary.h, src/ai/consent/privacy_summary.cpp  # content_scope statement
tests/ai/scope/scope.cmake, tests/ai/scope/content_scope_check.cpp  # ai.content_scope
tests/CMakeLists.txt                                 # include scope.cmake
```

**Structure Decision**: extend the existing modules in place; one new test folder under tests/ai like MG-1155's.

## Complexity Tracking

None.
