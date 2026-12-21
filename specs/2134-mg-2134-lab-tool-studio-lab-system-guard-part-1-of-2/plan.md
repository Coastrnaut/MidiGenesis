# Implementation Plan: The frozen checks Q1-Q8 score a planted song file

**Branch**: `feat/g-lab-3` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

One new program among the independent oracles scores a song folder. It holds two implementations of Q3 to Q8 and plants its own
songs, each with verdicts worked out by hand. The frozen text stands beside it with a recorded hash.

## Technical Context

**Language/Version**: C++20, standard library only
**Primary Dependencies**: the MG-1037 MIDI reader and SHA-256 of `tests/oracles/fileformat/` (oracle code, not product code)
**Storage**: planted song folders in the build tree
**Testing**: `backlog.cap_0511.ac01_q1_q8_planted_songs`, `backlog.cap_0511.ac01_q1_q8_frozen_text`; unchanged:
`governance.oracle_independence`
**Target Platform**: Windows, Linux, macOS; the Qt-free core build registers it too
**Project Type**: test oracle
**Performance Goals**: all planted songs in under 1 minute
**Constraints**: offline; no product link or include; nothing added to the frozen rules
**Scale/Scope**: about 90 planted songs

## Constitution Check

*GATE: passed before research and again after design.*

- C++ and CMake only, no Qt, no Python. No provider call. No recorded output of the product changes.
- The rules are copied, not reworded; readings of open points are listed as readings. No violation to justify.

## Project Structure

```text
tests/oracles/q1q8/frozen-rules.md  the frozen text
tests/oracles/q1q8/PROTOCOL.md      sources, song folder, readings, limits
tests/oracles/q1q8/q18.h, score.h   data types
tests/oracles/q1q8/main.cpp         program, song table, Q1 and Q2, comparison
tests/oracles/q1q8/first.cpp        Q3-Q8 on the MG-1037 reader
tests/oracles/q1q8/second.cpp       Q3-Q8 with a reader and pairing of its own
tests/oracles/q1q8/planted.cpp      planted songs with their verdicts
tests/oracles/CMakeLists.txt        target and two CTest entries
```

**Structure Decision**: an oracle folder, because the frozen text names the MG-1037 oracle as the parser and no product code may
take part.

## Complexity Tracking

None.
