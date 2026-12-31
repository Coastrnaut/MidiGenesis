# Implementation Plan: Answers and consent follow a song from "New song with AI"

**Branch**: named at the build | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4440-mg-4440-answers-and-consent-follow-the-saved-song/spec.md`

## Summary

The saved song is made with the ID that the window's temporary song already has. So the consent, the records and the answers are under the right song without being touched. A small reader lists what lies in the song's folder of answers.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: none new

**Storage**: none new; files below `<application data>/claude-cli/projects/<ID>/provider/claude-cli` and `<application data>/claude-api/projects/<fingerprint of the ID>` are read or left alone

**Testing**: CTest; GUI checks offscreen with the fake Claude Code program and the mock provider that `tests/gui/test_verb_reply_kept.cpp`, `test_simple_mode.cpp` and `test_verb_api_route_follows_limits.cpp` use

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application over a Qt-free core

**Performance Goals**: none; the list is read on demand, up to the file sizes that the studio itself writes

**Constraints**: consent texts and sent texts unchanged; no file of an answer is written, moved or deleted

**Scale/Scope**: about 13 source files (one pair new), 2 new test files, 2 public pages

## Constitution Check

- I, II: no new tool, no network, core stays Qt-free. Pass.
- III: consent before the first call of each song, checked at every send by the present code; it can't reach a second song. Pass.
- IV: no note is touched. Pass.
- V: each requirement has a check through the window and a planted fault. Pass.
- VI, VII: the list names time, action, model and file; nothing leaves the computer. Pass.
- Studio 2.0: a paid answer is easier to find and is never moved. Pass.

After the design: no change, no violation.

## Design

1. **A given ID** (`include/midigenesis/workspace/service.h:294`, `src/workspace/service.cpp:447-452`): `WorkspaceService::create` gets an overload, or an optional last parameter, with the `WorkspaceId` to use. Everything else of it stays: the title is checked, a store that already
   holds a song is refused. `newProjectIdentity` isn't changed; its ID is replaced after the title was checked.
2. **Saving** (`src/gui/document.h:98`, `src/gui/document.cpp:1165-1173`): `writeSongFolder` passes such an ID on. Without one it makes a new one, as today; the factory (`studio_shell.cpp:2038`) and other callers stay so.
3. **The window** (`src/gui/ai_new_song_window.cpp`): it holds the ID under which it files. At first it is the temporary song's (`:42`). `store()` (`:106-160`) hands it to `storeChartSong` and `storeSong` as a new last parameter. Only after a successful save (`:137`) it takes a new one
   (`processIdGenerator`) and gives it to the panel. A failed save changes nothing.
4. **The panel** (`src/gui/ai_verb_panel.cpp:628`, `src/gui/brief_editor.cpp:699`): both take the ID from one function: the one set by the host, else that of the song. Only the new-song window sets it. When it was renewed while the window stays open, the status line of the window gets the sentence of the contract.
5. **Running or finished sends**: a send takes its ID at its start (`:628`, `:699`). The outcome line (`cli_verb_transport.cpp:151-168`) uses the transport's ID, which is still the one of that send, because the next `setProject` comes with the next send. The builder checks this for the outcome that Apply itself writes, and renews the ID after it.
6. **The reader** (new: `include/midigenesis/qt/stored_answers.h`, `src/qt/stored_answers.cpp`): `storedAnswers(folder)` reads `calls.jsonl` line by line and the names in `replies/`. A row per answer file, joined with its record through `reply_path`, for older records through `call-<number>.txt`. Raw streams (`.stream.jsonl`)
   are listed as "raw output of a call without a usable answer", beside their call, newest first. See [contracts/stored-answers.md](contracts/stored-answers.md). A row holds no text; the text is read when the person asks for it.
7. **The list** (`src/gui/ai_verb_panel.*`): a button **Stored answers of this song** opens a window with the list, the text (read only, as plain text) and **Open folder**. The folder comes from the data folder that the studio gave to the Claude Code route at start (`src/gui/ai_connection_wiring.cpp:164`), not from the route: the answers
   are there also when Claude Code isn't connected today. In the new-song window the button isn't shown; the song isn't saved yet, and the answers are in the window itself.
8. **Pages**: `docs/guides/privacy-security.md`, `docs/guides/ai-composer.md`, held by `backlog.mg_4440.ac01_pages`; the lists that name window parts, when their check asks.

## Neighbours in the same files

| File | Neighbour | What to watch |
|---|---|---|
| `ai_new_song_window.cpp` | MG-4441 | closing asks about running requests; it changes `mayCloseNow`, this feature `store` |
| `ai_verb_panel.cpp`, `brief_editor.cpp` | MG-4441, MG-4447, MG-4443 | other functions; the two lines that name the song's ID are changed here only |
| `cli_studio_route.cpp` | MG-4373 (built) | the reader follows its names; it changes nothing there |
| `document.cpp` | MG-4349 (passed), MG-4259 | `writeSongFolder` gets one optional parameter |

## Project Structure

### Documentation (this feature)

```text
specs/4440-mg-4440-answers-and-consent-follow-the-saved-song/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/stored-answers.md
└── checklists/requirements.md  checklists/consent-and-answers.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/service.h, src/workspace/service.cpp     # a given ID
src/gui/document.h, src/gui/document.cpp                               # passes it on
src/gui/ai_new_song_window.h/.cpp                                      # holds it, uses it once
src/gui/ai_verb_panel.h/.cpp, src/gui/brief_editor.h/.cpp              # file under it; the list
include/midigenesis/qt/stored_answers.h, src/qt/stored_answers.cpp     # the reader
tests/gui (one new file), tests/qt (one new file); docs/guides/privacy-security.md, docs/guides/ai-composer.md
```

**Structure Decision**: the rule "one ID, one song" is in the window that makes the song. The workspace code only accepts a given ID.

**Session 2026-12-26 (FR-014)**: `src/workspace/private_present.cpp` reads the call records that its caller names; `src/gui/ai_connection_wiring.cpp` names the studio's two (Claude Code, Claude API) by the song's ID, and `src/gui/document.cpp`
says whether these are all. No new record, no new sentence, no request.

## Complexity Tracking

None.
