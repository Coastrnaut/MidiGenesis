# Implementation Plan: A metre written in words is read, or the person is told (MG-4310)

**Branch**: set by the lead | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

`statedMeterInPrompt` learns a small table of words under reading 4 and names what it can't read. `localBrief` calls it instead of
its own loop, so there is one rule.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)
**Primary Dependencies**: none new; mg_core only
**Storage**: the brief's `reading` field may be 4; mg.brief/1 unchanged
**Testing**: one standalone check with three CTest entries, one CLI test
**Target Platform**: Windows x64 of record; Linux and macOS
**Constraints**: readings 1 to 3 keep every result; no regular expressions (plain word scan)
**Scale/Scope**: one table, one function, two callers

## Constitution Check

- Replay: stored requests keep their reading. Pass.
- No silent change: an unread metre is named on both routes. Pass.
- V: every criterion has a planted fault. Pass.

## Project Structure

```text
include/midigenesis/ai/ai.h     RequestReading::MetreWords = 4, kNewestRequestReading, statedMeterInPrompt(prompt, reading)
src/ai/ai.cpp                   the table (upper words, lower words, fixed names), the scan, the line for words that aren't read
src/ai/brief.cpp                localBrief: the shared reader instead of :451-458; an unresolved row "metre_map" from its line
src/composer/brief.cpp          meterFromText passes the reading; markNewBrief stores 4 only when 3 reads differently
tests/core_standalone/mg4310_metre_words_check.cpp, tests/cli/ (one generate run with "in seven")
docs/cli/README.md              the paragraph on the metre (near "waltz gives 3/4")
```

**Structure Decision**: the reader stays in ai.cpp, where the rule for fractions and note values already is.

## Other work in the same files

MG-4299 (preview, src/composer and generate), MG-4022 (`localBrief`). MG-4299 first or after: no shared lines.

## Complexity Tracking

None.
