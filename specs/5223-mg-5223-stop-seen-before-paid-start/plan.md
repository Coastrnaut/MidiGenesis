# Implementation Plan: A factory job looks at the stop again before a paid song starts (MG-5223)

**Branch**: `feat/mg-5223-stop-seen-before-paid-start` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

Split the check before each start into the look (every stop) and the usage reading, and do the look before and after the reading. Count the songs whose
reply has come but which are not closed yet; a start waits while that count is not zero. Both parts are needed: the job that brings a stop cannot set it while
another job holds the start lock during its reading, and most stops are set only after one more reading.

## Technical Context

**Language/Version**: C++20; `mg_core` only (src/ai/factory), Qt-free.
**Primary Dependencies**: none new (`<condition_variable>` is already included).
**Storage**: unchanged. No new file, field or event kind.
**Testing**: `core.factory_run` extended (planted route); `cli.factory_stop_during_usage` new (mg_qt_tests over `midigenesis_ws` and the stand-in program, as
`cli.factory_unsaved_two_jobs`); the stand-in gets one more variable.
**Target Platform**: Windows, Linux, macOS (standard library only).
**Performance Goals**: a start with nothing to wait for costs one more look (a few file checks) after a reading.
**Constraints**: no real `claude`, no model, no network; one new line for the person (FR-010), no other changed text, code or event kind; no sleep in a test as a condition.
**Scale/Scope**: about 60 lines in one function, two fields for tests, two test files.

## Constitution Check

- Qt-free core: yes. Offline tests: yes. No resend: a song kept from starting has no attempt. Record before send: unchanged. Texts for the person: one new line and one sentence in the page, listed for the owner.
- Spec Kit artefacts through the skills; checklists ticked only from a reader's report. PASS. Checked again after the design: PASS.

## Design

1. **`look()`** gets what `gate()` checks today before the reading, in the same order: halt, taken over, STOP, PAUSE, model boundary, Offline hold, session limit,
   caps, quiet machine, consent and login folder. New as its last line: `if (anyClosing()) return kClosing;` (last, because the USD cap reads every record).
2. **`readUsage()`** gets the rest of today's `gate()`: reading, hold, limits, headroom, budget receipt. Unchanged.
3. **`gate()`** = `look()`, then `readUsage()`, then `look()` again. If the last look does not say go, `gateHold` is emptied, so a hold that was found is not
   used after a wait (FR-011). Without a subscription guard step 2 does nothing, and the two looks fall together (one call).
4. **`std::set<int> closing`** (the numbers of the songs being closed) with its own small mutex, and **`std::condition_variable closed`** beside `m`. The small mutex is
   only ever taken last and held for one step, so the order is always `m`, then this one.
   - Putting the number in is the first statement after the send returned, before anything that needs `m` (also for a song that the stored hold refused at the gate).
   - Taking it out and `closed.notify_all()` is the last statement of the song's closing, still under `m`, after every rule that can set `halt`.
   - A worker waits before its gate: `closed.wait(lock, [&] { return !anyClosing() || !halt.empty() || next >= work.size(); });`. The worker's `lock_guard` becomes a `unique_lock`.
   - `kClosing` from the second look: release the lock and begin the loop again, so it waits there.
5. **Why no deadlock**: a worker waits only at the top of its loop, when its own song is closed. The song being closed needs `m` only for short moments, and `wait`
   releases `m`. A number is taken out only under `m`, so no wake-up is lost. Between send and closing the worker has no `return`, `continue` or `break` (read at
   b520fe3526 :1369-1836: the two there belong to small lambdas); a comment at the first step says so.
6. **MG-4562's early stop stays**: it sets the halt and writes `reply_unsaved` before the reading after the song. Nothing is moved.
   **One look for both features** (join of 27 December 2026). `toldToStop()` (another runner, STOP, PAUSE) and `consentGone()` say what they found and need no lock.
   `look()` asks them under the lock, with every other stop, before and after the reading; `lastLook()` asks the same two and `stopComing` for a song that is booked while
   its program is being checked. Dropped: MG-4562's `stoppedMeanwhile` after the reading and the gate's question for `stopComing`. The second `look()` asks more than the
   first of them did, and a song that is being closed (`closing`) covers the other: `stopComing` is only ever set between a song's reply and the end of its closing.
   Neither feature covers the other: without `closing`, a song starts while a reply has come and isn't judged yet ("no-reading-weekly", "ends-during-reading" of
   `core.factory_run`); without `lastLook()`, a booked song starts after a stop ("stop-before-start", "flag-before-start-STOP" of `core.factory_run`).
7. **Wait for the reset (MG-3910)**: all workers have ended before the wait, so `closing` is empty at each new round.
8. **Test-only field** `std::function<void(const char* step, int cell)> onStep` in `RunOptions`, in the manner of `failWriteAt`: called with `"reply"` right after
   the number went in and with `"waits"` when a worker is about to wait. Empty in the product. It is the signal for the tests' barriers.
9. **Stand-in**: `FAKE_CLAUDE_USAGE_WAIT_FILE=PATH@N` (tests/tools/fake_claude_cli.cpp): the Nth start counted in `FAKE_CLAUDE_COUNT` answers `/usage` only when
   PATH exists; after 60 s it ends with an error, so a broken test ends.
   src/cli_ws/factory_host.cpp :150 hands the usage reader only a fixed list of the stand-in's variables; the new name goes into that list (`--fake-claude` only).
10. **The line after 60 s (FR-010)**: the wait is a `wait_for` of `closingLineMs` (`RunOptions`, 60000; a test sets less); when it ends without a signal, the line of the
   spec is printed under `m` through `opt.print`, with the lowest number in `closing`, once; then the job waits on.

## Tests, each with a barrier

| Test | Barrier | Without the repair |
|---|---|---|
| one case for each code in the rows "another job's reply", the same with `--wait-for-reset`, and "closing another job's song" of the spec's table "Stops" (the unsaved file for `stream.jsonl` and `reply.txt`) | the reading before song 2 returns only after `onStep("reply", 1)`; song 1's reply returns only after that reading has begun | song 2 is sent every time: the lock is held until its start |
| song 2 ends while the usage after song 1 is read (weekly) | the reading after song 1 returns when a third song was sent or `onStep("waits", ..)` came | the third song is sent every time |
| money cap: song 1 costs more than planned | as the first row | song 2 is sent every time; with the repair `factory.cap_usd` |
| the same on the route without a reading; song 1's record cannot be rewritten | `onStep("reply", 1)` first puts a folder with a file in it where song 1's record.json is, then waits for the same two signals | as above |
| STOP, PAUSE, Offline, consent removed, taken over, set by the reading itself (one job) | none needed: the reading sets it and returns | song 1 is sent every time |
| STOP set while a start waits (one good reply, two jobs) | `onStep("waits", ..)` writes the file; the reading after song 1 returns then or when a second song was sent | song 2 is sent every time |
| QUIET set by the reading | the test removes QUIET when `events.log` has `quiet_wait` or a `start` line | the `start` line comes before `quiet_wait` |
| good reply; 2 and 3 jobs | as the first row; the reading after song 1 returns when `onStep("waits", ..)` or a second send came | green before and after: 4 sends, one each |
| a usage hold at song 2's first reading, none at the second; song 1 is fine | as the first row | red without the repair (the song is refused by today's rule); with the repair it guards fault F |
| the line after the limit (`closingLineMs` 1) | the reading after song 1 returns when the line was printed | no line, so red by the limit |
| song 2 already booked when song 1 is refused | the existing MG-4562 barrier | green before and after |
| `cli.factory_stop_during_usage` | the count file shows the reading has begun; the test writes STOP, then the wait file | song 1 is sent every time |

Kinds that need a certain state (repeated error, model boundary, unsettled usage) get it from the planted route and the run folder. `failWriteAt` isn't used with two
jobs, because it counts the writes of all jobs; the folder in the place of song 1's record.json makes exactly that write fail.
A time limit in a barrier (30 s) makes the test red, never green. Each run with several jobs has a limit of its own: after 120 s the test names the case and ends itself.

## Planted faults (text only until the owner's yes to planted faults)

| Fault | Change | Red |
|---|---|---|
| A | `gate()` without the last `look()` | every reply kind, STOP, PAUSE, Offline, consent, taken over, QUIET |
| B | both looks before the reading | the same |
| C | the credit refusal neither goes into `closing` nor is taken out | the credit case only |
| D | neither the wait nor the last line in `look()` | the reply kinds, song 2 ends during the reading, the route without a reading |
| E | no `notify_all` | the first case with a wait does not end: red by the test's own limit |
| F | `gateHold` is not emptied | the case with a hold at the first reading only |
| G | the line after 60 s is left out | the case of the line |

## Code places (at b520fe3526)

src/ai/factory/factory_run.cpp: `gate()` :1157-1286 (halt line :1158, consent :1210-1226, reading :1229), worker lock :1299-1300, send :1369, `stopUnsavedNow` :1385,
reading after the song :1711, closing under `m` :1741-1838. include/midigenesis/ai/factory.h :357 (`failWriteAt`).

## Project Structure

```text
src/ai/factory/factory_run.cpp                         the two looks, the wait
include/midigenesis/ai/factory.h                       RunOptions::onStep (test only), closingLineMs
src/cli_ws/factory_host.cpp                            the stand-in's new variable is handed on
docs/cli/README.md                                     one sentence
tests/core_standalone/factory_run_check.cpp            the cases above
tests/tools/fake_claude_cli.cpp                        FAKE_CLAUDE_USAGE_WAIT_FILE
tests/cli/factory/test_factory_stop_during_usage.cpp   new
tests/cli/factory/test_factory_unsaved_two_jobs.cpp    the comment that names MG-5223
tests/cli/CMakeLists.txt                               registration
```

## Same place, other ids

MG-4573 (headroom, `going`), MG-4574, MG-4462 (`gateHold`), MG-3910, MG-4562. None of their requirements changes; MG-4562's plan names the joined look.

## Complexity Tracking

None.
