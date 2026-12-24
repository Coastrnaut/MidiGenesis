# Implementation Plan: The song factory stops at its usage limit before the next paid song (MG-4573)

**Branch**: `spec/t1-parts` (part F) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

Before each paid send on a subscription route, the factory's gate adds one song's estimated use (the largest settled use of this arm in this run folder) per song
that will be going to the current figure and refuses the send when that reaches the limit. The refusal pauses (five-hour) or stops (weekly), names the figure, limit,
estimate and next cell, and writes one event. Below the limit nothing changes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Qt only in the studio Run page.
**Primary Dependencies**: none new. `mg_core` (factory) stays Qt-free.
**Storage**: the run folder as today: `record.json` (budget.usage_before/after already there), `events.log` (one new event kind), `status.tsv`.
**Testing**: CTest. `cli.factory_usage_headroom` (new, mg_qt_tests over `midigenesis_ws` and the fake Claude program, like `cli.factory_auto_usage`,
tests/cli/CMakeLists.txt:2878-2890); `core.factory_usage_estimate` (new, mg_core_tests); `gui.factory_run_page_usage_headroom` (new, offscreen);
`docs.factory_usage_headroom_text` (new, CI docs).
**Target Platform**: Windows x64 (runs of record); Linux and macOS build the same code.
**Constraints**: offline tests only; never the real `claude`; no new dependency; no change of any text sent to an AI.
**Scale/Scope**: one function in factory_run.cpp's gate, one estimate reader, one arm field, one Run page text, one guide paragraph.

## Constitution Check

- Qt-free core: the estimate and gate live in `src/ai/factory` (mg_core). PASS.
- Offline default and money rules: the change only refuses sends; no new connection, no resend, no switch of route or key. PASS.
- Consent: the arm's new optional field is pinned in the plan hash, so a changed estimate needs a new consent (`consentStale`, factory_run.cpp:568). PASS.
- Records before display: the event and the record are written before the line is printed, as today. PASS.
- Spec Kit: this folder; boxes open until review. PASS.

## Design

1. `usageEstimate(run, arm)` (factory_run.cpp, beside `spendSoFar` :522): reads every settled `record.json` of the folder with this arm label; per window the largest
   `usage_after - usage_before` above 0; unsettled or negative ones left out; falls back to `arm.usagePointsPerSong` (new optional arm field `usage_points_per_song`,
   factory_spec.cpp:43 allowed keys, 0.1..100, in the plan hash).
2. In `gate()` after `checkUsage` passes (:1071): `going` = started sends not yet ended (an ended send counts no longer, settled or not; spec FR-001); if `figure + estimate * (1 + going) >= limit` for a window, set
   halt/haltCode/haltMessage per FR-003/FR-004, `appendEvent(run, now(), "usage_headroom", cell, 0, state, figures)`, return kStop. With `canWait`, the five-hour and
   weekly headroom codes go through `reachLimit` like MG-3910's codes, so the wait loop starts the next song after the reset.
3. The message text (one function, reused by status and the Run page): "<window> usage F% + about E points for one song (the largest use of one song so far) would pass the limit L%; cell N was not
   started; nothing was sent". Before an estimate exists: the figure check of today, and the status line adds "no estimate yet".
4. Run page (src/gui/factory_run_page.cpp): shows haltMessage as it shows other halts; only the test is new.
5. Public page: docs/cli/README.md, section "Song factory: automatic usage readings (MG-3769)" (:880), one paragraph with both codes and exit codes 4 and 5
   (FR-007).

## Code places (from the spec's gap)

The check today: `checkUsage` (src/ai/factory/factory_run.cpp:135-165), called in the gate at :1052-1072; the weekly stop at :159 (`kCliWeeklyStopPercent`,
include/midigenesis/ai/cli_send_guard.h:25), the five-hour pause at :161 (`Arm::pauseLimit`, default 95). The readings per song: `budget.usage_before`
(:1074-1077) and `budget.usage_after` (:1464-1484); an unsettled receipt is `budget.settled=false` (:1478-1480). The message today: :938, :162. Events are
appended to `events.log` (src/ai/factory/factory_watch.cpp:219).

## Same place, other ids

MG-4562 (store failure stops; same gate and lock), MG-4574 (argv hash in the plan; plan hash also pins the new arm field), MG-4462 (usage hold right before the
start), MG-4047 (limits a reply names), MG-3910 (wait for reset), MG-3929 (shared readings), MG-4563 (Run page cost column). Part F lands as one group on one gate.

## Project Structure

```text
src/ai/factory/factory_run.cpp     gate(), usageEstimate(), message
src/ai/factory/factory_spec.cpp    arm field usage_points_per_song
include/midigenesis/ai/factory.h   Arm::usagePointsPerSong
src/gui/factory_run_page.cpp       (text only shown; test)
tests/cli/factory/test_factory_usage_headroom.cpp   (new)
tests/core_standalone/factory_usage_estimate_check.cpp (new)
tests/gui/test_factory_run_page_usage_headroom.cpp (new)
docs/cli/README.md                 factory usage section (:880)
```

## Complexity Tracking

None: no new dependency, no new file format; one event kind and one optional arm field.
