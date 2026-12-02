# Implementation Plan: Role tool sets and tool-use prompting

**Branch**: `611-mg-611-role-tool-sets-and-tool-use-prompting` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/611-mg-611-role-tool-sets-and-tool-use-prompting/spec.md`

## Summary

Give every provider role a kind-specific tool set (table v2), add Qt-free "song tools" that read the version a role
works on, check a draft and stage a proposal, and route a role's provider request through a bounded strict tool loop
whenever the session's provider reports tool use and tools are on. Proposals made through the propose tool join the
coordinator's deterministic review merge and are staged for approval like every role proposal. Role instructions gain a
compact kind-specific tool guidance (MG-375 check-draft instruction). The composer session turns tools on by default
(checkbox with cost note), takes per-role switches from the Roles panel configuration and records loop turns durably
when the AI song flow's adopted session has a task for the role.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Python 3 standard library for the doc generator/checker
**Primary Dependencies**: mg_core (orch, ai, mgl, analysis, workspace), mg_mcp (registry, strict projection), Qt 6 Widgets (GUI only)
**Storage**: song workspace store (durable loop records, MG-494) when a durable task exists; otherwise in memory
**Testing**: Qt-free core checks (`core.*`, run in the core-only preset), QtTest unit/GUI tests, Python checker for the generated doc
**Target Platform**: Windows x64 native
**Project Type**: desktop application + core library
**Performance Goals**: building a role's tools < 5 ms; tool handlers bounded (notes ≤ 200 per call, metrics ≤ 1 family per call)
**Constraints**: core Qt/network-free; ≤ 20 strict tools per role (table cap 16); ≤ 24 optional and ≤ 16 union parameters; prompts minimized; no real provider calls in tests
**Scale/Scope**: 20 roles, 17 with tools, ~10 song tools, ~35 registry tools referenced

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20/MSVC/CMake/Qt 6 only |
| II Local-first, offline, deterministic core | Pass: offline/native paths unchanged; tools only with an accepted provider; core adds no Qt/network |
| III Safe optional integrations | Pass: read/analyze/propose tools only, strict schemas, no shell/file/network tools, consent/budget/audit via the existing provider chain |
| IV Verified MIDI correctness | Pass: proposals go through MGL dry run, lock check and review merge; nothing applied without approval |
| V Test-first evidence | Pass: red-phase log before implementation; core + GUI tests; mock providers only |
| VI Honest quality claims | Pass: MG-375 cited as motivation only; no new quality claim; mocks labelled |
| VII Provenance and privacy | Pass: provenance counts tool calls; prompts pass minimization; no credentials in records |
| Studio 2.0 durable control | Pass: proposals staged for approval; durable turns where a task exists; no auto-resend |

No violations; complexity tracking not needed.

## Project Structure

### Documentation (this feature)

```text
specs/611-mg-611-role-tool-sets-and-tool-use-prompting/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/role-tool-use.md
├── checklists/requirements.md, checklists/review.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/role_tools.h        # v2 table: kinds, sources, availability (edit)
src/orchestration/role_tools.cpp                       # v2 table + rules (edit)
include/midigenesis/orchestration/song_tools.h         # NEW: song tool specs + handlers (core)
src/orchestration/song_tools.cpp                       # NEW
include/midigenesis/orchestration/role_tool_session.h  # NEW: policy, session, prompt guidance, loop runner seam
src/orchestration/role_tool_session.cpp                # NEW
include/midigenesis/orchestration/role.h, src/orchestration/role.cpp           # askProvider tool path (edit)
include/midigenesis/orchestration/coordinator.h, src/orchestration/coordinator.cpp  # SessionConfig::tools, drain proposals (edit)
src/orchestration/{lead_composer,melody_specialist,specialist_util,theorist}.cpp   # pass ctx.tools (edit)
include/midigenesis/mcp/role_tools.h, src/mcp/role_tools.cpp  # v2 validation, song tools in the workspace binding, registry resolver (edit)
src/gui/composer_session.{h,cpp}                       # tools checkbox + policy + durable runner (edit)
src/gui/ai_song_flow.cpp                               # hands the adopted session to the composer (edit)
src/gui/role_config_panel.cpp                          # cost note (edit)
scripts/role_toolsets_doc.py                           # NEW generator/checker of docs/round4/role-toolsets.md
docs/round4/role-toolsets.md                           # NEW generated
tests/core_standalone/role_tool_use_check.cpp          # NEW Qt-free check (core.role_tool_use)
tests/core_standalone/role_tools_check.cpp             # edit for v2
tests/unit/test_role_context.cpp, tests/unit/test_mcp_role_tools.cpp  # edit for v2
tests/gui/test_composer_role_tools.cpp                 # NEW GUI check (checkbox, policy, cost note)
```

**Structure Decision**: core logic in mg_core (orch); registry-backed tools reach the coordinator through an injected
resolver built in mg_mcp, so the core never links mg_mcp.

## Design

1. **Table v2** (`role_tools.h`): `RoleToolKind {Planning, Generation, Analysis, Offline}`, `roleToolKind(role)`;
   `RoleToolEntry` gains `source` (`Registry` | `Song`) and `availability` (`Both` | `WorkspaceOnly` | `SessionOnly`).
   Workspace binding = MCP song workspace (`buildRoleClientTools`); session binding = composer coordinator.
   Registry `song.read`/`song.propose` stay in generation sets as WorkspaceOnly (existing MCP behaviour kept);
   `song.propose_change` is SessionOnly. `kMaxRoleTools` 16. Core rules add: kind consistency (propose iff
   planning/generation; draft check and a read tool for every provider role), Song entries exist with their class.
2. **Song tools** (`song_tools.h`): specs (name, class, description, strict schema with every property required) and
   one handler `runSongTool(name, input, SongToolTarget)`. Target = immutable `SnapshotPtr`, role answer schema,
   proposal sink. Tools: `song.summary`, `song.sections`, `song.notes`, `song.harmony`, `song.motifs`, `song.plan`,
   `song.metrics`, `song.check_draft` (kinds answer | transaction | plan), `song.propose_change` (kinds transaction |
   plan). Transaction/plan checks reuse `footprintOf` (MGL dry run + lock check), the exact rule of the review merge.
3. **Role tool session** (`role_tool_session.h`): `RoleToolPolicy` (enabled, disabledRoles, maxTurnsPerRole 2..8,
   registryTool resolver, runner seam), `RoleToolSession` (role, snapshot, policy; builds session-binding tools,
   collects proposals and calls), `roleToolGuidance(role, toolNames)` and `ToolLoopRunner`.
4. **askProvider**: new optional `RoleToolSession*`. Tool path when the session is set, provider `caps.toolUse`, and
   ≥ 2 calls remain: append guidance to the system prompt, check minimization, wrap the provider in a budget guard
   (calls, output tokens, time; refusal = unsent `LimitExceeded`), run the loop through the runner, account calls and
   usage, parse the final text as before. Otherwise unchanged.
5. **Coordinator**: `SessionConfig::tools` (shared policy). `contextFor` gives a session to provider roles with a set
   when the provider reports tool use and the role is not disabled, and raises the per-role call bound to the turn
   bound (still within the session budget). After a role step its staged tool proposals are queued as the role's
   proposals; the review merge decides.
6. **MCP binding**: `buildRoleClientTools` adds Song entries (Both) bound to the head project; `registryToolResolver`
   builds strict registry tools for the session binding; validation covers both sources and both bindings.
7. **GUI**: composer session checkbox "Let the AI use musical tools (tool-capable providers; more requests, about 2x
   cost)" default on; policy built with the mg_mcp resolver; per-role off from stored role configurations with a
   provider profile and tools off; durable runner when the AI flow hands over its adopted session (task matched by role,
   `runDurableToolLoop`), else in-memory loop. Roles panel shows the cost note next to its tools checkbox.
8. **Docs**: `scripts/role_toolsets_doc.py write|check` generates docs/round4/role-toolsets.md from the table JSON
   (exported by the core check tool) plus a rationale table; CTest `core.role_toolsets_doc`.

## Complexity Tracking

None.
