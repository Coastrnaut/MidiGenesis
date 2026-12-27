# Implementation Plan: Ask before an older song is upgraded

**Branch**: `feat/mg-5235-ask-before-upgrade` | **Date**: 2026-12-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5235-mg-5235-ask-before-song-upgrade/spec.md`

## Summary

Every way to open a song folder in the studio goes through one function, `StudioDocument::attachImpl`. It already checks the song file
read-only before the writable opening that upgrades it, and it knows then that an upgrade is due. The question is asked at that one point. The window
gives the document the question; without one the answer is no. The command-line programs open songs for writing in three places; each writes one
line when the opening made an upgrade.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: Qt 6 Core, Sql and Widgets; mg_core for the text of the command line

**Storage**: the song file `workspace.sqlite` (version 12) and `migration-backups`; both formats unchanged

**Testing**: QtTest offscreen `test_mg5235_ask_before_upgrade` (window, start screen, both command-line programs), `core.workspace_migration_safety_standalone`
(the line), and the older tests that upgrade a song on purpose

**Target Platform**: Windows x64; Linux and macOS as development platforms (no platform code)

**Project Type**: desktop application and command-line programs

**Performance Goals**: nothing measurable: one more field read from a file that is open for the check already

**Constraints**: offline; stdout and exit codes of the commands unchanged; no question in a command

**Scale/Scope**: 2 studio files, 3 command-line files, 1 mg_core file, 1 new test, 1 guide section

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Result |
|---|---|
| I. Native toolchains | Pass: no platform code |
| II. Local-first, deterministic core | Pass: mg_core gets one text function without Qt |
| III. Modular engines, safe integrations | Pass: no provider, no network |
| IV. Verified MIDI correctness | Pass: no musical data changes |
| V. Proportionate, honest verification | Pass: one test for each way in, and a run on the code before the change |
| VI. No unsupported claims | Pass: the guide says what the copy does not hold |
| VII. Privacy | Pass: a path on this computer, shown only to its user |
| Studio 2.0 durable composition and human control | Pass: the person decides before a stored song changes |

After design: unchanged, no violation.

## Project Structure

### Documentation (this feature)

```text
specs/5235-mg-5235-ask-before-song-upgrade/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/upgrade-question.md
└── checklists/requirements.md, upgrade-consent.md
```

### Source Code (repository root)

```text
src/gui/document.{h,cpp}                          the point where the upgrade is asked for; the decider; no decider = no upgrade
src/gui/mainwindow.{h,cpp}                        the question (W1); the message kept after a start (W2)
include/midigenesis/workspace/migration_safety.h  songUpgradeLine (W5)
src/workspace/migration_safety.cpp
src/cli_ws/ws_cli.cpp, studio_host.cpp, mcp_main.cpp   print the line after an opening that upgraded
docs/guides/troubleshooting.md, docs/architecture/README.md, docs/cli/README.md
tests/gui/test_mg5235_ask_before_upgrade.cpp      new
tests/gui/test_mg4049_damaged_song_guard.cpp, test_restore_upgrade_copy.cpp   say yes to the upgrade they want
tests/core_standalone/workspace_migration_safety_check.cpp   the line
tests/qt/CMakeLists.txt                           the paths of the two programs for the new test
```

**Structure Decision**: no new class and no new file in the product. The question sits where all openings meet, not at each caller.

## Complexity Tracking

No violation.
