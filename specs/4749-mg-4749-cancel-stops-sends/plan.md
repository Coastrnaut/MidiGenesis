# Implementation Plan: Cancel, Pause and Save & close stop the run that is sending

**Branch**: `feat/mg-4749-cancel-stops-sends` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4749-mg-4749-cancel-stops-sends/spec.md`

## Summary

One small Qt-free class, the send gate, holds the three answers a run can get before it does something new: go, wait, stop. The composer
session service owns one gate per run. Every request passes it, and it reads the stored session status itself each time. Run controls act
on the service first (gate and signal) and store the result second. The bar follows the service, so it always shows the run that is going.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (Qt-free) for the gate; Qt 6 Widgets for the bar and the service

**Storage**: the song's SQLite file, read-only per check on the run's own thread (`StudioDocument::readStoreFactory`); no schema change

**Testing**: CTest; a core check in mg_core_tests, a window test in mg_studio_tests (offscreen), stand-in providers only

**Target Platform**: Windows x64 first; no platform code, so Linux and macOS build the same

**Project Type**: desktop app with a library core

**Performance Goals**: one status read per request, small beside a model request; a waiting run looks again every 500 ms

**Constraints**: requests and their hashes unchanged; Qt-free core; no lock held while the store is read or a request is sent

**Scale/Scope**: up to 32 requests per run

## Constitution Check

- I/II: no new platform code; the core stays Qt-free and network-free; offline stays the default. PASS
- III: provider chain order unchanged; the gate stays outermost. PASS
- V/VI: every claim is tested through the window with a stand-in; "Run cancelled." is shown only when true. PASS
- VII: nothing new is sent, logged or stored except the run start that Pause needs (an existing event). PASS
- Studio 2.0: no automatic resend, no silent provider switch; the person resumes. PASS

Re-checked after design: no violation; Complexity Tracking stays empty.

## Project Structure

### Documentation (this feature)

```text
specs/4749-mg-4749-cancel-stops-sends/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/run-send-gate.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/run_send_gate.h, src/orchestration/run_send_gate.cpp   new: the gate and the stored-status reader
include/midigenesis/ai/provider.h, src/ai/keys/budget.cpp                               a repeat after a rate limit asks first
include/midigenesis/ai/toolloop.h, src/ai/provider/toolloop.cpp                         each turn asks before it is recorded as sent
include/midigenesis/orchestration/{role_tool_session,coordinator}.h, src/orchestration/  before each role and tool turn
src/gui/composer_session.{h,cpp}                                                        owns the gate; pause, resume, stop, run session
src/gui/session_controls_bar.{h,cpp}, src/gui/studio_shell.cpp                          the bar follows and acts on the service
src/gui/ai_connection.cpp, src/gui/window_thread.h                                       the last question after the turn; asking the window from a run's thread
src/gui/document.{h,cpp}                                                                which song is shown; drafts on the run's own branch
include/midigenesis/orchestration/durable_role_loops.h, src/orchestration/               a task per role, the session for answers, no paid request without one
src/workspace/durable_tool_loop.cpp, src/ai/provider/provider.cpp                       the mark "recorded" on a request; which model may cost money
include/midigenesis/workspace/lock_rule.h, src/workspace/lock_rule.cpp                  the locks of a song, named for a person
src/orchestration/{tasks/task_dag,guided_mode,next_action,session_service}.cpp             answer tasks are no work of the plan
src/orchestration/session_controls.cpp                                                     Pause records a run that is going
src/qt/provider_factory.cpp                                                                the last question next to the connection
src/gui/ai_song_flow.{h,cpp}                                                            Cancel step sends no plan repair
tests/core_standalone/run_send_gate_check.cpp, tests/composer_controls.cmake            the gate, repeat, tool turns, coordinator
tests/gui/test_run_controls_stop_sends.cpp, tests/qt/CMakeLists.txt                     the window test
tests/gui/test_composer_session.cpp, test_mg4103_composer_keeps_each.cpp,
tests/gui/test_unsaved_answer_kept.cpp, test_composer_resume_run.cpp                    expected the old behaviour; changed on purpose
docs/guides/ai-composer.md                                                              what the buttons do
```

**Structure Decision**: the gate is in mg_core beside `cancellation` and `pause_resume`, whose stored events it reads. The GUI service
owns its lifetime.

## Complexity Tracking

No violations.
