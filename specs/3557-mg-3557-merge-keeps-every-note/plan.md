# Implementation Plan: Merging versions never loses notes of a removed or renamed track

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

The merge first finds the tracks that one version removed and the other one changed. Each gets one conflict, and the note step leaves
the notes of these tracks alone. So the prepared song has the track exactly as in the current version. When the person answers, the
whole track is put in from the chosen version, with its notes, or taken out. Marks and engine records follow with the function of
MG-3552 and MG-2232, which already knows the answer.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new | **Storage**: none new, no format change

**Testing**: CTest `core.workspace_selective_merge_standalone` (extended); written and compiled, not run in this build phase

**Target Platform**: all | **Constraints**: Qt-free core; merges without such a track byte-identical | **Scale**: one pass over the
notes of the three versions, as before

## Constitution Check

I Qt-free core, same code on all platforms: pass. II offline, same input gives the same result (ordered sets, no clock): pass. III no new edge between modules: pass. IV one merge function for window, command line and assistant: pass. V tests with a counterexample for each requirement, named in the analysis before the code and written right after it, not run in this phase. VI the question names the note counts, so nothing is lost silently: pass. VII no data leaves the machine: pass.

Checked again after the design: no change.

## Project Structure

```text
include/midigenesis/workspace/selective_merge.h   # isWholeTrackConflict, placeWholeTrack
src/workspace/selective_merge.cpp                 # finds these tracks, skips their notes, puts a whole track in or out
src/workspace/merge_conflicts.cpp                 # answers; number of notes in the question
tests/core_standalone/workspace_selective_merge_check.cpp
```

The contract of MG-384 stays; its line about removed tracks is replaced by [contracts/whole-track.md](contracts/whole-track.md).
