# Implementation Plan: MG-4134 A brief's tempo in words, its refusals, its corrections and its note values are read right

**Branch**: `fix/brief-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The three readings stay one versioned rule: the reading value 3 of MG-3948/MG-3952 (`RequestReading::NoteValues`, the newest) also reads
spoken tempi ("one forty BPM"), tempo corrections and refusals. The earlier readings, and so every stored brief, stay as they are. The
studio's brief reader takes the command line's tempo for reading 3. The read-back shows the refusal and correction lines.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core ai (number words, prompt compiler, read-back), composer (brief) | **Storage**: the
brief mark of MG-3948 (no new field) | **Testing**: core check `prompt_words_check` (modes tempo, refusal, correction, tempo-agree,
tempo-replay, planted) and the CLI script `request_reading.cmake` (case spoken_tempo) | **Target Platform**: Windows x64 of record, Linux
and macOS | **Constraints**: Qt-free core; offline; stored requests byte-identical; read-back bytes unchanged without a note | **Scope**:
about 150 lines

## Constitution Check

- Qt-free core: mg_core only. PASS.
- Offline default: no provider call, nothing sent. PASS.
- Fixture preservation: the earlier readings and the earlier number-word reader are untouched and chosen by the stored mark. PASS.
- Interfaces: the read-back gains an optional `notes` list (absent when empty, so mg.brief_readback/1 output is unchanged for every earlier
  request); conflict lines gain two texts for new requests only. PASS.
- No MGL schema or grammar change; `theory::instrumentForTrack` unchanged. PASS.

Checked again after the design below: unchanged.

## Project Structure

```text
include/midigenesis/ai/number_words.h, src/ai/number_words.cpp   readSpokenTempoWords ("one forty" = 140)
include/midigenesis/ai/ai.h, src/ai/ai.cpp                       reading 3 in the tempo reader (spoken form, correction), refusals, the stored-brief differences
include/midigenesis/ai/brief_readback.h, src/ai/brief_readback.cpp   notes (refusal and correction lines)
include/midigenesis/composer/brief.h, src/composer/brief.cpp     tempoFromText with a reading; markNewBrief also compares the tempo
tests/core_standalone/prompt_words_check.cpp, tests/cli/request_reading.cmake   tables, replay, planted faults, the person's way
docs/cli/README.md, docs/lab/engineering/rounds/round6/contracts/adherence.md   the rules; the present key rule (AC-5)
```

Not changed on purpose: the adherence check's own brief reader, the `--tempo` option and the tempo field (they still win), the preset parts.

## Complexity Tracking

None.
