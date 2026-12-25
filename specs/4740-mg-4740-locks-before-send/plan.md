# Implementation Plan: Locks are checked before an AI request for a song change is sent

**Branch**: `feat/mg-4740-locks-before-send` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4740-mg-4740-locks-before-send/spec.md`

## Summary

One Qt-free function, `ws::lockInTheWayOfSend(song, reach)`, says whether the locks of a song refuse every answer a request could bring. It makes trial
changes on copies and asks `ws::checkLockRule` (MG-3931), the rule of the commit. It returns "" (send) or the sentence for the person. The run of Write,
the verb request builder and the contextual preview ask it at the preview and again right before each send. The AI song page asks MG-4043's own test
of a plan again before its repair request.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (no Qt); Qt 6 Widgets for the windows

**Storage**: the song workspace (SQLite or memory store); this feature writes no new kind of record

**Testing**: CTest; core programs with CHECK macros, Qt Test offscreen; stand-in transports only

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: desktop studio, command line and MCP server over one core library

**Performance Goals**: the check of a song of 10,000 notes with every section locked takes less than 1 s (SC-006)

**Constraints**: request bytes unchanged for a request that goes out (FR-007); mg_core never links Qt; no new consent, budget or network path

**Scale/Scope**: one new function; six callers; about 400 lines with tests

## Constitution Check

*GATE: passed before Phase 0; checked again after Phase 1 with the same result.*

- **I, II**: C++20 in mg_core and the existing windows; no Qt in the core; no request leaves the computer in any test.
- **III**: no new option, provider or download; the offline engines keep their behaviour.
- **IV**: locks keep deciding at the commit; the new check only asks earlier and fails closed when region locks cannot be read.
- **V**: each check has a test that turns red without it; the evidence names its logs.
- **VI, VII**: no quality claim; the refusal never shows the person's own reason of a region lock.
- **Studio 2.0**: "Locks, scope and stale revision checks MUST precede every mutation"; here they also precede the paid request. A paid reply stays stored.

No violation; Complexity Tracking is empty.

## Project Structure

### Documentation (this feature)

```text
specs/4740-mg-4740-locks-before-send/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/locks-before-send.md   # the function, the codes, the wording, the table of sending routes
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/lock_send_check.h     # new: SendReach, lockInTheWayOfSend
src/workspace/lock_send_check.cpp                   # new
src/orchestration/sentence_song.cpp                 # start of a run, brief, write, repair
src/ai/verbs.cpp (+ .h)                             # Create, Section edit, Global change
src/gui/ai_verb_panel.cpp (+ .h)                    # the open song for Create; the check at Send
src/gui/brief_editor.cpp                            # a repair that was not sent because of a lock is said
src/orchestration/contextual_actions.cpp (+ .h)     # the preview of a provider action; the check for each request
src/gui/ai_connection.cpp                           # asks it before each request
src/gui/context_action_dialog.cpp                   # a preview that a lock refuses is taken back
src/orchestration/llm_song_plan.cpp (+ .h)          # a check before a further plan request is recorded
src/gui/ai_song_flow.cpp (+ .h)                     # sets it; the words
tests/core/test_lock_send_check.cpp                 # new: the function
tests/core/test_proof_e_flow.cpp, test_ai_verbs.cpp # the run and the builder
tests/gui/test_ai_verbs_gui.cpp, test_mg4443_actions_reach_the_model.cpp, test_proof_e_gui.cpp  # one new test in each, with its counting stand-ins
```

**Structure Decision**: the function sits beside the lock rule in `workspace`, because `ai`, `orchestration` and `gui` already use that module.

## Phases

1. The function and its core test.
2. The run (brief, Write, repair).
3. The verbs (builder, panel).
4. The contextual actions (preview, each request, window).
5. The repair request of the AI song page.
6. The window test, the plants, the table of routes, the area tests; the generated lists last.

## Complexity Tracking

Empty.
