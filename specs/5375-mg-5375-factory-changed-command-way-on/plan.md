# Implementation Plan: The factory names the true way on when the planned command line has changed

**Branch**: `feat/mg-5375` (specified on `feat/mg-5371-5375`) | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

**State**: the coordinator read the spec on 2026-12-30 and asked for four mends, which are in. Code on a branch of its own, tests first. An outside reader checks it, and it doesn't join before the owner's yes to the texts of [contracts/texts.md](contracts/texts.md).

## Summary

One function in the factory core tells which songs of a folder are unsent, uncertain or sent, from all attempts of each song and only while no other run can start in the folder. One text is made from it. The end of the paused run and the refusal of a folder with other command
lines use this text; the song's next step points to it. The count of the limit takes an attempt that surely never started as 0, in the way that already exists for a song that ended its waiting without a start.

## Technical Context

**Language/Version**: C++20; the core without Qt

**Primary Dependencies**: the factory core (`mg::factory`), the command-line route in `src/qt`

**Storage**: the run folder as today; no new file and no new field in `run.json`; the existing field `sent` (false) of an attempt's record also marks an attempt that surely never started

**Testing**: the stand-in program and the mock; no real send

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: command lines and studio

**Performance Goals**: none; the records are read once for a message

**Constraints**: the check sum rule, the approvals, the codes and the exit codes stay; no path to a start is added

**Scale/Scope**: five source files, one guide section and one test program

## Constitution Check

- Local first, no silent sending, nothing sent twice: no start is added, and an uncertain song is never listed as unsent; all attempts count, and the list is made under the run's lock. Pass.
- Approval by the person: a new folder needs its own approval. Pass.
- Qt stays out of the core: pass.
- Proportionate, honest verification: the advice itself is followed in a test, and the starts of the stand-in program are counted. Pass.
- After the design: the same.

## Project Structure

```text
include/midigenesis/ai/ (header of the factory run)   the list of unsent and uncertain songs; the text
src/ai/factory/factory_guards.cpp                     the groups, from all attempts and the start log
src/ai/factory/factory_watch.cpp                      the list under the run's lock; the text
src/ai/factory/factory_run.cpp                        end of the paused run; next step; planRun; the count
src/qt/factory_cli_route.cpp                          the message of the refusal at the start
src/cli/factory_batch_cli.cpp                         the line about what the check sum covers (plan, consent)
docs/cli/README.md                                    the same, and the way on
tests/                                                a core test and a script with the stand-in program
```

## The list under the lock

- The run that pauses makes the list itself, at its end, when its own songs have ended and while it still holds `runner.lock`. It checks before and after that the lock is still its own.
- `run`, `rerun` and `plan` in a folder with other command lines hold no lock yet. They take the claim (`runner.lock.claim`) that every run needs before it can write `runner.lock`, look whether a live or unreadable `runner.lock` is there, make the list and give the
  claim back. Nothing stays in the folder. They don't take `runner.lock` itself: that would write `runner.epoch`, and a folder that was never run would look like one whose start log is lost.
- After an unknown or live holder, or when the claim can't be had, there is no list.

## Order

Tests first: the groups over all attempts, the incomplete records, the folder in use, the texts, the followed advice, the folder of an older version, the count per attempt. Then the list and the text, then the three places that use them, then the count, then the guide.

## Complexity Tracking

None.
