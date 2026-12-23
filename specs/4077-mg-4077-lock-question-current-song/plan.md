# Implementation Plan: "Change anyway" over a lock acts on the song as it is now, and says the truth about what was stored

**Branch**: `feat/locks-central` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4077-mg-4077-lock-question-current-song/spec.md`

## Summary

`StudioDocument::apply` keeps the song that the question was about and compares it with the song shown after the answer. When they differ, the
change is refused and nothing is stored. The warning names unreadable region locks only when the tempo, the metre or a key differs. The tests go
through the main window over a song folder.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (document, window), mg_core (warning text)

**Storage**: none new

**Testing**: CTest: `core.tempo_key_lock_warning`, `test_tempo_key_lock_warning`, `test_refused_edit_told` (offscreen)

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: desktop application

**Performance Goals**: one copy and one comparison of the song per question; nothing for an edit without a question

**Constraints**: no Qt in mg_core; the listing for readable locks keeps its text

**Scale/Scope**: 2 source files, 3 test files

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: PASS
- II. Offline, deterministic core: no contact, no random choice. PASS
- III. Modular engines: the warning is core, the comparison is in the document. PASS
- IV. MIDI correctness: not touched. PASS
- V. Proportionate verification: classic song and song folder, four planted faults. PASS
- VI. No unsupported claims: the refusal says only what is known, that the song changed. PASS
- VII. Provenance, privacy: nothing recorded for a refused change. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4077-mg-4077-lock-question-current-song/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/answers.md
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/document.cpp                      # apply: the song asked about against the song shown
src/orchestration/lock_check.cpp          # tempoKeyLockWarning: unreadable locks only with a change of timing or key
tests/core_standalone/tempo_key_lock_warning_check.cpp
tests/gui/test_tempo_key_lock_warning.cpp
tests/gui/test_refused_edit_told.cpp      # changedKeyOverLocks (MG-3934), songChangesBehindTheQuestion
```

**Structure Decision**: existing files; no new target.

## Complexity Tracking

None.
