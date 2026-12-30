# Implementation Plan: Looking for a local model obeys Offline

**Branch**: `feat/mg-5361-local-detect-offline` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

**Input**: `specs/5361-mg-5361-local-detect-obeys-offline/spec.md`; builds on MG-589 (the look), MG-2335 and MG-4227 (live network settings).

## Summary

The options of a look get the person's live network settings, the same source that other requests have. The look reads it before it starts and
before each request; the transport reads it while a request runs. The AI settings page sets the source. The start screen's look sets none.

## Technical Context

**Language/Version**: C++20, Qt 6.
**Primary Dependencies**: none new.
**Storage**: none; the network mode is only read.
**Testing**: CTest `test_local_detect`, `test_ai_settings_page`, `test_unchosen_network_mode`, `governance.connection_sites`; stand-in servers only.
**Target Platform**: Windows x64 of record; Linux and macOS through the same code.
**Project Type**: desktop application.
**Performance Goals**: none; one more read of the settings file before each request, at most three for each port.
**Constraints**: the look stays as it was in the other modes; a key is never read for a refused look.
**Scale/Scope**: 4 source files, about 45 lines; tests about 110 lines.

## Constitution Check

| Principle | Check |
|---|---|
| I. Native toolchains | C++ only. Pass. |
| II. Local-first, Qt-free core | nothing in `mg_core` changes; fewer connections. Pass. |
| III. Safe optional integrations | the person's Offline now holds here too, and the page says so. Pass. |
| IV. MIDI correctness | not touched. Pass. |
| V. Proportionate verification | the three existing tests get cases, written first. Pass. |
| VI. Honest claims | a stopped look doesn't claim that nothing was contacted; the tooltip no longer promises too much. Pass. |
| VII. Privacy | no key is read for a refused look. The new sentences wait for the owner's yes. Pass. |

Checked again after the design below: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/5361-mg-5361-local-detect-obeys-offline/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/look-in-offline.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/local_detect.h, src/qt/local_detect.cpp   # LocalDetectOptions::liveNetwork, DetectState::Offline, the checks
src/gui/ai_settings_page.cpp                                     # sets the source
src/gui/panels.cpp                                               # the tooltip of Offline
tests/governance/connection-sites.txt                            # this place now has a live source
tests/qt/test_local_detect.cpp, tests/gui/test_ai_settings_page.cpp, tests/gui/test_unchosen_network_mode.cpp
```

**Structure Decision**: no new file and no new test registration.

## Complexity Tracking

None.
