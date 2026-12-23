# Implementation Plan: A paid answer is judged by the song's own tuning, says why it was refused, and is kept

**Branch**: `fix/mg-4131-tuned-range` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4131-mg-4131-paid-answer-range-follows-tuning/spec.md`

## Summary

One new lookup, `theory::noteRangeInSong`, gives the range for judging the notes of a track in its song: the usual range of
the program, widened by the song's tuning or by the opened synth bass. The answer check uses it in the one place where
every route comes together. `theory::instrumentForTrack` stays untouched, because building a song reads it too.

A refused answer gets a small record of its own, the event `answer.refused`: title, code, reasons in words, notes. It is
written in the step that judges the answer, so before the next send. The dialog, the revision panel and the variant row show
the words; the AI activity view lists the records.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: Qt 6 Widgets (studio only); theory and orchestration are Qt-free

**Storage**: the event list of the song workspace; a new event kind, no table and no migration

**Testing**: CTest; Qt Test offscreen for the person's way; Qt-free core checks for rule, routes and record

**Target Platform**: Windows x64 (record), Linux and macOS development

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: one more read of the event list per refresh of the AI activity view (every 5 s while visible)

**Constraints**: nothing sent outside MOCK tests, nothing resent; `instrumentForTrack`, plan building and its lint unchanged

**Scale/Scope**: 1 new source pair, about 9 changed product files, 4 test files

## Constitution Check

- I Native toolchains: unchanged. PASS
- II Local-first, deterministic core: rule and record are Qt-free; for songs without tuning the result is the same. PASS
- III Optional integrations safe: consent, budget and audit untouched; no resend, no fallback added. PASS
- IV MIDI correctness: the plans of the version check build to the same bytes (SC-006). PASS
- V Proportionate verification: person's way in the studio, core checks, planted faults. PASS
- VI Honest claims: the text says "kept" only after the store accepted the record. PASS
- VII Provenance and privacy: no model words in the record; served model and MOCK mark are kept with it. PASS

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4131-mg-4131-paid-answer-range-follows-tuning/
├── plan.md, research.md, data-model.md, quickstart.md, tasks.md, analysis.md
├── contracts/refused-answer.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/theory/low_tuning.h, src/theory/low_tuning.cpp           noteRangeInSong
include/midigenesis/orchestration/refused_answer.h, src/orchestration/refused_answer.cpp   words, record, reading (new)
src/orchestration/result_ingestion.cpp                                       range rule, twin rule, place of a doubled note
src/orchestration/contextual_actions.cpp (.h)                                keep and name; reasons of offline proposals
src/orchestration/revision_request.cpp (.h)                                  keep and name
src/orchestration/variants/variant_jobs.cpp                                  the reason in `message`
src/orchestration/ai_activity.cpp (.h), src/gui/ai_activity_view.cpp         the list of refused answers
src/gui/context_action_dialog.cpp, src/gui/variant_generation_panel.cpp      the words
src/composer/album_bible_guard.cpp                                           the song's range
tests/core_standalone/tuned_answer_check.cpp, refused_answer_check.cpp (in tests/ai_actions.cmake)      rule and routes; record
tests/gui/test_mg4131_tuned_answers.cpp                                      the person's way
```

**Structure Decision**: the new pair sits beside the ingestion, because contextual actions, revisions and the activity view
all need it and none of them owns it.

## Complexity Tracking

None.
