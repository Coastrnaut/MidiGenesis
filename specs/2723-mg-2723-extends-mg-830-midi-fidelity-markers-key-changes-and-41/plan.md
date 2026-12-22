# Implementation Plan: MG-2723 plan fields survive MIDI, and AI and licence marks read back

**Branch**: `feat/r7-g091-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Opt-in plan marks carry the plan fields a MIDI file cannot hold (section type, energy and tension; motifs; which notes
come from which motif) as "mg:" text events, written next to the song marks of MG-1527/MG-1532 and read back by the
one SMF import. A Qt-free reader turns the existing AI provenance mark (MG-1225) and licence (MG-2120) of a MIDI file or
MusicXML score back into fields. Nothing changes for files written without the new option.

## Technical Context

**Language/Version**: C++20 (MSVC, warnings as errors)
**Primary Dependencies**: mg_core only (core/json, midi/smf, export); no Qt, no network
**Storage**: files written by the existing export routes
**Testing**: CTest, driver `tests/core_standalone/mg2723_plan_marks_check.cpp`, tests `backlog.r8_450.ac01..ac05`
**Target Platform**: Windows x64 (Linux/macOS build the same Qt-free code)
**Project Type**: library (mg_core) plus CLI flags
**Performance Goals**: one pass over the events; no measurable cost
**Constraints**: byte identity without the option; Qt-free core; planted fixtures only
**Scale/Scope**: up to kPlausibleMaxBars sections, any number of motifs and notes

## Constitution Check

- I (platforms): Qt-free core code, builds on all three platforms. PASS
- Qt-free core: new files in src/midi and src/export (mg_core); no Qt include. PASS
- Offline default: no provider, no network. PASS
- Preserve hashes: the option is off by default; goldens unchanged (SC-003). PASS
- Spec Kit workflow: this folder. PASS

## Project Structure

```text
include/midigenesis/midi/plan_marks.h      new: addPlanMarks, isPlanMark, readPlanMarks
src/midi/plan_marks.cpp                    new
src/midi/smf.cpp                           import skips plan marks in pass 2 and calls readPlanMarks after readChordMarks
include/midigenesis/export/ai_provenance.h  ReadProvenance, readAiProvenance(SmfFile), readAiProvenanceXml(std::string)
src/export/ai_provenance.cpp               the readers
include/midigenesis/export/package.h       BundleOptions::planMarks
src/export/package.cpp                     addPlanMarks on full_composition.mid when planMarks
include/midigenesis/export/production_midi.h  ProductionOptions::planMarks
src/export/production_midi.cpp             addPlanMarks on song.mid when planMarks
src/cli/main.cpp                           --plan-marks on export and midi-export
tests/core_standalone/mg2723_plan_marks_check.cpp, tests/core/CMakeLists.txt, core-step-dropped-tests.tsv
```

**Structure Decision**: plan marks live beside song marks in midi (same text-event style, same reader place); the
provenance reader lives beside the mark writer in export.

## Complexity Tracking

None.

## Post-design Constitution Check

Re-checked after data-model.md and contracts: still PASS on every row.
