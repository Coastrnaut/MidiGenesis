# Implementation Plan: What two versions each added stays separate when they are merged

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

The merge compares items by their number. Before it compares anything, a new first step makes the numbers fit: in copies of the common
version and the other version every item gets the number that it has, or will have, in the current song. After that the rules of MG-384
and MG-3557 work as they are, because equal numbers mean the same item. The new numbers are written into the merged song, so the next
merge can do the same first step.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new | **Storage**: one optional entry `merge.numbers` in the metadata of
the song, only after a merge that gave new numbers; older programs keep it and do not use it

**Testing**: CTest `core.workspace_selective_merge_standalone` (extended), written before the code, compiled, not run in this phase

**Target Platform**: all | **Constraints**: Qt-free core; merges without double additions byte-identical | **Scale**: one pass over the
notes of three versions more than before

## Constitution Check

I Qt-free core, same code on all platforms: pass. II offline, same input gives the same result (ordered maps, no clock): pass. III no
new edge between modules: pass. IV one merge function for window, command line and assistant: pass. V tests for each half of each
requirement, written before the code, not run in this phase: pass. VI new numbers are named in the result: pass. VII no data leaves the
machine: pass.

Checked again after the design: no change.

## Project Structure

```text
include/midigenesis/workspace/merge_numbers.h     # new: the first step and the remembered numbers
src/workspace/merge_numbers.cpp                   # new
include/midigenesis/workspace/selective_merge.h   # StagedMerge keeps the numbers; known numbers as input
src/workspace/selective_merge.cpp                 # calls the first step; stageMerge finds the known numbers
src/workspace/merge_conflicts.cpp                 # answers that bring a track keep the numbers up to date
src/workspace/candidate_promotion.cpp             # reads the numbers instead of the list of new ones
src/orchestration/selective_acceptance.cpp        # the same
tests/core_standalone/workspace_selective_merge_check.cpp
```

`src/workspace/CMakeLists.txt` or the list that names the source files gets one line for the new file.
