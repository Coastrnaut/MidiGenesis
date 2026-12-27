# Implementation Plan: A factory run whose stream cannot be stored sends nothing more (MG-4562)

**Branch**: `spec/t1-parts` (part F) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

Move the unsaved stop of MG-3930 to the moment the failure is known: right after the files are stored (factory_run.cpp:1160-1167), take the lock, set
`halt = "stopped"`, `haltCode = "factory.reply_unsaved"` (with MG-3930's priority rule) and write the event; the after-send usage read and the record follow as
today. Every other worker's `gate()` then returns kStop before its next send.

## Technical Context

**Language/Version**: C++20; `mg_core` only (src/ai/factory), Qt-free.
**Primary Dependencies**: none new.
**Storage**: run folder as today; one new event kind `reply_unsaved` in `events.log` (today the code reaches `events.log` only in the cell's `end` event, :1493).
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
2. The block at :1548-1551 stays as a no-op guard (the halt is already set).
2a. Spend codes keep their rank (spec FR-005): the spend block (:1498) today runs only while `halt` is empty or paused, so after the early stop a weekly, credit
   or login refusal of the same cell would lose its code. The block's condition therefore also accepts `haltCode == "factory.reply_unsaved"` set by this same cell
   (a local flag `ownUnsavedStop`); then only the codes `factory.weekly_limit`, `factory.credit_limit` and `factory.login` replace it, as spec FR-005 and README.md:1162-1163 say ("a
   weekly, credit or login stop keeps its own code"). Every other branch leaves `factory.reply_unsaved` in place: the pause branches (session limit,
   network, overload, rate limit, MG-3910 waits), `factory.model_limit`, `factory.claude_check` and `factory.spend_refusal`. A stop set before by another worker is never replaced. Test: T003a.
3. The after-send read (:1464-1476) runs as today for the held cell.
3a. The second look (FR-008, FR-009; 2026-12-25). A flag set before the lock says that a stop is coming, because `gate()` holds the lock while it reads the
   usage. Since the join with MG-5223 `gate()` asks `look()`, the whole list of stops, before and after the reading; it replaces `stoppedMeanwhile`, and a job waits
   while another song is being closed, so it sees that song's stop as a halt. The flag is asked only by `lastLook`.
   After the reset wait the cell goes through the whole of `gate()` again. `lastLook` asks the flag (the model of an alias arm included), another runner, STOP, PAUSE and the consent once more: in the runner
   after "go", and in the Claude Code route as the last step before the program starts (after its check of the program). A cell stopped there is not sent
   and not charged (`factory.run_stopping`).
4. Fake program: the planted usage report fixture gains a delay field (test seam in tests/ only).

## Code places (from the spec's gap)

The unsaved files are collected right after the send (src/ai/factory/factory_run.cpp:1160-1167, `stream.jsonl` at :1164). The stop today is set at
:1548-1551, under the lock, after the record is built (:1383-1389) and after the after-send usage read (:1464-1476), which runs outside the lock. Other
workers ask `gate()` (:981-1080, :1095-1100). The existing two-job test: tests/core_standalone/factory_run_check.cpp:1093-1112 (mock route, no reading).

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
