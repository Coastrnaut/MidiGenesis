# Implementation Plan: A paid AI answer has a place in a song that already holds AI notes

**Branch**: named at the build | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4378-mg-4378-paid-new-song-has-a-place-to-be-stored/spec.md`

## Summary

The one function that stores a proposal (`ws::saveCandidate`) can be told which AI step of the person it belongs to. The proposal's draft line then carries MG-4447's mark, and
MG-4447's narrow exception lets its first version pass the AI-notes rule. The composer session and the AI actions give their step; nobody else does. `studio song
create` asks before it saves anything whether its start version holds AI notes, and refuses there.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the song folder's store; one optional field in an existing event (MG-4447's), no new table, no migration

**Testing**: CTest; core checks with the memory store, `mg_studio_tests` offscreen, the studio command in-process with the mock provider

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application with a Qt-free core and a command line

**Performance Goals**: none new; the check of song create reads one version

**Constraints**: core stays Qt-free; no provider call in a test; sent texts and consent sentences unchanged; the refusal code stays `ws.service.ai_notes_protected`

**Scale/Scope**: about 13 source files, 3 test files, 2 public pages

## Constitution Check

- I, II: no new tool, no network, core without Qt. Pass.
- III: no new send; one place asks less than before. Consent, budget and announcements are untouched. Pass.
- IV: locks and every other check run before the exception and as today. Pass.
- V: the checks go through windows and the command; each has a planted fault. Pass.
- VI, VII: no claim, no song text in a message or a mark. Pass.
- Studio 2.0: one commit path; proposals stay drafts until the person decides. Pass.

After the design: no change, no violation.

## Design

1. **Proposal of a step** (`include/midigenesis/workspace/workbench_bridge.h`, `src/workspace/workbench_bridge.cpp`): `saveCandidate` gets an optional last argument
   `PersonsStep{ws::Actor person; std::string id;}`. With it the line and its version are stored by a form of `commitOnNewBranch` that writes the line as the person's own
   (MG-4447's `runId` of `writeBranch`) and the version as the agent's, with `ChangeRequest::ownRun` = the step's id, in one transaction. Without it: today's code.
   An empty leftover line is never used again by a step: its mark is written only together with the line, so it can't carry one.
2. **Service** (`include/midigenesis/workspace/service.h`, `src/workspace/service.cpp`): the form of `commitOnNewBranch` with the person and the step's id. It refuses a person who
   is not one in an interactive program (`ws.service.not_permitted`), as `createRunBranch` does. The rule in `prepare` is MG-4447's and is not touched.
3. **Candidate store** (`candidate_store.h/.cpp`): `CandidateStoreOptions` gets the same optional step and hands it on.
4. **Who gives the step**: `composer_session.cpp` at both places (the ID of the session's run, `ws::Actor::user()`); `contextual_actions.cpp` for the provider and the offline route (the action's id) and
   `variant_jobs.cpp` (the job's id). Both take the person from the window's request (`ContextActionRequest`, `VariantRunOptions`), not from the task's actor, because the
   task's actor can't tell a program from a person. `context_action_dialog` and `variant_generation_panel` set it (`context_ai_actions` only opens the dialog).
   Decision (lead, 2026-12-23): the session's step is marked with the run ID, provided one run never spans two stored sessions.
   By reading, that holds in `composer_session.cpp`: every start takes a new run ID (`newRunId`). Only Resume keeps the ID, and it takes the stored session from the same resume record.
   A session restored after reopening has no run and stores no candidate; approving there uses the candidates stored before. One stored session may have several runs.
5. **Refused all the same**: `contextual_actions.cpp`: when the song refuses an answer (every code but those of the store itself: `ws.store.*`, `ws.blob.*`, `ws.id.*` and `ws.service.read_only`; one function, `isStoringTrouble`), it goes through `keepRefused` with the refusal's code and
   sentence, and the next alternative goes on. A store error stops as today. `variant_jobs.cpp` `finish`: the same refusal becomes a result row (Refused, code, words, requests and
   tokens counted) and a kept refused answer, instead of returning before the row is written.
6. **song create** (`src/cli/studio/studio_song.cpp`): `chartproj::holdsAiNotes(score)` (new, `chart_project.h/.cpp`: the song names an AI as its writer, because a compile drops that name and is refused for it even when no note names a chart line). After the flow record is read
   and before `createBranch`: the start version is the draft's head when the flow exists, else the head of `--branch`. When it holds AI notes and (a provider is given, the plan step isn't
   reached and the call goes past brief) or (generate isn't reached and the call goes to it): refuse. Reading the draft comes first, the new branch after. The plan file is written at review
   already when `--until review` is given. `studio_core.cpp`: `ws.service.ai_notes_protected` ends with exit 7 (today 3, the default of unknown codes).
7. **Apply MGL plan** (`src/gui/mgl_editor.cpp:586`, `src/gui/document.cpp` `commitPlan`, `src/workspace/plan_bridge.cpp` `compilePlan`): `CompileRequest::personAccepts`, set by the editor's Apply only (not by Load MGL plan, `composer_workbench.cpp:263`). It
   becomes a field of `ChangeRequest` that `checkAiChartNotes` honours only for a person in an interactive program. The compiled song takes over the writer's name (`mgchart.writer`); the chart's text and its fingerprint aren't taken over, because the notes no longer come from it. After that
   the rule must protect the compiled notes: today it looks for notes that name a chart line (`chart_project.cpp:275`), so in a song with a writer and no chart text all notes count.
8. **Pages**: `docs/guides/ai-composer.md`, `docs/cli/README.md`; the generated command list when its text changes.

## Neighbours in the same files

| File | Neighbour | What to watch |
|---|---|---|
| `service.cpp`, `chart_project.cpp` | MG-4447 | build on its mark and `ownRun`; add no second exception |
| `contextual_actions.cpp`, `context_action_dialog.*` | MG-4443, MG-4400 | after them; the answer runs off the window's thread, the store on it |
| `studio_song.cpp` | MG-4416 | its take-up comes after this check and asks nothing |
| `composer_session.cpp` | MG-4359, MG-4441 | other functions |

## Project Structure

### Documentation (this feature)

```text
specs/4378-mg-4378-paid-new-song-has-a-place-to-be-stored/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/proposal-line.md
└── checklists/requirements.md, checklists/paid-and-protected.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/{service,workbench_bridge,chart_project}.h   src/workspace/ (the same three)
include/midigenesis/orchestration/{candidate_store,contextual_actions,variant_jobs}.h   src/orchestration/ (candidates/, variants/)
src/gui/{composer_session,context_action_dialog,variant_generation_panel,document,mgl_editor}.cpp
src/cli/studio/{studio_song,studio_core}.cpp
tests/core_standalone/mg4378_proposal_in_ai_song_check.cpp (new)
tests/gui/test_ai_answer_in_ai_song.cpp (new)
tests/cli/studio/song/{song_cli_check,song_launch_check}.cpp
docs/guides/ai-composer.md   docs/cli/README.md
```

**Structure Decision**: the existing layout; two new test files, no new product file.

## Complexity Tracking

None.
