# Implementation Plan: Factory page asks before rerunning an uncertain cell (MG-3914)

**Branch**: `feat/recovery-and-rerun-confirm` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`FactoryRunPage::rerunSelected` gains a question for uncertain cells only, through an injectable decider
(`setRerunAsk(std::function<bool(int cell)>)`, default a QMessageBox question with No as default). The page's `refresh`
and the ask view's two `cellStates` calls pass `runnerAlive(run, now).value_or(false)` (MG-3772's rule).

## Technical Context

C++20, Qt 6 Widgets (src/gui only), mg_ai factory runner unchanged. Tests: tests/gui/test_factory_panel.cpp (mock route,
synchronous page), offscreen. No new files in src/; no CLI, MCP or core change.

## Constitution Check

- Qt-free core: no core or ai change. PASS.
- No silent resend, consent before sends: strengthened (a possibly billed send is never repeated unasked). PASS.
- Tests on planted folders with a mock route; no live call. PASS.

## Project Structure

- src/gui/factory_run_page.h / .cpp: decider, question, liveness in refresh.
- src/gui/factory_ask_view.cpp: liveness in refreshSongs and openDelivered.
- src/gui/factory_ask_view.h: public `refreshSongList()` (re-reads the song list), so a test can refresh it.
- tests/gui/test_factory_panel.cpp: steps appended to the runPlanApproveStartRerun slot (it holds the planted run).
- tests/gui/test_factory_ask.cpp: new slot `liveCellReadsSending` for the ask view song list (US2 scenario 3).
