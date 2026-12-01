# Implementation Plan: MG-561 Crash during approval

**Branch**: `worktree-agent-a1f399a845d2cfd9a` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

`fault_approval_child` builds the guided-session song (shared `fault_session_setup.h`), stores one MG-363 candidate for
bass@s01, moves the task to waiting approval, prints the acknowledged fingerprint (plus the candidate record hash and the
content hash the approval would produce) and approves through the MG-454 approval inbox as the person. A dry run (`count`)
enumerates every statement of every write transaction of the approval with the SQLite statement hook; `kill <tx> <stmt>
<before|after>` blocks at one of them; `ack` blocks after the approval returned. `test_crash_during_approval` kills at
each point, reopens raw and through the studio, and requires exactly the old or the new whole state (head content,
versions, decisions, task statuses, inbox, locks), the new state after the ack kill, monotonic outcomes along the ordered
points, and that approving again after an old-state reopen gives exactly the new state.

## Technical Context

**Language/Version**: C++20, MSVC
**Primary Dependencies**: MG-558 harness; MG-359 session service, MG-367 guided mode, MG-363 candidates, MG-454 approval
inbox; mg_workspace_qt statement hook; mg_gui StudioDocument
**Storage**: real SQLite song folders
**Testing**: `test_crash_during_approval` (RUN_SERIAL, offscreen, TIMEOUT 1800) + `fault_approval_child`
**Constraints**: offline (no provider), no Debug build, no product change expected
**Scale/Scope**: every statement of the approval x 2 phases + 1 ack kill (the dry run decides the number)

## Constitution Check

All pass, as MG-558 (offline, real file and independent reopen, red log first, labelled process-kill simulation).

## Project Structure

```text
tests/fault/fault_approval_child.cpp       # count | kill <tx> <stmt> <before|after> | ack
tests/fault/test_crash_during_approval.cpp
tests/fault_injection.cmake                # + fault_approval_child, test_crash_during_approval
docs/round3/research/mg-561-crash-during-approval.md
```

Phase 0/1: [research.md](research.md), [data-model.md](data-model.md), [contracts/kill-points.md](contracts/kill-points.md),
[quickstart.md](quickstart.md). Post-design Constitution Check unchanged.
