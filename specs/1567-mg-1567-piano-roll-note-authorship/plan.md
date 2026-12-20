# Implementation Plan: Who wrote each note in the piano roll

**Branch**: `feat/g-pianoroll` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free module (`pianoroll/authorship`) folds an oldest-first list of versions (song + author kind + optional
restored-version index) into a per-note author map: the first version gives its author to all its notes; each later
version gives its author only to notes it added or whose start, length, pitch, velocity, articulation, motif or track
changed; restore/undo/redo versions give restored notes the author they had in the target version. A Qt-free adapter
(`AuthorshipTracker`) reads the stored history of the active branch through the Song Workspace Service's read API
(history, revisionMetadata, snapshotAt; at most 1000 versions) and updates incrementally when new versions arrive. The
layered roll editor pushes the result to the roll view, which marks note labels ("AI", "?"), adds "written by ..." to
each note's accessible description, and states the active track's counts in its tooltip and description.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the view

**Primary Dependencies**: none new; reads the Song Workspace Service (no contract change, read calls only)

**Storage**: none (display state; never written)

**Testing**: CTest `backlog.cap_0200.ac01_note_authorship_shown` (Qt-free check: fold rules and a real workspace with
person and agent versions); roll view marks covered in the same check through the theme label hook (Qt-free)

**Target Platform**: all; Windows x64 record

**Project Type**: desktop application with Qt-free core

**Performance Goals**: incremental: one snapshot read per new version; full rebuild at most 1000 snapshot reads on open

**Constraints**: mg_core Qt-free; no provider contact; no change to songs or the workspace

**Scale/Scope**: notes keyed by stable id; histories up to 1000 versions read

## Constitution Check

- I (Qt-free core): fold and adapter in mg_core; only the view in Qt. Pass.
- II (offline, deterministic): stored history only; same history, same marks. Pass.
- III (modules): read API of the workspace service only. Pass.
- IV (MIDI correctness): nothing written. Pass.
- V (verification): acceptance check with planted histories. Pass.
- VI (honest claims): "unknown" when the history does not say; system/import versions never claimed as a person. Pass.
- VII (provenance, privacy): provenance shown from stored records (no transcripts, no credentials). Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/pianoroll/authorship.h, src/pianoroll/authorship.cpp   # fold, track counts, words, tracker
src/gui/pianoroll_raster.h/.cpp, src/gui/pianoroll_accessible.cpp          # marks, descriptions, tooltip
src/gui/pianoroll_edit.h/.cpp                                              # tracker per document, push on refresh
tests/core_standalone/pianoroll_authorship_check.cpp, tests/pianoroll.cmake
```

**Structure Decision**: new pianoroll module file; no workspace file changes.

## Complexity Tracking

None.
