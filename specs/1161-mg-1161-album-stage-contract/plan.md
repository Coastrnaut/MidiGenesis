# Implementation Plan: Album stage contract

**Branch**: `feat/g-engines-3` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A small Qt-free module builds, writes and reads the `mg.album.stage/1` record. It reuses the album schema for the bible
and the album motif search for the motif result.

## Technical Context

**Language/Version**: C++20. **Dependencies**: none new. **Storage**: text only; the caller stores it.
**Testing**: CTest `album.stage_contract`. **Constraints**: mg_core without Qt, no file access, no network.

## Constitution Check

| Principle | Result |
|---|---|
| Qt-free, deterministic core | Pass |
| Compatibility | Pass: a new record; `mg.album/1` is unchanged |
| Honest claims | Pass: declared and realised facts only |
| Tests | Pass: planted bad records, each with its own reason |

No violation before or after the design.

## Project Structure

```text
include/midigenesis/composer/album_stage.h, src/composer/album_stage.cpp   the record
tests/core_standalone/album_stage_check.cpp                                the check
tests/fixtures/album_stage/lantern-hours.json                              the stored fixture record
```
