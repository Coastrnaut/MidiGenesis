# Implementation Plan: A song batch makes one song at a time until it knows what one song uses

**Branch**: `feat/mg-5323-first-song-alone` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/5323-mg-5323-batch-one-song-until-use-known/spec.md`

## Summary

Before each song on a subscription the runner reads the usage under its start lock (`readUsage` in `factory_run.cpp`). Two rules are added there. First: a reading with
a five-hour figure, an unknown song use and another song under way make the job wait with MG-4573's wait for an own song. Second: when no full reading can be
had, the run pauses, also without an estimate. The estimate gets one more fact: how many songs that came in full stand behind it.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: none new; the runner is in `mg_core` and never links Qt

**Storage**: the run folder as it is; no new file, no new field in a record; one more use of the event `usage_wait_own`

**Testing**: CTest: one core test, one command test over the fake Claude Code program, one offscreen window test, one docs test

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64; no platform code

**Project Type**: desktop program with a command line; the change is in the shared library

**Performance Goals**: no extra usage report beside the one per start of MG-3769; a waiting job looks every 200 ms at most, as today

**Constraints**: no new option (FR-007); records and events of a batch whose use is known stay as they are (FR-009); no word before a send that the owner hasn't seen
(the two sentences are listed for the owner's yes)

**Scale/Scope**: about 60 lines of product code in 2 files, 3 new test files, existing tests with two songs at once and no planned use get one

## Constitution Check

| Principle | Answer |
|---|---|
| I Native toolchains | plain C++20, no platform code |
| II Offline core | no network, no Qt; only a subscription route is concerned |
| III Safe integrations | fewer sends, never more; no resend, no switch of route, key or provider; consent and the usage hold stay before it |
| V Proportionate verification | the tests of the spec's table; each names what is red on the code before |
| VI Honest claims | the page says what isn't covered: two batches on one login, the estimate is no upper limit |
| VII Privacy | the new text and event hold figures and song numbers only |

No violation. Checked again after the design: the same.

## Project Structure

### Documentation (this feature)

```text
specs/5323-mg-5323-batch-one-song-until-use-known/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/first-song-alone.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h           UsageEstimate::full, usageKnown()
src/ai/factory/factory_run.cpp             usageEstimate (counts full songs, the larger number), readUsage (the rules), gate (the end of the wait's line), worker (looks again after each ended song)
src/cli/factory_batch_cli.cpp              the plan's line with the planned use
docs/cli/README.md                         "Song factory: automatic usage readings"
tests/core_standalone/factory_first_song_alone_check.cpp   new
tests/cli/factory/test_factory_first_song_alone.cpp        new
tests/gui/test_factory_first_song_alone.cpp                new
tests/core_standalone, tests/cli/factory, tests/gui        existing tests that need two songs at once: a planned use per song
```

**Structure Decision**: the rule sits beside MG-4573's check, in the one place that every start passes (first start, rerun, after a reset wait, a booked song that waited
for the lock). Command and studio call the same runner, so neither gets code of its own.

## The change, step by step

1. `usageEstimate`: a song with the class `ok` or the state `replied` that gives a figure is counted in `full`. `usageKnown(est, arm)`: `arm.usagePointsPerSong` is set, or `full > 0`.
   While `full` is 0 the larger of the planned use and the records' figure is the estimate. A full song after which the login showed no five-hour figure is counted in `fullNoFigure`.
2. `readUsage`: a shared reading at or before the last start of the runner before (`lastSendStart`) is too old, like one from before this run's last ended song. After the full reading: `fullRead` is true when `usageFull` gave a valid reading at or after the last song's end; without a `usageFull` source when the
   reading is the source's own (not shared, not from a reply) or typed in. Still no answer and no `fullRead` (with an estimate also when it is too old): `factory.usage_unknown`.
3. `readUsage`, after the figure check and MG-4573's check: a pause of that check goes first. Else, with songs under way, and either a five-hour figure or `fullNoFigure` 0 and `!usageKnown`, or an estimate and no five-hour figure (ruling 533):
   a new song waits (`kWaitOwn`), a booked one is refused as in MG-4573 with the code `factory.usage_headroom_five_hour`, and its booking is taken back as in MG-4858.
   A waiting job looks again when the number of ended songs has changed. The number of songs going can't tell it: the job whose song ended takes the next one at once.
4. The wait's line is said when the waiting song's number is new, by `print` and `onWaiting`; `gate` clears it (`onWaiting("")`) as soon as it answers "go" or "stop",
   a quiet time begins or MG-4573's own wait takes over.
5. The guide's paragraph, the words for the owner.

## Complexity Tracking

No violation to justify.
