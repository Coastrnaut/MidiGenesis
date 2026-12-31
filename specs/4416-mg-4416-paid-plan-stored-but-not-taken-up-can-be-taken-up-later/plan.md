# Implementation Plan: A paid plan that is stored can be taken up later

**Branch**: named at the build | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4416-mg-4416-paid-plan-stored-but-not-taken-up-can-be-taken-up-later/spec.md`

## Summary

Before the plan step asks anybody, song create looks for the flow's waiting plan: the plan of the recorded request, or the one that was set aside. A readable one is taken up without a send.
`--abandon-uncertain` stops there; only `--abandon-stored-plan ID` goes past it, and then the plan is remembered in the flow record. The studio's flow page gets one check for a plan that can't be read.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the flow record of the draft (JSON in the draft store) gets one optional field; no migration

**Testing**: CTest; the command in-process with the mock provider and a store that fails at a chosen write (MG-4363's check has one); `mg_studio_tests` offscreen

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: command line and desktop application over a Qt-free core

**Performance Goals**: none; the plan history is read once more per call

**Constraints**: no provider call in a test; sent texts unchanged; MG-4363's output format unchanged except for the one sentence

**Scale/Scope**: 4 source files, 2 test files, 1 public page

## Constitution Check

- I, II: no new tool, no network, no Qt in the core. Pass.
- III: one send less than before, and none by itself. Consent and budget run for every new request. Pass.
- IV: the plan is checked before use; a damaged one is refused. Pass.
- V: checks go through the command and the window, each with a planted fault. Pass.
- VI, VII: no claim; no plan text in a message. Pass.
- Studio 2.0: a paid answer that is stored isn't replaced without a question. Pass.

After the design: no change, no violation.

## Design

1. **Find the waiting plan** (`src/cli/studio/studio_song.cpp`, one local function used by create and status): look at the recorded request (`rec["attempt"]`), then at `rec["set_aside"]`. A plan is readable when its
   status is Proposed, its parts were read (`view.draft`) and its text isn't empty. The planner's history already leaves these empty when a fingerprint doesn't match. Status Proposed without them: damaged.
2. **Plan step** (`:553-602`), in this order:
   1. a readable plan waits and neither option is given: take it up (3.);
   2. it waits and `--abandon-stored-plan` names it: go on to the request, with `rec["set_aside"]` = its ID, saved in the same write as the new request's ID (`:637`);
   3. it waits and the ID is another one, or only `--abandon-uncertain` is given: refuse with `studio.song.plan_stored`;
   4. no readable plan, `--abandon-stored-plan` given: refuse with `studio.song.plan_stored`, "no stored plan waits";
   5. no readable plan: today's branches for an unknown outcome and an unrecorded refusal come first; then a damaged plan, also one that was set aside, is refused.
3. **Take up**: `rec["attempt"]` = the plan's request, `source` and `fallback` as for a plan by a model, `set_aside` removed, a newer request without a plan added to `abandoned`; `saveRec("plan")`. Then the code goes on at `:783` as in every resumed flow.
   `out["plan"]["taken_up"]` = true and one warning line. `--plan-prompt` is refused before (`:480`) also when a plan waits.
4. **The failed command's sentence** (`src/cli/studio/studio_core.h/.cpp`): `ArrivedReplies` gets `storedPlan` (the draft's name), set when the planner returned a stored plan (`:755`). The two sentences at `studio_core.cpp:719` and `:735` and `arrivedNote()` then say that the plan is
   stored and that `--resume` takes it up. The reply is shown as before; `keptDraft` isn't set, so MG-4363's rules stay.
5. **Status** (`:1031-1070`): `waiting_plan` {`attempt`, `readable`} and a sentence in `note`.
6. **The studio** (`src/composer/ai_song_flow.cpp:119`): a proposed plan that isn't adopted and can't be read gives the step Plan with a note. `src/gui/ai_song_flow.cpp:153` can then rely on `proposal_`; it is guarded all the same.
7. **Option** (`studio_core.cpp:1007`, the schema at `studio_song.cpp:1082`, the exit table `:127` and `:170`): `--abandon-stored-plan ID`, code `studio.song.plan_stored`, exit 7.
8. **Page**: `docs/cli/README.md`; the generated command catalogue and reference.

## Neighbours in the same files

| File | Neighbour | What to watch |
|---|---|---|
| `studio_song.cpp` | MG-4378 | its check of AI notes comes before the plan step; `--until review --plan-out` must take a waiting plan up in such a song |
| `studio_song.cpp`, `studio_core.*` | MG-4363, MG-4205 | build after MG-4363; its tests of the shown reply stay as they are |
| `ai_song_flow.cpp` | MG-4441, MG-4440 | other functions |

## Project Structure

### Documentation (this feature)

```text
specs/4416-mg-4416-paid-plan-stored-but-not-taken-up-can-be-taken-up-later/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/waiting-plan.md
└── checklists/requirements.md, checklists/paid-plan.md
```

### Source Code (repository root)

```text
src/cli/studio/{studio_song.cpp,studio_core.cpp,studio_core.h}
src/composer/ai_song_flow.cpp   src/gui/ai_song_flow.cpp
tests/cli/studio/song/paid_answer_check.cpp   tests/gui/test_ai_song_flow.cpp
docs/cli/README.md
```

**Structure Decision**: the existing layout, no new file in the product or the tests.

## Complexity Tracking

None.
