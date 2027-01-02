# Implementation Plan: An access key in the plan text is stored nowhere

**Branch**: `feat/mg-5023-plan-text-key` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5023-mg-5023-key-in-plan-text/spec.md`

## Summary

The check sits where texts are stored, not where they are typed: in the song's store of drafts, in the compile step that makes a version, in the store of plans and in the store of repaired AI plans. Every way in then meets it. A stored draft
of an earlier version is cleaned when it is read, and the next checkpoint writes it back.

## Technical Context

**Language/Version**: C++20, Qt 6 (window part)

**Primary Dependencies**: none new; MG-4498 (the rule), MG-4942 (what the window does with a refused text)

**Storage**: the drafts of a branch in a checkpoint; formats unchanged

**Testing**: CTest; Qt-free checks on a store in memory, window tests offscreen on a song folder; made-up keys

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop studio, command line, MCP server and Qt-free core

**Performance Goals**: one pass over a text of at most 1 MiB at each change; the text was already copied at each change before

**Constraints**: no request text and no stored format changes; no new sentence

**Scale/Scope**: 15 source files with their headers, 14 test files

## Constitution Check

- I, II: the rule and three of the four checks are in the Qt-free core. Pass.
- III: nothing is sent; a credential stays out of the song. Pass.
- IV: no change to the music; a refused compile writes nothing. Pass.
- V: each requirement has a test with a planted fault. Pass.
- VI, VII: old songs stay readable; old versions aren't rewritten. Pass.

After the design: no change, no violation.

## Design

- `include/midigenesis/core/key_text.h` (MG-4498) also gets `jsonTextWithoutKeys`, moved from src/composer/quickstart.cpp: drafts of the brief and of a run are JSON texts, in which an escape can stand before the key.
- `ws::draftHoldsNoKey(key, text)` in src/workspace/plan_bridge.cpp refuses `mgl.source`, `composer.brief` and `composer.resume` with `ws.draft.key_text`. `CheckpointScheduler::setDraft` asks it, and so do both doors of the window behind
  it, `StudioDocument::setDraftDirty` and `StudioDocument::saveDraft`; `ws::saveDraft` asks it for every other writer (FR-001).
- `ws::latestDrafts` cleans the three texts of the stored bundle and sets `keysRemoved`; `CheckpointScheduler::create` then starts with something to store, unless the song is read-only (FR-007). Every reader that shows or uses a draft goes through `latestDrafts`.
- `WorkspaceService::checkpoint` is the one place that stores a checkpoint. It stores `checkpointDraftWithoutKeys` of what it gets, so `PauseControl::resume` and `SessionControls::saveAndClose`, which carry on the stored bytes, need no check
  of their own. The command `checkpoint.create` asks first and refuses (FR-009).
- `findKey` reads over invisible characters and reads no run of characters twice. `planTextHoldsKey` and `planTextWithoutKeys` read a plan text as it stands and with its escapes; every check of a plan text uses them.
- `readLegacy` notes `planHoldsKey` for a plan file; `importLegacy` and both `album add-track` commands refuse it before the first version. Reading a plan file only to analyse it isn't refused. `checkPlanText` (the songs of `auto album`) and `cmdAutoRun` refuse it before a run starts.
- `MglEditorPanel::offerDraft` is the former handler of a changed text. It keeps the refusal for the plan state (FR-002). *Edit here* calls it for a typed text that the song refuses, instead of putting the song's text over it.
- `ws::compilePlan` refuses with `ws.plan.key_text` at the start; the MCP tool `mgl.compile_candidate`, which doesn't go through it, does the same for the song and for a session, whose candidate `song.propose` can store. `MglEditorPanel::applyPlan` refuses first, also for a song without a folder (FR-003).
- `ComposerSessionService::startFromPlanText` refuses with "Cannot start: %1" (FR-004).
- `keyRules` in src/orchestration/plan_editing.cpp checks all text fields of a plan before the other text rules, because those can repeat a word. `PlanEditor::save` and `createAlternative` reach it through `planTextProblems`, the form
  through `validatePlanDraft`; `start` asks it for stored plans (FR-005).
- `SongSessionPlanner::repairRefused` refuses the edited text (FR-006).

## Project Structure

### Documentation (this feature)

```text
specs/5023-mg-5023-key-in-plan-text/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
└── checklists/requirements.md, checklists/privacy.md
```

### Source Code (repository root)

```text
include/midigenesis/core/key_text.h, src/composer/quickstart.cpp
include/midigenesis/workspace/plan_bridge.h, src/workspace/plan_bridge.cpp, src/workspace/checkpoint_scheduler.cpp
src/workspace/service.cpp, src/workspace/commands.cpp, include/midigenesis/workspace/legacy_import.h, src/workspace/legacy_import.cpp, src/cli_ws/ws_cli.cpp, src/cli/studio/studio_album_export.cpp
src/orchestration/plan_editing.cpp, src/orchestration/llm_song_plan.cpp, src/mcp/tools/authoring_tools.cpp
src/gui/mgl_editor.h, src/gui/mgl_editor.cpp, src/gui/mainwindow.cpp, src/gui/composer_session.cpp
tests/core_standalone/: workspace_checkpoint_check.cpp, workspace_plan_bridge_check.cpp, plan_editing_check.cpp, refused_plan_check.cpp, mcp_authoring_check.cpp,
  workspace_service_check.cpp, workspace_legacy_import_check.cpp, checkpoint_residual_check.cpp, session_controls_check.cpp, composer_quickstart_check.cpp
tests/cli/studio/album_planned/album_planned_check.cpp, tests/support/raw_checkpoint.h (an old checkpoint for tests)
tests/gui/: test_mg5023_key_in_plan_text.cpp, test_composer_resume_run.cpp
```

**Structure Decision**: existing files, and one test helper.

**On main (2026-12-31)**: taken over by hand, because the old branch rests on MG-4742/4743, MG-4767 and MG-4942. `latestDrafts` does the cleaning itself and names a removed key by its optional last argument; *Edit here* is not on main.

## Sentences

All exist: "The %1 contains something that looks like an access key; remove it." (for "plan text", "song brief", "plan" and "draft"), "Not stored with the song: %1. This text is only in this window.", "draft not saved: ", "apply refused: ",
"Cannot start: %1".

For the owner, with the wording branch of MG-4498: a sentence that says that an old key was taken out and that older saved states and backups of the song can still hold it.

## Complexity Tracking

No violation.
