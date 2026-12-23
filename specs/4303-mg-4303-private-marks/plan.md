# Implementation Plan: Real private marks (MG-4303)

**Branch**: `spec/mg-4303-private-marks` (specification and build) | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4303-mg-4303-private-marks/spec.md`

> **The owner said yes on 2026-12-23.** Stage 1 is built now, on one branch, as MG-4303 and MG-4338 to MG-4342. Stage 2 (MG-4343 to MG-4345)
> isn't built.
>
> **Ledger**: the ids are reserved in the lead's list. `mg_ledger bind` was NOT run by the author; the lead does it.

## Summary

A song gets a list of private marks, stored in the song. Two pieces do the protecting:

1. **The gate.** Every request says which song content it holds and under which marks. One layer in the shared provider chain
   compares this with the present marks of the song directly before the send, and refuses otherwise. A request that says
   nothing is refused. So a forgotten route is closed, not open. The request brings its own way to read the marks of the song it was made from,
   because a connection can live longer than the song that is open.
2. **The cleaned copy.** One function makes a copy of the song without the marked parts. Everything a route sends is worked out
   from that copy, so names, counts, measured values and findings can't leak by accident.

**Stage 1** builds the marks and the gate, and every route refuses a song with any mark. After stage 1 people can use marks and
the promise is true. **Stage 2** builds the cleaned copy and opens route after route to "leave out".

## Technical Context

**Language/Version**: C++20, MSVC (Windows of record), GCC, Clang

**Primary Dependencies**: Qt 6 for the window and the provider chain; marks, cleaned copy and gate rules are Qt-free (`mg_core`)

**Storage**: inside the score JSON: metadata key `privacy.marks`, and document version 2 for a song with marks. No new database table

**Testing**: CTest; core checks (`tests/core_standalone`), Qt tests offscreen with a recording stand-in provider, the MCP servers over
stdio, the command line. No test contacts a provider

**Target Platform**: Windows x64; Linux x64 and macOS arm64 must build and pass

**Project Type**: desktop application, command line and two MCP servers on one core library

**Performance Goals**: SC-009: at most 50 ms more before a send for 10,000 notes

**Constraints**: the check never uses a connection or object of another thread (sends run on worker threads); songs without marks keep every byte of file, fingerprint and request text (FR-018). No new dependency

**Scale/Scope**: 12 routes, 110 MCP tools, 20 roles, about 45 source files in all stages

## Constitution Check

*Checked before research and again after the design.*

| Principle | Result |
|---|---|
| I Native toolchains | Pass. No new toolchain, no platform code. |
| II Local-first, deterministic core | Pass. Marks and copy are deterministic, without Qt or network. Offline work isn't restricted. |
| III Safe optional integrations | Pass, stronger than today: less leaves the program. A refusal never starts a fallback or another provider (FR-023). |
| IV Verified MIDI correctness | Pass. MIDI bytes don't change. Originals are never overwritten. |
| V Honest verification | Pass. One test for each route, one planted fault for each test, logs named. |
| VI No unsupported claims | Pass. Public pages change only when all routes obey (FR-036, FR-037), and name the limits (files, assistants with file access). |
| VII Privacy, provenance | Pass. This is its purpose. |
| Studio 2.0: one commit path, saved work | Pass. Marks go through the one commit path. A refusal keeps the person's work. |
| Workflow: spec for every id | Open on purpose: every id below needs its own spec folder; this folder holds the shared rules. |

No violation, so no complexity table.

## What exists and how it is used

| Existing piece | Use |
|---|---|
| `src/core/region_locks.cpp` (key `locks.regions`, fails closed when unreadable) | Pattern for storing and reading marks. Not reused as is: locks aren't merged, and undo may change them. |
| `src/ai/consent/send_rights.cpp` (MG-3449: material and confirmation checked by every verb transport) | Pattern for the statement of content. |
| `ProviderFactory::build`, `src/qt/provider_factory.cpp:256` | The one place where chains are built. Its 8 callers in the product: `ai_connection.cpp:337`, `mainwindow.cpp:516, 2020, 2099`, `panels.cpp:1008`, `provider_studio.cpp:1243`, `studio_host.cpp:699`, `cli_studio_route.cpp:734`, `factory_cli_route.cpp:70`. The gate goes in here. |
| `ProviderChain::complete`, `ModelPlanProvider::complete` | Take two texts and no request, so they can't say what they hold. They get a statement of their own; without it they are refused. |
| `ApiVerbRoute::send` and `ApiRouteVerbTransport::send` | Ask for consent and book cost before the chain. The marks are asked before both. |
| `src/ai/provider/batch_send.cpp:312, 347` | Sends through its own filter, beside the chain. Needs the gate too. |
| `ai::songForProvider`, `src/ai/consent/sent_names.cpp:78`, called at 6 places | Already "the copy for a provider" for names. The cleaned copy is made at the same places. `src/ai/verbs.cpp` doesn't call it and must. |
| `runSongTool`, `src/orchestration/song_tools.cpp:935` | One entry for all song tools of the roles. |
| MCP `Target::shown()` (`src/mcp/tools/tool_support.h:205`), tool call dispatch (`src/mcp/protocol/server.cpp:349`), `readResource` (`src/mcp/resources.cpp:286`) | Entries for both servers. |
| `buildScopedContext`, `excludedBars`, `buildBarDiffRequest` | Not used by the build. They judge a note by its start only and send chords and section names of private bars. Their removal, with rows T32 and "Private tracks and regions are never shared" of the public page, is part of id F. |

## Project Structure

### Documentation (this feature)

```text
specs/4303-mg-4303-private-marks/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── private-marks.md     # stored form, life of a mark, commands, codes
│   ├── send-gate.md         # statement of content, gate, what the person sees
│   └── route-tests.md       # one test and one planted fault for each route
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/core/private_marks.h      new   marks: read, check, set, state, cover, carry, join
src/core/private_marks.cpp                    new
include/midigenesis/ai/private_gate.h         new   statement of content, gate rules, provider layer
src/ai/consent/private_gate.cpp               new
include/midigenesis/ai/cleaned_song.h         new   stage 2: cleaned copy and what was left out
src/ai/consent/cleaned_song.cpp               new
src/cli/studio/studio_private.cpp             new   studio private list | add | remove
src/gui/private_marks_panel.{h,cpp}           new   list, add, remove
src/gui/private_line.{h,cpp}                  new   the line before each send
tests/core_standalone, tests/qt, tests/gui, tests/mcp   see contracts/route-tests.md
```

**Structure Decision**: no new module. Marks belong to the core because score, workspace, merge and command line need them. Gate and
copy belong to the consent part of the AI module. The core never links Qt.

## The ids of the build

The letters stand for ids of the lead's list. Each has its own spec folder with its own tasks; this folder holds the shared rules, and MG-4303 itself.
The order is A, then B, C and D, then E, then F. All of stage 1 is on one branch and is gated as one batch, so no person ever sees half of it (FR-037).

| Id | What | Files changed or new | Tests (each with a planted fault) | Needs |
|---|---|---|---|---|
| **A** MG-4303 marks-in-the-song | Stored form, document version 2, states, one commit path, undo, redo, restore, branch, merge, promotion, archive, song file, old and damaged songs | about 14: `private_marks`, `score.cpp`, `project.cpp`, `service.cpp`, `revision_restore.cpp`, `selective_merge.cpp`, `merge_action.cpp`, `candidate_promotion.cpp`, `document.cpp`, `mgl/compiler.cpp`, `chart_refresh.cpp`, `midi_reimport.cpp`, `candidate_record.cpp` | 7 | - |
| **B** MG-4338 gate-refuses-marked-songs | Statement of content, gate (outer place and at the adapter), all of R1 to R11 state their content and refuse; saved requests, waiting tasks, retries, running roles | about 18: `private_gate`, `provider.h`, `provider_factory.cpp`, `batch_send.cpp`, `verbs.cpp`, `api_verb_route.cpp`, `cli_studio_route.cpp`, `factory_cli_route.cpp`, `factory_run.cpp`, `ai_connection.cpp`, `ai_song_flow.cpp`, `mainwindow.cpp`, `coordinator.cpp`, `toolloop.cpp`, `revision_request.cpp`, `contextual_actions.cpp`, `studio_host.cpp`, `independent_critic.cpp`, `scoped_accept.cpp` | 19 | A |
| **C** MG-4339 mcp-refuses-marked-songs | Both servers: tools, resources, lists, history, error texts; the fixed line in plan and chart text | about 9: `server.cpp`, `workspace.cpp`, `resources.cpp`, `song_workspace_tools.cpp`, `mgl_tools.cpp`, `evaluation_tools.cpp`, `critique_check_tools.cpp`, `authoring_tools.cpp`, `memory_tools.cpp` | 2 | A |
| **D** MG-4340 edits-keep-marks | Insert, delete, move, copy, duplicate and vary music; exports say what they don't carry | about 10: section and time edits in `src/arrange`, piano roll clipboard and edit, offline variation, export assistant, `mgl/format.cpp`, chart text export, song from source | 2 | A |
| **E** MG-4341 marks-in-window-and-command-line | Panel, signs, question at removal, line before each send, name in the person's words, list of earlier sends, `studio private` | about 15 | 5 | A to D |
| **F** MG-4342 public-texts-on-marks | Pages, settings text, consent question, MCP guide, threat register; the unused functions go | about 10 | 1 | E |
| | **End of stage 1: people can set marks; every AI route refuses such a song** | | | |
| **G** MG-4343 (not now) leave-out-in-verbs-and-regenerate | Cleaned copy; Ask (R1, R2); R4 to R6; stored critique | about 9 | 1 new, 3 changed | F, MG-4315 |
| **H** MG-4344 (not now) leave-out-in-roles-and-critique | R7 first text, tools and repairs; R8; plan-only tools not offered | about 10 | 3 changed | G |
| **I** MG-4345 (not now) leave-out-in-mcp | R12 answers from the cleaned copy, neutral version handles, changes to marked places | about 12 | 1 changed | G, MG-4322 |

Stage 1: 6 ids, about 75 file changes (some files are touched by several ids), 36 tests in about 20 test files. Stage 2: 3 ids, about 30 file
changes, 2 new tests (one of them measures the speed), and 7 route tests that change from "refused" to "left out". Related ids are gated together in batches.
MG-4314 and MG-4323 come before stage 2; stage 1 sends nothing of a marked song, so it does not wait for them.

## Risks

- **Song A's text sent after song B was opened.** Guard: the request carries the source of its own song (research D13).
- **Drafts of an assistant without the mark.** Guard: the marks of all branch heads count together; joined when the draft is taken over (research D5).
- **An older version turned into a branch or file.** Guard: present marks are joined there (FR-012).

- **A path that builds a new song and forgets the marks** (compile, chart refresh, import). Guard: the commit path compares with the
  version before; a lost mark that no person removed makes the whole song private (FR-015).
- **A text made earlier from the full song** (critique, summary, saved request, tool results of an earlier turn). Guard: each stored text
  carries the mark fingerprint it was made under; the gate compares.
- **The retry inside the budget layer** runs below the gate. Guard: a second, small check directly around the adapter.
- **Version tokens and fingerprints** of the full song in requests (`BASE ... score=`) and MCP answers. Guard: FR-006, research D8.
- **Tests that show only what they look for.** Guard: SC-008, two songs that differ only in the marked part must give the same bytes.
