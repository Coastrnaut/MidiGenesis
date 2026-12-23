# Implementation Plan: A composer run without tools keeps each paid proposal as it arrives (MG-4103)

**Branch**: `fix/mg-4103-composer-keeps-each` (from main) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Today the composer run (worker thread) keeps every answer in the coordinator's memory and the composer service writes
candidates and the session record only when the run ends (composer_session.cpp:758 returns early while running). The fix:

1. **An answer hook in the coordinator** (mg_core, Qt-free): after a tools-off role's answer is collected and before the
   next role runs, the coordinator calls an optional hook with the role and the proposals of that answer. A hook error
   ends the run as failed with that reason before any further request (AC-3).
2. **The composer service stores each answer on the run's thread**: each proposal of the answer becomes a candidate in
   the song folder, written through a workspace service over a store connection opened on the run's own thread (the
   factory the durable tool loops already use; SQLite connections are thread-bound). The candidate is the session score
   with the proposal applied to the run's base, named after the run and the proposal, with the same author as today.
3. **No double storing**: when the run ends, the existing save step reuses the candidate already stored for the same
   proposal (its "carried over" path keyed by proposal id, role and summary) instead of storing it again.
4. **Reopening after a crash**: the candidates are in the song folder, so the approvals list shows them; a small run
   marker written before the first request (GUI thread) and cleared at the normal end lets the reopened studio say that
   the run was interrupted and nothing was sent again. Nothing is sent on reopening.

Tools-on runs (durable loops), offline runs and approval rules are unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC 2022)
**Primary Dependencies**: mg_orchestration (Coordinator), mg_workspace (candidates, service), mg_gui (ComposerSessionService)
**Storage**: the song workspace folder (existing candidate and draft records; no schema change)
**Testing**: core check of the hook (tests/core_standalone, Qt-free) and a studio test (tests/gui, offscreen, MOCK
provider behind the real chain)
**Constraints**: mg_core stays Qt-free; no automatic resend; changes in composer_session.cpp kept in functions of their own
**Scale/Scope**: one hook (about 20 lines), one store step (about 60 lines), two tests

## Constitution Check

- Qt-free core: the hook is a std::function in the coordinator's config. Pass.
- Local-first, no silent resend: reopening sends nothing; the hook only stores. Pass.
- Studio 2.0 rule "persist every validated output before display; pause billable work on save failure": this feature
  applies it to tools-off runs (AC-3 is that rule). Pass.
- Proportionate verification: the studio test the person's way with a planted fault. Pass.

## Project Structure

```text
include/midigenesis/orchestration/coordinator.h   # CoordinatorConfig: the answer hook
src/orchestration/coordinator.cpp                  # call it after collect() for tools-off roles; error ends the run
src/gui/composer_session.cpp/.h                    # the hook: store each proposal as a candidate on the run thread;
                                                   # reuse at the end; the interrupted-run marker
tests/core_standalone/mg4103_answer_hook_check.cpp # hook order and stop-on-error
tests/gui/test_mg4103_composer_keeps_each.cpp      # AC-1..AC-3 through the composer session
```

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|------|------------|--------------------------------------|
| Store on the run thread | the run is in progress; the GUI thread's save step cannot run then | a blocking hand-off to the GUI thread deadlocks when the GUI thread waits for the run (close, waitForRun) |
