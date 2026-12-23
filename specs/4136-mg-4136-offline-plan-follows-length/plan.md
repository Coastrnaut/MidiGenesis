# Implementation Plan: MG-4136 The offline way from a brief to a plan follows a length given in the text

**Branch**: `fix/brief-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new reader of the brief, `lengthFromText` (the first length in seconds, minutes or bars, with the phrase), is used only with the
newest request reading. `toPlanBrief` turns seconds and minutes into the plan's target length; `planDraftFromBrief` scales the
default sections to a length in bars and records it for the report. The plan report's translation gains a "length" row in bars for
such a plan (the seconds row exists). `markNewBrief` marks a new brief whose text states a length; `readingNote` names the length for
a stored brief without a reading field.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: composer (brief), orchestration (plan editing defaults, plan report), the prompt
compiler's durations | **Testing**: core check `plan_length_check` (modes stated, default, replay, planted) and the person's-way
script `plan_length.cmake` (`midigenesis_ws studio song create --brief FILE --until plan --json`, the plan's translation rows) |
**Constraints**: Qt-free core; stored briefs give today's draft byte for byte; no MGL change | **Scope**: about 80 lines

## Constitution Check

- Qt-free core: composer and orchestration only. PASS.
- Offline default: the offline planner only; nothing sent. PASS.
- Fixture preservation: stored briefs read with the earlier reading; no hash or MGL change. PASS.
- Interfaces: the plan translation's new "length" row (in bars) is additive; a brief's reading mark 3 now also covers the length.
  PASS.

Checked again after the design below: unchanged.

## Project Structure

```text
include/midigenesis/composer/brief.h, src/composer/brief.cpp   lengthFromText, toPlanBrief, planDraftFromBrief, markNewBrief, readingNote
include/midigenesis/orchestration/plan_editing.h                PlanDefaults.statedBars (not stored, not compared)
src/orchestration/plan_report.cpp                               the "length" row in bars
src/cli/studio/studio_song.cpp                                  sections given on the command line clear statedBars
tests/core_standalone/plan_length_check.cpp, tests/cli/plan_length.cmake
```

## Complexity Tracking

None.
