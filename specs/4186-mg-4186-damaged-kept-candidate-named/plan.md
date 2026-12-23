# Implementation Plan: A damaged kept candidate is named and the rest stay usable

**Branch**: `fix/studio-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: specs/4186-mg-4186-damaged-kept-candidate-named/spec.md

## Summary

CandidateFlow::reload sets aside each kept record that cannot be fetched, read, matched or restored as a damaged entry
(number, id, code, words) and goes on; a read accessor `damaged()` returns them. The Kept candidates tab adds one row per
damaged entry after the readable rows, with Apply and Discard disabled for it, and its status counts them. A new read-only
command `midigenesis_ws candidates DIR [--branch B] [--json]` prints the same two lists.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (orchestration/candidates, Qt-free), Qt 6 Widgets for the tab, mg_ws_cli for the command
**Storage**: the song's workspace store (events + content blobs); read only by this feature
**Testing**: mg_core_tests check (core), mg_studio_tests slot in the studio window (offscreen), mg_qt_tests in-process
command test
**Target Platform**: Windows x64 (Linux, macOS dev)
**Project Type**: desktop app + command line
**Performance Goals**: none new (one pass over the branch's events, as today)
**Constraints**: mg_core stays Qt-free; candidate_record.cpp, apply/undo/approvals of candidate_flow.cpp untouched
(slot 6, slot 4); no store writes on reading
**Scale/Scope**: one reading loop, one accessor, one panel, one command

## Constitution Check

- Qt-free core: the change in src/orchestration is plain C++ (PASS).
- Offline, no provider: nothing contacts anything (PASS).
- Stored songs replay unchanged; no schema change; no MGL change (PASS).
- Every feature with an MG id has a spec folder (PASS, this one).
- Tests on the person's way with planted faults (studio window, command line) (PASS, see quickstart).

## Project Structure

```text
include/midigenesis/orchestration/candidate_flow.h   DamagedCandidate, CandidateFlow::damaged()
src/orchestration/candidates/candidate_flow.cpp      reload: per-record set-aside (reading loop and the restore step only)
src/gui/candidate_flow_panel.{h,cpp}                 damaged rows, disabled buttons, status count, damagedCount()
src/cli_ws/ws_cli.cpp                                 cmdCandidates, option table, usage line
tests/core_standalone/damaged_candidate_check.cpp    core check (codes, numbers, nothing written)
tests/gui/test_damaged_candidate.cpp                  studio window slots
tests/cli/ws_provider/test_mg4186_candidates_cli.cpp  command line test
```

**Structure Decision**: existing modules only; the new command lives in ws_cli.cpp beside info and history.

## Complexity Tracking

None.
