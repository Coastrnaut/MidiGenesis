# Implementation Plan: Fallback engine announced per section (MG-1696 AC-1)

**Branch**: `feat/g-studio-window-3` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free shell helper turns the compose report's fallbacks (MG-636) into one line per track and section. The studio's
compose job (MainWindow::startComposeJob, shared by composeAsync and the two AI plan routes) collects those lines from
the report of its composeSong call; when the job completes, the window keeps them (`fallbackNotices()`), adds them to
the notice list and says in the status line how many sections fell back. The brief panel's offline Write (ProofEPanel)
appends the same lines to its result text. Music and metadata are unchanged.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets (window, panel); mg_core (helper) | **Testing**: offscreen
`mg_studio_tests test_fallback_announced announcedPerSection noFallbackNoLine` registered as
`backlog.cap_0247.ac01_fallback_engine_announced_per_section`; wording checked in
`tests/core_standalone/shell_simple_check.cpp` (existing core shell check)
**Constraints**: helper in src/shell (mg_core, no Qt); offline (built-in engines; no provider, no network)

## Constitution Check

- Qt-free core: the helper uses only gen::ComposeReport and std::string. PASS
- Offline default and no silent fallback (Principle on announced fallbacks): this feature removes a silent engine
  fallback from the studio. PASS
- Determinism and byte identity: composeSong output and metadata are untouched (FR-005); only display changes. PASS
- No new control: no capability-map row, no UX inventory change. PASS

## Project Structure

```text
include/midigenesis/shell/fallback_notice.h   # fallbackNoticeLines(const gen::ComposeReport&)
src/shell/fallback_notice.cpp
src/gui/mainwindow.h/.cpp                     # startComposeJob lines, fallbackNotices(), status line
src/gui/brief_editor.cpp                      # ProofEPanel offline Write result lines
tests/core_standalone/shell_simple_check.cpp  # wording
tests/gui/test_fallback_announced.cpp         # new offscreen test
tests/qt/CMakeLists.txt                       # registration
```

See [research.md](research.md), [data-model.md](data-model.md), [contracts/fallback-notice.md](contracts/fallback-notice.md),
[quickstart.md](quickstart.md). Post-design constitution check: PASS.
