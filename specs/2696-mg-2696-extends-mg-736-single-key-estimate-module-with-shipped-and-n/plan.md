# Implementation Plan: Key evidence for a phrase, honest ties and the full mode contract

**Branch**: `feat/g-critique-4` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

One new core unit cuts the notes of a bar range out of a song, runs the existing key module on them and adds the mode reading, the best five keys and
the text. The key command gets `--bars` and `--sections`; the song card uses the same tie text. The key module only hands out the 24 scores it computes already.

## Technical Context

**Language/Version**: C++20, MSVC, CMake presets

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CTest `core.key_phrase`, `core.key_all_modes`, `core.key_invariance`, `core.song_card_key_tie`, `cli.studio_theory_key_phrase`

**Constraints**: values, defaults and JSON of the key module unchanged (one added field with the 24 scores); output without the new options byte-identical; `as` stays refused

**Scale/Scope**: 1 new core file pair, 2 options, 5 tests, 1 small record file

## Constitution Check

- I Native toolchains: C++20 and CMake; no Qt in the core. Pass.
- II Local, offline, deterministic core: same song and bars, same answer. Pass.
- III Modular engines: one key module; the new unit and the song card both call it. Pass.
- V Proportionate, honest verification: planted songs with known keys; an open question is answered "unresolved". Pass.
- VI No unsupported claims: no accuracy figure; E52 is not credited. Pass.
- After the design: unchanged, pass.

## Project Structure

```text
include/midigenesis/analysis/key_phrase.h, src/analysis/key_phrase.cpp   phrase and section keys, tie text, JSON
src/shell/song_content.cpp, include/midigenesis/shell/song_content.h     tied keys on the song card
src/cli/studio/studio_theory.cpp                                         --bars, --sections
tests/r6/theory/key/key_phrase_check.cpp, key_all_modes.txt              planted songs, record, invariance
tests/r6/theory/cli/theory_key_phrase_cli.cmake
docs/cli/README.md, docs/lab/engineering/rounds/round6/contracts/key-estimate.md
```

**Structure Decision**: the key module holds the only profile tables and rotation (checked by `core.r6_key_modes`), so the new unit uses its public functions.
