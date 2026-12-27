# Implementation Plan: Compose fallback announced (MG-4051)

**Branch**: `fix/recheck-studio-1` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The fallback reason (`FallbackReport::note`) names the failure, the number of requests and that nothing was sent again:
`planWithStructuredFallback` (src/ai/provider/structured.cpp, Claude route) and `planWithFallback` (src/ai/ai.cpp, local
route). The studio's Compose job end (src/gui/mainwindow.cpp, `startComposeJob`'s finish handler) calls one new function
of its own, `MainWindow::announcePlanFallback`, which reads the song's `planProvenance` and `planNote`; when the plan was a
provider failure it posts one notice and returns a short status suffix. Kept small and separate because another slot
works in mainwindow (MG-3940..3946).

## Technical Context

**Language/Version**: C++20; src/ai is part of the Qt-free core (text only); src/gui Qt Widgets
**Testing**: tests/gui/test_mg4051_compose_fallback_announced.cpp (mg_studio_tests, offscreen): a MainWindow, a MOCK adapter
builder at the window's ProviderFactory (the chain layers are real), Compose with Claude and with the local model; reads
NotificationHub notices and the status bar; counts adapter sends
**Constraints**: no network; MOCK labelled; existing note readers keep their substrings ("algorithmic fallback", the code)

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| Qt-free core | src/ai change is text only | PASS |
| Offline fallback always announced | this feature | PASS |
| No silent resend | the note and notice say nothing was sent again after the failure | PASS |

## Files

- src/ai/provider/structured.cpp (Claude note), src/ai/ai.cpp (local note)
- src/gui/mainwindow.cpp, src/gui/mainwindow.h (`announcePlanFallback`, one call in the finish handler)
- tests/gui/test_mg4051_compose_fallback_announced.cpp; tests/qt/CMakeLists.txt (ledger test names)
