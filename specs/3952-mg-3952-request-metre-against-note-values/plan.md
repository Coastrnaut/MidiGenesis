# Implementation Plan: MG-3952 A note value in a request is not a metre

**Branch**: `feat/mg-3948-3953-prompt-words` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One metre reader in the core serves the prompt compiler and the studio's brief reader for the newest reading. The two earlier readers stay
as they are and serve stored requests. The reading argument and the brief mark of MG-3948 get the value 3.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core ai, composer | **Storage**: brief mark value 3 | **Testing**: core check
`prompt_words_check` (cases metre and metre-replay) | **Target Platform**: Windows x64 of record, Linux and macOS | **Constraints**: Qt-free
core; offline; stored requests byte-identical | **Scope**: about 120 lines

## Constitution Check

- Qt-free core: mg_core only. PASS. Offline default: no provider call changes. PASS.
- Fixture preservation: earlier readers untouched, chosen by the default reading. PASS.
- Interfaces: one new value of an optional field; the text of a plan request for a new brief carries the corrected metre, a stored one does
  not change. PASS.

Checked again after the design below: unchanged.

## Project Structure

```text
include/midigenesis/ai/ai.h, src/ai/ai.cpp                RequestReading::NoteValues, statedMeterInPrompt, the conflict note
include/midigenesis/composer/brief.h, src/composer/brief.cpp   meterFromText with a reading; toCompositionBrief, toPlanBrief, planDraftFromBrief
tests/core_standalone/prompt_words_check.cpp               metre table, 20 requests, replay, planted faults
docs/cli/README.md                                         one sentence
```

Not changed on purpose: the metre readers of the adherence check, the metre option and the metre field.

## Complexity Tracking

None.
