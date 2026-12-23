# Implementation Plan: Two running programs do not undo each other in the Claude Code settings (MG-4321)

**Branch**: `feat/mg-4321-cli-route-two-programs` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4321-mg-4321-cli-route-file-keeps-newer-values/spec.md`

## Summary

`CliStudioRoute` gets one way to change its file: hold it, read it, apply this one change, store it, let it go. A send takes the same way for its last check and its count. Before a preview, at Send and before the start the file is read anew. The usage hold
is asked a second time directly before the start.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6

**Primary Dependencies**: none new; `QLockFile` and `QSaveFile` are in use in the same source file

**Storage**: `cli-route.json`, form `mg.studio_cli_route/1`, unchanged; beside it `cli-route.lock`, which holds no data

**Testing**: CTest: tests/qt/test_claude_cli_studio_route.cpp, tests/gui/test_cli_send_preview.cpp; the stand-in for Claude Code; two routes on one file in one process, and one test with a second process for the hold

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop studio and command line over a Qt-free core

**Performance Goals**: reading and storing one file of a few kilobytes per preview, Send and start; the file is never held while Claude Code is asked or runs

**Constraints**: consent wording and sent texts unchanged; no new question; no additional start of Claude Code

**Scale/Scope**: 3 source files and 1 header, 2 test files, 1 guide page

## Constitution Check

- II, offline core: `decideSend` in the core stays as it is; only its facts are newer. PASS.
- III, safe integrations: fewer sends than today, none more; the consent is asked with the same words. PASS.
- V, honest verification: stand-ins only; two starts at the same moment are counted at the stand-in, not at the counter. PASS.
- VI, backward compatibility: the form of the file stays; an older program can go on reading it. Its limit is named in the spec. PASS.
- VII, privacy: no new data; the lock file holds the process number and the computer's name, as Qt writes them, and stays on the computer. PASS.
- Studio 2.0: durable before display: a counted call is stored before the start, as today. PASS.

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4321-mg-4321-cli-route-file-keeps-newer-values/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/settings-file.md
└── checklists/requirements.md, two-windows.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp   one way to change the file; reading anew; the second look at the hold
src/gui/cli_route_settings_panel.cpp (and its header)                    touched fields only; shows the file; names a replaced value
src/gui/cli_send_preview.cpp                                             the pause limit in the text is the one that holds now
docs/guides/ai-composer.md                                               one sentence
```

**Structure Decision**: no new module.

## Complexity Tracking

None.
