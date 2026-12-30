# Implementation Plan: A key tuning is not used while another part plays its key

**Branch**: `feat/mg-5363-tuning-overlap` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

**Input**: `specs/5363-mg-5363-tuning-reset-wait/spec.md`; builds on MG-3916, amendment 001.

## Summary

`tuneByKey` in `src/midi/tuning_table.cpp` works out when the key's tuning is restored (`resetAt`) only after it has decided to tune by key.
The two checks for other notes on the key look until the note's end. The change works out `resetAt` first and lets both checks look until then.

## Technical Context

**Language/Version**: C++20.
**Primary Dependencies**: none new.
**Storage**: none.
**Testing**: the existing CTest `backlog.cap_0501.ac01_fix_remaining_midi_export_drop` (program `tuning_gap_kept_check`), five new cases.
**Target Platform**: Windows x64 of record; Linux and macOS through the same code.
**Project Type**: Qt-free core library.
**Performance Goals**: none; only notes without a channel are looked at, as today.
**Constraints**: same bytes when the restoring message doesn't wait; no new words in the report.
**Scale/Scope**: one function, about 10 lines moved and 2 conditions changed; about 30 lines of test.

## Constitution Check

| Principle | Check |
|---|---|
| I. Native toolchains | C++ only. Pass. |
| II. Local-first, deterministic core | in `mg_core`, no Qt, no network. Pass. |
| III. Safe optional integrations | not touched. Pass. |
| IV. Verified MIDI correctness | corrects a wrong tuning; versions 2 and 3 keep their bytes. Pass. |
| V. Proportionate verification | one existing test gets the cases that fail today, and two that guard against refusing too much. Pass. |
| VI. Honest claims | a note that isn't kept is counted. Pass. |
| VII. Provenance and privacy | not touched. Pass. |

Checked again after the design below: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/5363-mg-5363-tuning-reset-wait/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/key-tuning.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/midi/tuning_table.cpp                          # tuneByKey: resetAt first, both checks use it
tests/core_standalone/tuning_gap_kept_check.cpp    # five version 1 cases
```

**Structure Decision**: no new file, no new test registration.

## Complexity Tracking

None.
