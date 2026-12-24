# Implementation Plan: "Run offline" really runs

**Branch**: `spec/t1-privacy-b` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

Connect the offline fallback panel's `offlineChosen` signal in the studio shell to a runner that calls `launchAssignedTask` for the
offer's session and task key with the offline profile and native offline work, off the window thread, then refreshes the panel and
the candidate list.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (studio only)

**Primary Dependencies**: `OfflineFallbackPanel` (src/gui/offline_fallback_panel.cpp:150-190, signal :189, header :49);
`OfflineFallback::chooseOffline` and `OfflineFallbackOffer` (src/orchestration/offline_fallback.cpp:156-186; offer carries `task` and
`session`); `launchAssignedTask`, `LaunchRequest`, `LaunchWork` (include/midigenesis/orchestration/task_launch.h:35-57; the offline
profile passes a null provider, task_launch.cpp:79-80); the studio shell's panel setup (src/gui/studio_shell.cpp:1500-1522)

**Storage**: unchanged; the launch step already stores the candidate and moves the task state

**Testing**: offscreen QtTest of the studio shell (QT_QPA_PLATFORM=offscreen), with a child process for the kill-and-restart case

**Constraints**: offline sends nothing; a task never runs by itself on reopen; mg_core unchanged (no Qt in core)

**Scale/Scope**: about 3 hours

## Design (read at the copy's commit)

- `offlineChosen(key)` today carries the offer key. The runner needs the task and session: either the panel emits the chosen offer's
  task and session with it, or the runner reads them from `offlineFallbackOffers` before the choice resolves. Plan: the panel keeps
  the chosen offer and emits a second signal `offlineTaskChosen(session, taskKey)` only when the offer had a task; `offlineChosen`
  keeps its meaning.
- The studio shell connects it to a runner (one function in src/gui, beside `openOfflineHandoff`) that builds `LaunchRequest`
  {session, key, approval = none, consentConfirmed = false (not used for offline)}, a resolver that returns null, and `LaunchWork` that
  runs the role's native engine on the base snapshot; it runs on the studio's worker pattern and posts the result through
  `statusPosted`.
- Restart safety comes from the launch step's own refusals (done, in progress) and from not running anything on open.
- The interrupted case: a task left "in progress" by a kill. The plan checks at T001 what reopen does with it today (the session
  recovery marks interrupted tasks); if it stays "in progress" forever, the runner's refusal would block FR-004, and the fix is that
  recovery moves an interrupted offline task back to queued (no provider was involved, so nothing is uncertain).

## Constitution Check

- Offline default, no silent fallback: the person chose offline; nothing is sent. Pass.
- User approval and draft rules: the result is a candidate for review, not applied. Pass.
- UI text: no new text without the owner (spec FR-006). Pass.

## Project Structure

```text
src/gui/offline_fallback_panel.h/.cpp        # signal with session and task
src/gui/studio_shell.cpp                     # connect to the runner
src/gui/offline_task_runner.h/.cpp (new)     # builds the launch request and work
src/orchestration/<session recovery>         # only if T001 shows interrupted tasks stay in progress
tests/studio/test_offline_choice_runs.cpp    # FR-007
```

## Complexity Tracking

| Risk | Why | Mitigation |
|---|---|---|
| Recovery change | interrupted tasks may stay in progress | T001 checks first; if a recovery change is needed and passes 3 h, it splits to its own id |
