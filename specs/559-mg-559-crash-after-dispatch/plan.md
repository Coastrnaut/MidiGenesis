# Implementation Plan: MG-559 Crash after dispatch

**Branch**: `worktree-agent-a1f399a845d2cfd9a` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Reuse the MG-558 fault-injection harness (tests/fault/: child support, pipeline, oracle, parent harness) and add three
later kill points to the dispatch helper: `in-call` (the scripted transport recorded the attempt, no answer yet),
`response-before-receipt` (the chain returned a valid answer, the ledger settled it; the receipt not started) and
`receipt-in-transaction` (the SQLite statement hook blocks before the COMMIT statement of RequestJournal::recordReceipt).
A new QtTest `test_crash_after_dispatch` kills, reopens raw and through the studio, and checks: request visible as
uncertain with the possible-charge explanation and the resume overview item, transport attempts stay 1, accounted budget
unchanged (also after abandoning), no candidate or proposal, acknowledged retry sends exactly one. Sensitivity: a refund
(the open ledger attempt settled as unsent), an automatic resend and a lost record are reported.

## Technical Context

**Language/Version**: C++20, MSVC
**Primary Dependencies**: as MG-558 (mg_core journal, ledger, startup recovery, resume routing; mg_workspace_qt statement
hook; mg_qtsupport provider factory; mg_gui StudioDocument)
**Storage**: real SQLite song folder in a temporary directory
**Testing**: QtTest `test_crash_after_dispatch` (RUN_SERIAL, offscreen) + helper `fault_dispatch_child`
**Target Platform**: Windows x64
**Constraints**: offline, scripted labelled mocks, no Debug build in the worktree, mg_core unchanged unless a finding
requires a fix with a regression test
**Scale/Scope**: 3 kill points, abandon and retry paths, 3 sensitivity defects

## Constitution Check

Same as MG-558, all pass: native toolchain; offline core untouched; providers only through the factory; real file and an
independent reopen; red log first; process-kill simulation labelled, power cut owner-pending; no secrets or paths in
helper output.

## Project Structure

```text
tests/fault/fault_dispatch_child.cpp      # + in-call, response-before-receipt, receipt-in-transaction
tests/fault/test_crash_after_dispatch.cpp
tests/fault_injection.cmake               # + test_crash_after_dispatch
docs/round3/research/mg-559-crash-after-dispatch.md
```

Phase 0/1: [research.md](research.md), [data-model.md](data-model.md), [contracts/kill-points.md](contracts/kill-points.md),
[quickstart.md](quickstart.md). Post-design Constitution Check: unchanged.
