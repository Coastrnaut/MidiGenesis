# Implementation Plan: The song factory stops at its usage limit before the next paid song (MG-4573)

**Branch**: `spec/t1-parts` (part F) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

Before each paid send on a subscription route, the factory's gate adds one song's estimated five-hour use (the largest settled use of this arm in this run
folder, each song's rise divided by the run's songs going with it) per song that will be going to the current five-hour figure and refuses the send when that
reaches the arm's pause limit. The refusal pauses, names the figure, limit, estimate and next cell, and writes one event. The weekly window has no headroom check: a
song starts while the weekly figure is below 100% (ruling 327, decisions 338 and 341). Below the limit nothing changes.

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
   weekly headroom codes go through `reachLimit` like MG-3910's codes, so the wait loop starts the next song after the reset. (Amended 2026-12-25, see
   "Amendment of 2026-12-25" below: five-hour only.)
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

## Amendment of 2026-12-25 (ruling 327, research's JPEND letter E; spec Clarifications, session 2026-12-25)

1. `usageEstimate(run, arm)` gives the five-hour estimate only (`UsageEstimate::weekly` is removed; `usage_points_per_song` is five-hour points). For each settled,
   not refused record of this arm: before counts only when `usage_before.read_at <= started_at` and `started_at - read_at <= 300`; after only when
   `usage_after.read_at >= ended_at`; length `ended_at - started_at` must be > 0. Its share = rise / average songs going, where average songs going = (sum over this
   folder's records that are not refused of their overlap with it in seconds, its own included; a record with no `ended_at` is still going and overlaps to its end)
   / its own length.
2. `usageHeadroom` drops the weekly branch and the code `factory.usage_headroom_weekly`. Its verdicts: `""` (send), `factory.usage_headroom_five_hour` (pause),
   and two new ones it reports to the gate: "fits alone" (figure + estimate < limit while `going > 0`: the gate returns a wait for an own song) and "over the whole
   limit" (estimate >= limit: paused at once, also with `canWait`; the text says one song needs more than the whole limit).
3. In `gate()`: the wait for an own song is a new gate result beside kWait. The worker leaves the start lock and waits (poll every `quietPollMs`) until `going` is
   below the value seen or a halt is set, then calls the gate again, which reads the usage again. No halt, no event of its own other than one `usage_wait_own` event
   per wait (note: figures, estimate, going). `waitForReset()` keeps using `usageHeadroom` with going 0, so a whole-limit verdict there pauses too.
4. Text: "five-hour usage F% + at most E points for one song (the largest use of one song so far) would reach or pass the limit L%; cell N was not started; nothing
   was sent"; with the arm's figure "about E points for one song (the planned use of one song)"; whole limit: "one song needs more than the whole limit (at most E
   points for one song, limit L%)".
5. Tests: `core.factory_usage_estimate` gains the overlap, reading-time and whole-limit cases and drops the weekly estimate; `cli.factory_usage_headroom` turns its
   weekly 97% case into a send and adds a two-job case that waits for its own song. Planted faults: no division by the songs going; the weekly branch put back; the
   reading times not checked; the halt kept for "fits alone".
6. Same file, other ids: MG-4858 (hold codes, classify, the hold block in gate() before `canWait && figureLimit`, the last-look hold, waitForReset's stored-limit
   branch) and MG-1228 (classify, one stop branch). This amendment keeps to usageEstimate/usageHeadroom (:600-660), the headroom block in gate() and the worker's
   wait; whichever part is green first joins first (agreed with MG-4858's agent).

## Amendment of 2026-12-25, second (ruling 356 on research's recheck of 820418b014; spec Clarifications, second session)

1. A full reading: `RunOptions::usageFull(notBefore)` (include/midigenesis/ai/factory.h, beside `usage`), set by the command line's reader
   (src/cli_ws/factory_host.cpp `factoryUsageReader`). It is `usage` with one more rule in `CliStudioRoute::look()` (src/qt/cli_studio_route.cpp, beside
   amendment 001's `lastSendStartedAt_` rule and MG-4858's `pastLimit` rule, both kept): a shared reading counts as none when it has no five-hour figure or was
   read before `notBefore`, so a usage report is started. The route gets `readUsageFull(notBefore)`, a member set for the one reading. Unset (typed figures,
   the studio Run page): no full reading can be had.
2. Gate: after `checkUsage` passes and after MG-4858's hold block (so no reading starts while a refused limit holds the login), on a subscription route, when the
   reading has no five-hour figure or `read_at` is before `lastEnded` (the end of this runner's last song that really ended; a song MG-4858 puts back into
   `work` is not an end), the gate asks `usageFull(lastEnded)` once, checks it with `checkUsage` again and uses it as the song's before reading. No reading, or
   no five-hour figure in it: halt `paused` with `factory.usage_unknown` and "no five-hour usage figure could be read before cell N; this song was not sent"
   (with `--wait-for-reset` the wait of MG-3910 for that code).
3. After the send: when the reply's reading (MG-3929) has no five-hour figure and is not a refusal, the runner asks `usageFull(ended)` once and records that
   as `usage_after` (weekly: the larger of the two; the reply's refusal flags kept); without one, `usage_after` stays the reply's and the song gives no estimate.
   With no reply reading, `usageFull(ended)` replaces `usage()` when it is set.
4. `usageEstimate`: a record with no `ended_at` and a `recovery.json` with `recovered_at` counts as going until then.
5. The whole-limit check runs before `if (canWait && figureLimit)` (after MG-4858's hold block): an estimate at or above the pause limit halts at once.
6. Texts as spec FR-003/FR-004 ("about ... the largest share ...; other programs on this login may be in it", "cell N was not started; this song was not sent",
   the whole-limit and the wait sentences). The wait sentence is printed once per wait through `opt.print`.
7. Other tests: `cli.factory_auto_usage` MG-3929 AC-6 now counts one usage report per song after it (3 sends: 4 reads, not 1), `usage_after` five-hour
   reported, `usage_after_source` the reader; the reply's weekly figure still settles when no report can be read. This changes a passed feature's test under
   ruling 356, named in the commit.
