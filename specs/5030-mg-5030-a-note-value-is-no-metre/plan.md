# Implementation Plan: A note value is no metre (MG-5030)

**Branch**: set by the lead | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

Under reading 4 the loop over fractions asks one helper whether a fraction with the upper number 1 is a metre. If not, it goes on to the
next fraction, so a metre later in the text is found.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: none new, mg_core only
**Storage**: the brief's reading number (4), shared with MG-4310
**Testing**: `core.metre_words_read`, `core.metre_words_stored` and `cli.metre_words`, which are the tests of MG-4310
**Target Platform**: Windows x64 of record; Linux and macOS
**Constraints**: readings 1 to 3 keep every result; no regular expression

## Constitution Check

- Replay: stored requests keep their reading. Pass.
- One rule, one table for all routes. Pass.
- Every criterion has a test, the rule a planted fault. Pass.

## Project Structure

```text
src/ai/metre_words.cpp   oneBeatMetreAt: "time", "metre", "meter" or "signature" follows directly, and "feel" does not follow that
src/ai/ai.cpp            statedMeterInPrompt asks it under reading 4
tests/core_standalone/mg4310_metre_words_check.cpp, tests/cli/metre_words.cmake   the 9 sentences, two of them through the real commands
```

**Structure Decision**: no file of its own; the table stays in the folder of MG-4310.

## Results

Not built yet. Planted fault: the question to the helper is left out; `core.metre_words_read` and `cli.metre_words` must turn red.
The log is named here after the shared build.
