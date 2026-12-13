# Implementation Plan: The album loop's palette, motif and order checks are proven

**Branch**: `feat/b1000-album-checks` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The album loop test gets a good and a bad plan for the same four songs and reads the recorded check items. The record of a check takes the percentile from
the place in the order report where it is (the album's own order); until now it read a name that the report doesn't have.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the decision records of a run, unchanged in form

**Testing**: CTest `core.r6_auto_album_loop`, extended (written, not run)

**Target Platform**: all

**Project Type**: desktop application with a command line

**Performance Goals**: three more loop runs of the size the test already makes; its time limit of 300 s stays

**Constraints**: items, outcomes and the record's field names stay; records already written stay readable

**Scale/Scope**: one line of the loop, one test program

## Constitution Check

- I: core code only. Pass.
- II: same input gives the same record. Pass.
- III: the order report stays the only source of the percentile. Pass.
- IV: no note changes. Pass.
- V: the test reads the notes itself instead of trusting the checks; running it is left to the final test run. Pass.
- VI (honest results): a value that was silently empty is now there, and stays a measurement. Pass.
- VII: development songs only. Pass.

Re-checked after design: no violation.

## Project Structure

```text
src/composer/autonomous_album.cpp                       # sequence_percentile from the album's own order
tests/r6/autonomy/album/auto_album_loop_check.cpp
```

**Structure Decision**: extend the existing test program. There is no new data and no new interface, so this folder has no data model and no contract.

## Complexity Tracking

No violation.
