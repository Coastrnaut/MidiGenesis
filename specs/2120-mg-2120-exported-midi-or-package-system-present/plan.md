# Implementation Plan: Exported MIDI says who made it, under which licence, what it lost and what it cannot carry (MG-2120)

**Branch**: `feat/g-misc-small` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A licence text chosen at export (`studio export --licence`) is written as the SMF copyright event and the MusicXML rights,
and named in the AI mark when both are written; MIDI import keeps it. Two export notices (no timbre, polymeter) are
printed by `midi-export`, listed in the DAW import checklist and returned by `studio export`. A test reads exported files
with the independent SMF reader to confirm the AI mark, the licence and every reported overlap loss.

## Technical Context

**Language/Version**: C++20; CMake test scripts
**Primary Dependencies**: mg_core (export, midi), studio CLI (`studio export`), `midigenesis midi-export`, `mg_oracle_smf`
**Storage**: files written by the existing exporters only
**Testing**: CTest; C++ check program modes plus CMake scripts calling the CLI and the independent reader
**Target Platform**: Windows x64 (record), Linux, macOS
**Constraints**: mg_core Qt-free; without `--licence` every music file byte-identical; no DAW run, no tested-DAW claim
**Scale/Scope**: 1 option, 1 meta event, 2 notices, 1 doc paragraph

## Constitution Check

- II offline core: no network. PASS
- IV Verified MIDI correctness: the copyright event is a standard SMF meta event; files without the option are unchanged;
  an independent reader checks the result. PASS
- VI No unsupported claims: no DAW was run; the test reads the file with an independent reader and the product's import. PASS
- VII Provenance and licence: the licence is the person's text, never chosen by the product. PASS

## Project Structure

```text
include/midigenesis/export/ai_provenance.h    # licence in the mark; addLicenceToSmf; exportNotices
src/export/ai_provenance.cpp
src/export/package.cpp                        # MusicXML rights; package MIDI files with the licence
include/midigenesis/export/package.h          # BundleOptions::licence, toMusicXml licence
src/export/production_midi.cpp                # "Known limits" in the DAW import checklist
src/midi/smf.cpp                              # import: first copyright -> metadata "licence"
src/cli/main.cpp                              # midi-export notices
src/cli/studio/studio_album_export.cpp        # --licence, notices in the result
src/cli/studio/studio_core.cpp                # option parsing
docs/mgl/README.md                            # polymeter limit
tests/core_standalone/export_marks_check.cpp  # mark + licence file; planted loss comparison
tests/cli/studio/export/export_marks.cmake    # CLI + mg_oracle_smf checks
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt
```

## Complexity Tracking

None.
