# Implementation Plan: The header's offline line counts the Claude Code route

**Branch**: `spec/t1-privacy-b` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

Give the header's inputs one more provider entry when the Claude Code route is chosen (or chosen but stopped by a network mode),
refresh the header when the route's settings change, and show the owner-approved label and tooltip (FR-004 waits for the yes).

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets in src/gui; the header text is built in Qt-free src/shell/project_header.cpp

**Primary Dependencies**: CliStudioRoute (include/midigenesis/qt/cli_studio_route.h:69 `chosen`, :147 `connected()`)

**Storage**: none

**Testing**: Qt Test offscreen (tests/gui/test_project_header.cpp) and the header unit test for the text builder

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Constraints**: no `claude` process in tests; header text for unchosen route byte-identical (SC-003)

**Scale/Scope**: 3 source files, 1 test file

## Where the change goes (read at the copy's commit)

- Text builder: `src/shell/project_header.cpp:274-288` builds the providers element from `in.providers`; add a `ProviderBadge`
  value for the Claude Code route (include/midigenesis/shell/project_header.h:39-40) with its label and, when stopped, the reason.
- Inputs: `src/gui/project_header_bar.cpp:85-107` adds the entry when the studio's Claude Code route is chosen. The route is
  reachable from the window through the studio AI connection (`findStudioAiConnection`, src/gui/ai_connection.h:261, and
  `AiConnectionWiring::cliRoute()`, src/gui/ai_connection_wiring.h:68); the stopped reason comes from the route's network check
  (ai_connection_wiring.cpp:170-175).
- Refresh: connect the settings change (`CliRouteSettingsPanel::routeChanged`, re-emitted as `AiSettingsPage::settingsChanged`,
  src/gui/ai_settings_page.cpp:165) to `ProjectHeaderBar::refresh` (src/gui/project_header_bar.cpp:75-79 holds the others), and the
  stored network mode change (`ProviderStudio::modeChanged`, src/gui/provider_studio.h:155) too (FR-002). The stopped reason maps
  `NetworkHold::Offline`, `LocalOnly` and `ModeLost` (include/midigenesis/qt/offline_watch.h:19) to the three stopped forms (FR-003).
- Shared file: MG-4598 changes the tooltip line at project_header.cpp:286 in the same function; the two changes go in one commit
  or in order, and both wait for the owner's text yes.

## Constitution Check

- II Offline core: the text builder stays Qt-free; no network. Pass.
- III No silent switch: the header shows the chosen route; no route is chosen for the person. Pass.
- VI Honest claims: the header stops saying "nothing is sent" while sends go out. Pass.
- VII Privacy: repairs a privacy signal; shown text only after the owner's yes. Pass with the owner gate.

## Project Structure

```text
src/shell/project_header.cpp, include/midigenesis/shell/project_header.h   # badge, label, tooltip
src/gui/project_header_bar.cpp                                            # input and refresh
tests/gui/test_project_header.cpp                                         # offscreen window test (FR-006)
```

**Structure Decision**: no new declarations in src/gui/mainwindow.h (group brief rule 7).

## Complexity Tracking

None.
