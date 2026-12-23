# Implementation Plan: MG-2788 Resume never resends a single provider request

**Branch**: `feat/r7-g009-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

MG-370 resume already sends nothing itself; its tests prove the unknown-after-crash case through PauseControl. This id proves the
rule for every unresolved single request (unknown, response incomplete, in flight at a stop) through both person paths
(PauseControl and the MG-459 SessionControls: pause, save and close, reopen, resume), with a counting mock sender behind the
journal's only send path, and rejects a planted re-send. If the proof finds a path that sends, the fix goes in that path; no new
interface is planned.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (orchestration pause_resume, session_controls; workspace
request_journal), no Qt, no network
**Storage**: in-memory workspace store (MG-370 proved store parity) | **Testing**: CTest `backlog.r8_515.ac01` on mg_core_tests
**Target Platform**: Windows x64 (Linux/macOS CI) | **Project Type**: library
**Constraints**: no change to stored songs, MG-370 results or MG-494 tool-loop rules; mock sender only, no key
**Scale/Scope**: 1 test program, 1 registration, 1 core-step row

## Constitution Check

- Qt-free core: the check links mg_core only. PASS
- Offline default, no automatic resend, no silent fallback: the feature proves resume sends 0 requests. PASS
- Consent before the first call, credentials never read: no provider and no key are used. PASS
- Musical work never deleted: pause and resume never touch the song; the check verifies the branch head is unchanged. PASS
- Spec Kit for the MG id: this folder. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
tests/core_standalone/mg2788_resume_no_resend_check.cpp   the check (reuses session_mode_fixture.h)
tests/orchestration/CMakeLists.txt                        registers backlog.r8_515.ac01 next to core.pause_resume
tests/governance/gate_core_step/core-step-dropped-tests.tsv   sorted row (only if the core gate filter drops it)
```

Product files are changed only if the check exposes a send on resume (then the smallest fix in that path).

## Complexity Tracking

None.
