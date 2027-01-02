# Implementation Plan: The end check finds a lost song behind the pilot

**Branch**: `feat/small-s2-cost-consent` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

`blockEndCheck` already collects the starts of the event log and takes back those of MG-4858. Before a song without a folder counts as `not_run_pilot`, it is looked for in that list. The code exists (commits 3a4465eeb5 and e8fcf407ab).

## Technical Context

**Language/Version**: C++20, Qt-free core library

**Primary Dependencies**: none new

**Storage**: reads the batch folder (`events.log`, `status.tsv`, attempt folders); writes nothing

**Testing**: CTest, `backlog.cap_0047.ac01_automate_paid_block_end_check` (program part `factory_endcheck_check`)

**Target Platform**: Windows x64 (record); Linux and macOS build the same source

**Project Type**: desktop app with a command line

**Performance Goals**: none; one search in a short list for each song without a folder

**Constraints**: read only, no network; the event log is read up to 64 MB as before, a bigger one counts as no log

**Scale/Scope**: one condition and one finding

## Research (Phase 0; kept here, the feature is small)

- **Decision**: a finding of its own instead of `attempts.missing`. **Why**: a person sees that money may be involved. **Alternative**: the old name with a longer text; the report holds only codes.
- **Decision**: count the song as `uncertain`. **Why**: that is the count for songs that may have been paid. **Alternative**: a new count; every reader of the report would have to learn it.
- **Decision**: change the older test of the pilot rule. **Why**: it removed a started song and expected a pass, which was this fault. It now removes the start from the event log too, for a song that never started.

## Design (Phase 1; kept here)

The report keeps its form (`mg.factory.endcheck/1`). New value of `checks.attempts.failures[].code`: `attempts.lost_maybe_paid`, with the song's number, the number of the first start that counts, and `events.log` as the place. `tally.uncertain` counts the song, `tally.not_run_pilot` doesn't.

## Constitution Check

II: no network, no Qt in the core. V: an ordinary test, and a fault patch because it is about money. Studio 2.0: a request that may have been paid is named, nothing is sent again. Pass before and after the design; no exception needed.

## Project Structure

```text
src/ai/factory/factory_endcheck.cpp                   the look at the event log
tests/core_standalone/factory_endcheck_check.cpp      the pilot block
tests/privacy_provider.cmake                          registration (older)
docs/cli/README.md                                    the new finding (commit 2e04344bc1, reverted until the owner's yes, ruling 666)
```

## How to check

`ctest --preset agent-ninja-release -R "ac01_automate_paid_block_end_check"`; expected: green. Fault patch, not run: `MidiGenesis-tmp/closeout/plants-small/5243-counts-as-not-run.patch` must turn that test red.
