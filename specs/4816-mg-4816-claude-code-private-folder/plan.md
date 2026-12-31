# Implementation Plan: Claude Code starts in a private folder without the user name (MG-4816)

**Branch**: `feat/mg-4816-cli-folder-private` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4816-mg-4816-claude-code-private-folder/spec.md`

## Summary

One small class makes a new folder in the system's common place (ProgramData on Windows, `/tmp` on Linux and macOS), open to the current user only, and removes it when it goes out of scope. All three places that start Claude Code use it. Without a folder they start nothing.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows; GCC and Clang in CI)

**Primary Dependencies**: Qt 6 Core, `mg_qtsupport`; Windows access lists; POSIX `mkdtemp`

**Storage**: a temporary folder for each start; nothing stored

**Testing**: QtTest and the factory's command line test with `fake_claude_cli`, which writes down its working folder

**Target Platform**: Windows x64 (primary), Linux and macOS

**Project Type**: desktop studio and command line tools

**Performance Goals**: one folder made and removed for each start of a program that runs for seconds; not measured

**Constraints**: the sent bytes and the command line stay the same; mg_core stays free of Qt; the real Claude Code is never started in a test

**Scale/Scope**: 1 new class, 3 call places, 1 rule of the factory run

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | one platform seam in one file | pass |
| II Local-first, offline | no new connection | pass |
| III Safe optional integrations | refused with a reason; no silent fallback | pass |
| IV Verified MIDI correctness | not touched | pass |
| V Proportionate verification | sixteen planted faults | pass |
| VI Honest quality | what still goes out is named in the spec | pass |
| VII Provenance and privacy | less about the person leaves the computer | pass |

Checked again after the design: unchanged.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-002 | `src/qt/private_work_folder.cpp` `PrivateWorkFolder` | Windows: created together with its access list (this user only, nothing inherited), on a disk that keeps access lists. Linux and macOS: `mkdtemp`, then owner and mode are checked; the parent must be sticky if others can write to it |
| FR-001 | `src/qt/claude_cli.cpp` `runClaudeCli` | every send, the studio's and the factory's |
| FR-001 | `src/qt/cli_studio_route.cpp` `askProgram`, `readUsage` | version, options and usage report; before, these ran in the studio's own folder |
| FR-003 | destructor; `sweep()` | removed at every ending; empty leftovers older than a day go at the next start |
| FR-004 | the three callers | `cli.private_folder` for a send; the reason inside the existing codes for the options and the report. Looking for the program (`CliStudioRoute::lookForProgram`, used by the studio, "Find Claude Code", `factory run` and the usage reader) returns the reason too; the route keeps it (`setProgram`) and shows it wherever it says that no program is there |
| FR-005 | `src/ai/factory/factory_run.cpp` `claudeCheckRefused` | the batch stops with `factory.claude_check`; also for `cli.cwd_in_repo` |
| FR-006 | `usageShareFolder()` | unchanged |
| FR-007 | none | unchanged; checked by the existing tests of the recorded command line and input |
| FR-008 | `docs/guides/privacy-security.md`, `docs/cli/README.md` | the place, who can open it, the refusal |
| FR-009 | `src/qt/private_work_folder.cpp` `claudeInstructionsIn`, called at the end of the constructor | the four names, from the place up to the root; the new folder is removed again |
| FR-010 | the same file, `posixParent` | Linux `/run/user/<number>`, macOS its own temporary folder; only if it belongs to this user and is closed to others |

The user name is not looked for in the words of the system's own places (`/tmp`, `/run/user/<number>`, `/var/folders`), `ownPlaceOfTheSystem` in the same file; the person's own folder still counts there.

For a folder that a test names (`workRoot`) the user name is not looked at, and FR-009 looks only in that folder itself, because the folders above it are the person's own.

## Project Structure

```text
include/midigenesis/qt/private_work_folder.h, src/qt/private_work_folder.cpp (new; src/qt lists its files by pattern)
src/qt/claude_cli.cpp, src/qt/cli_studio_route.cpp, src/ai/factory/factory_run.cpp, src/cli_ws/factory_host.cpp, src/gui/cli_route_settings_panel.cpp
tests/tools/fake_claude_cli.cpp, tests/qt/claude_cli_test_util.h
tests/qt/test_claude_cli_invoker.cpp, tests/qt/test_claude_cli_studio_route.cpp, tests/cli/factory/test_factory_cli_effort.cpp
tests/core_standalone/factory_run_check.cpp, tests/qt/test_claude_cli_live_guard.cpp, tests/gui/test_factory_claude_check.cpp, tests/cli/factory/test_factory_cli_route.cpp
```

**Structure Decision**: one class in `mg_qtsupport`, because all its callers are there. Nothing is stored, so there is no data model file; the only outside contract is the code `cli.private_folder`, named in the command line guide.

## Complexity Tracking

None.
