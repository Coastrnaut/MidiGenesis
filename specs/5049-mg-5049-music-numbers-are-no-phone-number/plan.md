# Implementation Plan: Numbers of the music are no phone number (MG-5049)

**Branch**: set by the lead | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

The phone part of the check (`scanContacts`) already knows the size of each digit group. It gets one more condition: small groups with
spaces only are no phone number, unless they start with "+" or "(" or are five or more pairs that start with 0,
or exactly four pairs (ruling 529).

## Technical Context

**Language/Version**: C++20 | **Dependencies**: none new, mg_core only | **Storage**: none
**Testing**: the existing `core.brief_personal`, which reads tests/fixtures/brief_personal/clean.txt and planted.txt line by line
**Target Platform**: Windows x64 of record; Linux and macOS
**Constraints**: no regular expression; the kinds, the question and the log stay as they are

## Constitution Check

- Privacy: the check gets narrower only for small groups with spaces; the person still sees the whole text before a send. Pass.
- Every criterion has a test, the new rule a planted fault. Pass.

## Project Structure

```text
src/ai/consent/brief_personal.cpp          the condition and its comment
tests/fixtures/brief_personal/clean.txt    three sentences with musical numbers
tests/fixtures/brief_personal/planted.txt  seven sentences with invented phone numbers
```

**Structure Decision**: no new file, no new test program.

## Who calls it

`ai::personal::scan` is asked before the AI brief and the paid Write (src/orchestration/sentence_song.cpp) and by the question in the
studio (src/gui/brief_editor.cpp).

## Results

Not built yet. Planted fault: the condition is left out; `core.brief_personal` must turn red. The log is named here after the shared build.
