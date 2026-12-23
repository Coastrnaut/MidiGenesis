# Implementation Plan: An unchosen network mode is said, never assumed (MG-4110)

**Branch**: `fix/mg-4110-unchosen-mode` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The Models panel remembers whether a network mode is stored. While none is, it shows a note beside the mode list, saves only
the host and LAN server lists when those change, and the Claude Code route tells its send preview that no mode was chosen,
which the preview says in one line. Picking any entry (already stored since MG-4104 through `activated`) stores the mode and
hides both notes.

## Technical Context

**Language/Version**: C++20, MSVC, Qt 6 Widgets (src/gui, src/qt); no mg_core change
**Primary Dependencies**: QSettings (the window's settings file), the existing CliStudioRoute and CliSendPreviewDialog
**Storage**: the window settings file (`network/mode`, `network/allowlist`, `network/localProfiles`); no new key
**Testing**: Qt Test, offscreen, one new file tests/gui/test_unchosen_network_mode.cpp in mg_studio_tests
**Target Platform**: Windows x64 (Linux and macOS builds unchanged)
**Project Type**: desktop application
**Performance Goals**: none (one settings read per send, as MG-4104 already does)
**Constraints**: no network, no Claude Code program started in tests; old route kept until the person chooses
**Scale/Scope**: about 60 lines of product code in 5 files

## Constitution Check

- Offline default and no silent switch: unchanged gates; the change only says what MG-4104's old-route rule already does. PASS
- Qt-free core: no mg_core file touched. PASS
- Spec Kit for MG ids: this folder. PASS
- Tests use mocks only (planted fake program, never started). PASS

Post-design re-check: same result; no new provider, key or outbound path.

## Project Structure

### Documentation (this feature)

```text
specs/4110-mg-4110-unchosen-network-mode/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/notes.md
├── checklists/
└── tasks.md
```

### Source Code

```text
include/midigenesis/qt/netpolicy.h      networkModeStored(QSettings&)
src/qt/netpolicy.cpp                    networkModeStored; saveNetworkLists (lists only)
include/midigenesis/qt/cli_studio_route.h  CliSendPreview::networkModeChosen; setModeChosenCheck
src/qt/cli_studio_route.cpp             prepare() fills networkModeChosen
src/gui/panels.h, panels.cpp            modeStored_, the note label, persistNetwork lists-only while unchosen
src/gui/ai_connection_wiring.cpp        sets the route's mode-chosen check (same file read as the MG-4104 offline check)
src/gui/cli_send_preview.cpp            the preview line
tests/gui/test_unchosen_network_mode.cpp
```

GUI files (panels.*, ai_connection_wiring.cpp, cli_send_preview.cpp) are slot 8's area; reported as splits.

## Planted faults (FR-006)

- `MG_PLANT_4110_NO_NOTE`: the panel note and the preview line are never shown (AC-1, AC-6).
- `MG_PLANT_4110_PICK_NOT_STORED`: the `activated` connection does nothing (AC-2).
- `MG_PLANT_4110_SAVE_ALL`: persistNetwork saves the whole settings as today (AC-5).

## Complexity Tracking

None.

## Results

Run 2026-12-22 19:02-19:15 EST in slot-2b, merged with MG-4105/4106 (one configure, targets mg_core_tests, mg_studio_tests,
mg_qt_tests). test_unchosen_network_mode: 4 cases passed; with the MG-4104, MG-4071 and area tests, 29 of 29 passed at 9d405353d1.
Planted faults (scratchpad planted-faults-4110.patch, applied, rebuilt, run, reverted, rebuilt clean):
- MG_PLANT_4110_NO_NOTE: notesWhileUnchosen and listEditsStoreNoMode fail. Caught.
- MG_PLANT_4110_PICK_NOT_STORED: pickStoresOffline fails (nothing stored). Caught.
- MG_PLANT_4110_SAVE_ALL: listEditsStoreNoMode fails (the shown Offline stored). Caught.
The new test needed the fake claude definitions in tests/qt/CMakeLists.txt (c4fecd0c66); the product guards for it run in batch Q.
