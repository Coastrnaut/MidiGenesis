# Implementation Plan: A factory run whose stream cannot be stored sends nothing more (MG-4562)

**Branch**: `spec/t1-parts` (part F) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

Move the unsaved stop of MG-3930 to the moment the failure is known: right after the files are stored (factory_run.cpp:1160-1167), take the lock, set
`halt = "stopped"`, `haltCode = "factory.reply_unsaved"` (with MG-3930's priority rule) and write the event; the after-send usage read and the record follow as
today. Every other worker's `gate()` then returns kStop before its next send.

## Technical Context

**Language/Version**: C++20; `mg_core` only (src/ai/factory), Qt-free.
**Primary Dependencies**: none new.
**Storage**: run folder as today; the `reply_unsaved` event moves earlier.
**Testing**: `core.factory_run` extended (planted subscription route: `usesSubscriptionGuard()` true, a slow `opt.usage` for the after-send read);
`cli.factory_unsaved_two_jobs` (new, mg_qt_tests over `midigenesis_ws` and the fake Claude program, registered like `cli.factory_auto_usage`,
tests/cli/CMakeLists.txt:2878-2890).
**Constraints**: never the real `claude`; no new product option (the delay is in the fake program's planted usage report only).
**Scale/Scope**: about 15 lines moved in one function; two tests.

## Constitution Check

- Qt-free core: yes. Offline tests: yes. No resend: the held cell is never sent again (MG-3930). Records before display: the event is written before the line. PASS.

## Design

1. After `store`/stream save (:1168): `if (!unsaved.empty()) { lock; apply MG-3930's rule (:1548: halt empty, paused or model_limit -> stopped/reply_unsaved);
   appendEvent(run, now(), "reply_unsaved", cell, attempt, "stopped", file); }`.
2. The block at :1548-1551 stays as a no-op guard (the halt is already set), so the priority of a later spend stop (:1498-1505) is unchanged.
3. The after-send read (:1464-1476) runs as today for the held cell.
4. Fake program: the planted usage report fixture gains a delay field (test seam in tests/ only).

## Same place, other ids

MG-4573 (headroom check in the same gate), MG-4574 (argv hash), MG-4462 (hold right before start), MG-3930 (passed, not edited), MG-3912, MG-4563.

## Project Structure

```text
src/ai/factory/factory_run.cpp                      the early stop
tests/core_standalone/factory_run_check.cpp          extended: subscription route, slow reading, 2 jobs
tests/cli/factory/test_factory_unsaved_two_jobs.cpp  (new)
tests/fixtures/claude_cli/                           delayed usage report (test only)
tests/cli/CMakeLists.txt                             registration
```

## Complexity Tracking

None.
