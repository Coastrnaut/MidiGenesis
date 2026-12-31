# Implementation Plan: The offline composer no longer cuts the first note of a section to a few ticks

**Branch**: `feat/mg-5403-5404-early-note` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

**Input**: `specs/5403-mg-5403-composer-early-first-note/spec.md`, measurements in [research.md](research.md)

## Summary

One small header in the core holds the rule "early first note" and the number 20. The composer's `windowPatch` uses it where two
sections meet: the note goes to the first part of the next section and keeps its length. The check of a part gets the same reach at the
start of a section only, and the part's footprint counts the note in the bar it belongs to. Nothing else that decides by the start tick changes.

## Technical Context

**Language/Version**: C++20 (MSVC; GCC and Clang in CI)

**Primary Dependencies**: `mg_core` only (no Qt, no network)

**Storage**: no format changes; no stored song is read differently

**Testing**: CTest, core programs `core.early_note` (new), `core.full_song_standalone`, `core.engine_that_played.*`

**Target Platform**: Windows x64 (record), Linux and macOS (CI)

**Project Type**: core library and the command line tools on it

**Performance Goals**: `windowPatch` stays one pass over a track plus one pass over the few notes near the line

**Constraints**: request texts to a provider stay byte-identical; other callers of the part check stay as they are

**Scale/Scope**: 1 new header, 5 changed files, 1 new test program, golden values in 5 test files

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ only, header in the core, no Qt | pass |
| II Local-first, deterministic core | a pure function of ticks; same request, same song | pass |
| III Safe optional integrations | no send, no new request text, no resend (FR-010, FR-012) | pass |
| IV Verified MIDI correctness | a note is written once and whole; checks refuse everything else as before | pass |
| V Proportionate verification | one planted fault for each acceptance line, not run before the owner's yes | pass |
| VI Honest quality | the sound changes; the owner is asked first; changed golden values are listed | pass |
| VII Provenance and privacy | nothing new is stored | pass |

Checked again after the design: unchanged.

## Design

| FR | Place | Change |
|---|---|---|
| FR-007, FR-008 | `include/midigenesis/core/early_note.h` (new) | `kMaxEarlyTicks = 20`; `startsEarlyFor(start, end, line, reach)` |
| FR-008 | `include/midigenesis/generators/generators.h` | `HumanizeOptions::maxOffsetTicks` takes its default from `kMaxEarlyTicks` |
| FR-008 | `include/midigenesis/analysis/seam_onset_window.h` | `kOnsetWindowDefault` takes its value from `kMaxEarlyTicks` |
| FR-001..FR-004 | `src/orchestration/full_song_workflow.cpp`, `windowPatch` | the last part of a section leaves the early first notes of the next section; the first part of a section takes its own |
| FR-005 | `include/midigenesis/orchestration/result_ingestion.h` | `IngestScope::earlyTicks = 0`: how early the first note may start |
| FR-005, FR-006 | `src/orchestration/result_ingestion.cpp` | the span check accepts such a note; its footprint counts it in the first bar of the scope |
| FR-005 | `full_song_workflow.cpp`, `windowScope` | `earlyTicks = kMaxEarlyTicks` for the first part of a section after the first |
| FR-011 | `full_song_workflow.cpp`, report | an early first note is counted with the section it belongs to |

**Same start and pitch.** Notes on one start and pitch are judged together by the longest of them. If the longest is an early first
note, the part of section B writes it and the part of section A writes none of them. Otherwise two parts would write the same place and
the second would be refused (`ingest.duplicate_note`).

**No next section.** At the end of the song, or when the next section does not start on the line, the note stays with its section.

**Locks.** The span check still reports a locked section by the bars a note really touches, so an early first note cannot be written
into a locked section before it. The composer refuses a song with locks anyway (MG-3700).

**What stays.** `IngestScope` has no reach unless the composer sets it, so tasks, role edits and AI answers outside the composer are
checked as before. The paid prompts name bars and exact ticks of the part and do not change.

## Project Structure

```text
include/midigenesis/core/early_note.h                       new
include/midigenesis/generators/generators.h                 default value
include/midigenesis/analysis/seam_onset_window.h            default value
include/midigenesis/orchestration/result_ingestion.h        IngestScope::earlyTicks
include/midigenesis/orchestration/full_song_workflow.h      comments of windowPatch and windowScope
src/orchestration/result_ingestion.cpp                      span check, footprint
src/orchestration/full_song_workflow.cpp                    windowPatch, windowScope, report
tests/core_standalone/early_note_check.cpp                  new; registered in tests/workspace/CMakeLists.txt
```

Golden values (after the first run of the new program, see [research.md](research.md) R3): `engine_that_played_check.cpp`,
`compose_route_check.cpp`, `tests/journeys/r6/goldens/cli.txt` and `mcp.txt`, `tests/fixtures/mg1127/defaults-identity.json` with
`tests/fixtures/pins-manifest.json`.

## Complexity Tracking

None.
