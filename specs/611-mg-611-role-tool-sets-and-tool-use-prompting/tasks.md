# Tasks: Role tool sets and tool-use prompting

**Input**: Design documents from `specs/611-mg-611-role-tool-sets-and-tool-use-prompting/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/role-tool-use.md

Test-first: the constitution requires tests and a red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Register the new Qt-free check `core.role_tool_use` (tests/core_standalone/role_tool_use_check.cpp, links mg_mcp) and the GUI test `gui.composer_role_tools` in tests/CMakeLists.txt (the GUI test is globbed from tests/gui)

## Phase 2: Foundational (tests first, then table v2 and song tools)

- [X] T002 Write tests/core_standalone/role_tool_use_check.cpp covering: kinds of all 20 roles; each provider role set non-empty, ≤ 16 entries, contains `song.check_draft` and a read tool; propose present iff planning/generation; registry entries admissible ("the registry's own metadata"); session and workspace bindings within 20 strict tools; prompt guidance names every offered tool and passes minimization; askProvider uses the tool loop with a tool-capable mock and toolsEnabled, single send otherwise (tools off, provider without tool use, < 2 calls left); budget refusal mid-loop sends nothing further; a propose call becomes a staged session proposal; a locked change is refused; an analysis role offered no propose tool
- [X] T003 Record the red-phase log in .autonomy/evidence/MG-611/red-phase.log (first run of the new check, captured before the GUI wiring: 1 failing assertion, the call-budget stop reported as tool.loop_limit; the check was then widened and a guard-specific token-budget case added)
- [X] T004 Extend include/midigenesis/orchestration/role_tools.h and src/orchestration/role_tools.cpp: `RoleToolKind`, `roleToolKind`, `ToolSource {Registry, Song}`, `ToolAvailability {Both, WorkspaceOnly, SessionOnly}`, `kRoleToolSetVersion = 2`, `kMaxRoleTools = 16`, v2 table, rules (kind consistency, Song entries exist with their class), JSON adds kind/source/availability
- [X] T005 Create include/midigenesis/orchestration/song_tools.h and src/orchestration/song_tools.cpp: song tool specs (strict schemas, every property required) and `runSongTool` for summary, sections, notes (≤ 200 notes), harmony, motifs, plan, metrics, check_draft (answer|transaction|plan), propose_change (transaction|plan) using `footprintOf` dry run; errors `orch.songtool.*`

## Phase 3: User Story 1 - Generation roles compose with tools (P1)

**Goal**: tool loop for provider roles with tool-capable providers; propose → staged proposal.
**Independent test**: core.role_tool_use scenarios for loop selection, propose, locks.

- [X] T006 [US1] Create include/midigenesis/orchestration/role_tool_session.h and src/orchestration/role_tool_session.cpp: `RoleToolPolicy` (enabled default true, disabledRoles, maxTurnsPerRole default 4 range 2..8, registryTool, runner), `RoleToolSession` (session-binding tools, proposals, calls), `ToolLoopRunner`, budget guard provider (refuses unsent when calls, output tokens or time are spent or the session is cancelled)
- [X] T007 [US1] Add the tool path to `askProvider` (optional `RoleToolSession*`) in include/midigenesis/orchestration/role.h and src/orchestration/role.cpp; provenance `toolCalls`, `toolLoop`
- [X] T008 [US1] Pass `ctx.tools` at the call sites in src/orchestration/lead_composer.cpp, melody_specialist.cpp, specialist_util.cpp, theorist.cpp; add `RoleContext::tools`
- [X] T009 [US1] Coordinator: `SessionConfig::tools`, `contextFor` grants a session (turn bound within the session budget), drain tool proposals after each role step in src/orchestration/coordinator.cpp
- [X] T010 [US1] mg_mcp: song tools in `buildRoleClientTools` (Both entries, bound to the main head project), WorkspaceOnly registry entries kept, `registryToolResolver`, v2 validation of both sources and bindings in src/mcp/role_tools.cpp and include/midigenesis/mcp/role_tools.h

## Phase 4: User Story 2 - Analysis roles measure before they claim (P1)

- [X] T011 [US2] Analysis role sets (read + `song.metrics` + `metrics.catalog` + draft check, no propose) in src/orchestration/role_tools.cpp; covered by T002 assertions

## Phase 5: User Story 3 - Person controls tool use and cost (P2)

- [X] T012 [US3] Composer session: checkbox "Let the AI use musical tools" default on with cost note, policy with registry resolver, per-role off from stored role configurations, durable runner when the AI flow hands its adopted session over, in src/gui/composer_session.h and src/gui/composer_session.cpp
- [X] T013 [US3] AI song flow hands the adopted durable session to the composer in src/gui/ai_song_flow.cpp
- [X] T014 [US3] Roles panel cost note beside the tools checkbox in src/gui/role_config_panel.cpp
- [X] T015 [US3] GUI test tests/gui/test_composer_role_tools.cpp (checkbox default on, cost note text, policy reaches the session config, Roles panel note)
- [X] T016 [US3] Update the capability map / IA catalogue / UX inventory rows for the new checkbox (capability map rows sessionUseTools and roleConfigToolsNote; the IA catalogue lists panels, not controls, so it needs no row)

## Phase 6: User Story 4 - Prompts make models use the tools (P2)

- [X] T017 [US4] `roleToolGuidance(role, toolNames)` per kind (inspect, draft, check draft and fix, propose / measure, answer) in src/orchestration/role_tool_session.cpp; asserted in T002

## Phase 7: User Story 5 - Documented and checked tool sets (P3)

- [X] T018 [US5] scripts/role_toolsets_doc.py (write|check) generating docs/round4/role-toolsets.md from the table JSON printed by role_tool_use_check `--json`, with per-role rationale; CTest `core.role_toolsets_doc` (needs the built check, so not in the build-independent docs.* group)

## Phase 8: Polish

- [X] T019 Update existing tests for v2: tests/core_standalone/role_tools_check.cpp, tests/unit/test_role_context.cpp, tests/unit/test_mcp_role_tools.cpp (and any other failing role-tool test)
- [X] T020 Release + core-release builds, targeted ctest (core.role_tool_use, core.role_tools, unit role/mcp tests, gui.composer_role_tools, governance/docs); logs in .autonomy/evidence/MG-611/
- [X] T021 Merge latest main, resolve, rebuild and rerun the targeted tests

## Dependencies

T001 → T002 → T003 → T004/T005 → T006 → T007/T008 → T009 → T010 → US2..US5 → Polish. T014/T016/T018 are parallel [P]-able
with each other once T009 lands.

## Implementation Strategy

MVP = Phase 2 + US1 (core loop and proposals); then UI (US3), prompts (US4, already part of T006), documentation.

## Phase 9: Convergence

- [X] T022 Name tool use and the 12-call generation budget in the AI song flow step-4 status (src/gui/ai_song_flow.cpp) per FR-010 (partial)

## Follow-up 2026-12-02: resumable role tool loops

Closes the MG-611 limitation "an interrupted durable tool loop is recorded but not resumed automatically": an
interrupted run is resumable by the person (never automatically). Contract: contracts/role-tool-use.md section
"Resumable loops".

- [X] T023 Durable loop options `recompute` (handlers of in-memory tools run again on replay, the saved result is kept)
  and `maxSends` (earlier runs' sends count against the loop budget; refused before sending) plus run counters
  (recomputed, mismatches, prior sends) in include/midigenesis/workspace/durable_tool_loop.h and
  src/workspace/durable_tool_loop.cpp
- [X] T024 `orch::durableRoleLoopRunner`, `roleLoopId`, `sessionRoleTask`, `openRunLoops` with stable loop ids per
  (run, role, attempt) and next-generation ids for changed requests in
  include/midigenesis/orchestration/durable_role_loops.h and src/orchestration/durable_role_loops.cpp
- [X] T025 askProvider counts replayed turns and their usage against the session budgets (src/orchestration/role.cpp)
- [X] T026 Composer session: runner wired with the run id, resume record draft `composer.resume`, `resumeInfo()`,
  `resumeRun()`, lost-answer decision prompter, stored candidates reused on resume, Session tab button
  `sessionResumeRun` (src/gui/composer_session.h/.cpp)
- [X] T027 Qt-free check tests/core_standalone/role_loop_resume_check.cpp (CTest `core.role_tool_loop_resume`):
  interrupt after turn 2 then resume sends only turns 3..4 (total = N + remaining), the proposal is staged once,
  replays count against the budget, a finished run replays with no send, a new run id starts fresh; an unknown-outcome
  turn is not re-sent until the person decides (agents refused, acknowledgement required); a spent budget refuses
  before sending and the loop stays resumable; a changed request starts generation 2
- [X] T028 GUI check tests/gui/test_composer_resume_run.cpp (CTest `test_composer_resume_run`, offscreen): cancel while
  a turn is in flight, close, reopen (nothing sent), Resume: every loop finishes without a re-sent turn, sends before +
  after = recorded sends, Resume button state follows the run
- [X] T029 Capability map and UX inventory rows for `sessionResumeRun`; Release + core-release builds and targeted tests

Remaining limitation: single provider requests outside a tool loop (roles without tools or with fewer than 2 calls
left) are not journaled per run and are sent again by a resumed run; decisions on restored proposals made before
resuming are not carried into the resumed run (resume is refused once the song changed).

## Follow-up 2026-12-03: track names withheld from tool traffic (FR-008 redaction, MG-179 policy)

Research finding: the privacy layer redacted prompts but not tool results, so `song_summary`, `song_notes` and
`song_plan` sent track names that the privacy summary says are not sent. Contract: contracts/role-tool-use.md section
"Privacy of tool traffic". FR-008 already requires every loop turn to pass the chain's redaction; this makes that
redaction cover tool results and withheld track names (spec.md unchanged, so the gated evidence stays current).

- [X] T030 Red check in tests/core_standalone/role_tool_use_check.cpp (CTest `core.role_tool_use`): a melody
  specialist tool loop through `PrivacyFilteredProvider` over a recording mock; the private track name reaches the
  provider (red log .autonomy/evidence/MG-611/privacy-fix/red-phase.log)
- [X] T031 `TrackAlias`, `StructuredRequest::songTracks`, `songTrackAliases`, `effectiveTrackAliases`,
  `replaceTrackNames`, `SongScopedProvider`; `sanitizeRequest` aliases and redacts tool traffic, the privacy layer
  restores names in the reply (include/midigenesis/ai/provider.h, include/midigenesis/ai/privacy.h,
  src/ai/privacy.cpp)
- [X] T032 Song scope around the provider of coordinator role steps, critique iterations and full-song windows
  (src/orchestration/coordinator.cpp, critique_iteration.cpp, full_song_workflow.cpp)
- [X] T033 Regression checks: withheld names never in anything sent and `lead 1` reaches the real track; shared names
  appear (core.role_tool_use); alias rules, JSON structure, redaction of tool results and restore (tests/unit/test_privacy.cpp)
