# Implementation Plan: Headless AI song flow command

**Branch**: `feat/mg-696-819-headless-flows` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/696-mg-696-headless-ai-song-flow-command/spec.md`

## Summary

Two studio commands, `studio song create` and `studio song status`, run the studio's AI song flow (brief, plan, review,
generate, approve; `mg::composer::AiFlowStep`) headless through the same Qt-free calls the studio page makes
(src/gui/ai_song_flow.cpp is the reference): `composer::saveForDispatch`, `composer::planDraftFromBrief`,
`orch::SongSessionPlanner::begin/receive/planOffline/adoptAndStart`, `composer::generationPlanText`, and for generation the
Qt-free core of the composer session (`mgl::parseText`/`mgl::compile`, `orch::CompositionState::create`,
`orch::Coordinator` with `aiSongSessionRoles()` and the seed). Provider calls go only through MG-685's
`studio::resolveProvider` and `studio::dispatchProvider` (consent 8, budget 9, one call, failure 10, mock and replay
only). Pipelined on MG-685: specify..tasks now; implement after MG-685 is on main.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (composer, orchestration, workspace, mgl), studio command library (src/cli, Qt-free),
MG-685 provider pipeline (src/cli/studio_provider.*)
**Storage**: the song workspace (brief draft, plan attempts, durable session, draft branch commits); no new store
**Testing**: `core.r6_studio_song_flow`, `core.r6_studio_song_fallback_announced` (mg_core_tests, in-memory),
`cli.r6_studio_song` (mg_qt_tests, real SQLite project through `mg::wscli::run`)
**Target Platform**: Windows x64
**Project Type**: CLI command family in the existing studio library
**Performance Goals**: an offline `--until approve` run on an R6-004 brief within the 600 s test timeout (expected seconds)
**Constraints**: Qt-free command library; zero outbound connections; 0 USD; no resend; no silent fallback; main never changed
**Scale/Scope**: 2 commands, about 700 lines of C++ plus 3 test programs

## Constitution Check

- Qt-free core and studio library: PASS (no Qt include in src/cli/studio_song.cpp; the GUI page is unchanged).
- Offline default, no silent fallback, no provider switch, no automatic resend: PASS (FR-006..FR-008; offline plan only
  with `--fallback offline`, announced in result and provenance).
- Save before requests: PASS (brief saved by `saveForDispatch`; the planner records the request before the send).
- Mocks never count as real models: PASS (mock/replay labels from MG-685, `is_mock` true).
- Locks, transactional changes, user approvals: PASS (generation on the flow's draft branch; `--approve` required for
  step 5; promotion stays `studio branch promote`).
- Tooling in C++/CMake: PASS (no Python).

## Project Structure

### Documentation (this feature)

```text
specs/696-mg-696-headless-ai-song-flow-command/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/studio-song.md
├── checklists/
└── tasks.md
```

### Source Code

```text
src/cli/studio_song.cpp            # addSongCommands(Registry&): song create, song status
src/cli/studio_core.h/.cpp         # declaration, flags (--brief --until --approve --resume --abandon-uncertain --fallback)
src/cli/studio_commands.cpp        # addSongCommands(r)
src/cli/studio_sources.cmake       # new source
docs/cli/README.md                 # section "AI song flow"
tests/cli/studio/song/             # song_flow_check.cpp (core), song_cli_check.cpp (cli), briefs/*.json
tests/cli/studio/audit/coverage-map.json, docs/lab/reference/cli/command-catalog.md, studio action audit (regenerated)
```

**Structure Decision**: one new source file in the studio library, registered in the one command table, as MG-685 and
MG-690 did.

## Design

1. **Draft branch**: `song-<brief sha12>` from the current head of the target branch (default main), created at the
   first step and reused by `--resume`; every write goes there.
2. **brief**: parse and validate the brief file (R6-004 sidecar fields + prose; `composer::SongBrief`), then
   `saveForDispatch(service, draft, brief)`; report the ticket hash.
3. **plan**: `planDraftFromBrief`; offline (no `--provider`): `planOffline` with the announcement "offline by default"
   (`fallback.used` false, no provider object). With a provider: `SongSessionPlanner::begin` (request recorded), then
   `dispatchProvider` for the request, then `receive`; a NeedsRepair status sends the repair turn once (the planner's
   bound). Failure: exit 10 with `fallback {used:false, reason}`; with `--fallback offline`, `planOffline` with the
   failure as the announcement reason (`fallback {used:true, reason}`).
4. **review**: the reviewed plan is the proposal's draft with the brief's values restored where the plan diverged
   (`divergences` listed); `generationPlanText(proposal.mgl, reviewed)` must succeed (else exit 5, nothing generated).
5. **generate**: `adoptAndStart(attempt, reviewed, {mode Guided, branch draft}, sessions, TaskActor::user())`, compile the
   generation plan, run `orch::Coordinator` (seed `--seed`, roles `aiSongSessionRoles()`, offline unless a provider was
   selected) and commit the compiled score with the staged role proposals applied onto the draft branch; the proposals
   stay recorded as awaiting approval.
6. **approve**: without `--approve`: outcome `awaiting_approval`. With it: the session's proposals are approved as the
   person's decision (actor user, note "studio song create --approve") and the result commit lands on the draft.
7. **status**: `composer::flowSnapshot(service, draft)` plus the draft head; read-only.
8. **resume**: the step is derived from `flowSnapshot`; an attempt with status uncertain exits 7 unless
   `--abandon-uncertain` (records an abandoned marker and begins a new attempt).
9. **Parity check** (`core.r6_studio_song_flow`): the test calls the same functions in the studio page's order on an
   identical in-memory copy and compares plan text hash and content hash per step.

## Complexity Tracking

None.
