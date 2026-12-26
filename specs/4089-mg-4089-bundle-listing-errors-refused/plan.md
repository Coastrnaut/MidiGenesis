# Implementation Plan: An evidence bundle is never called complete when a folder could not be read

**Branch**: `feat/mg-4089-5003-5004-evidence-lists` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4089-mg-4089-bundle-listing-errors-refused/spec.md`

## Summary

One listing function answers with all entries of a folder or refuses. `bundle write` and `lineage check` use it. The bundle's refusal comes before the first byte is written.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake

**Primary Dependencies**: `mg_evidence_lib` (tools/evidence); no new library

**Storage**: files only: `bundle.zip`, `bundle-manifest.json`, `*.prov.json`

**Testing**: CTest, `tests/evidence/listing/` with a test hook, and one case with a folder whose right to list is taken away

**Target Platform**: Windows x64; Linux and macOS through the same code

**Project Type**: command-line tool

**Performance Goals**: as before; each folder is listed once

**Constraints**: a readable run gives the same bytes; no real run folder in a test

**Scale/Scope**: 2 commands, 1 new function family in files.h

## Constitution Check

| Principle | Result |
|---|---|
| Platform rules, no Qt in the core | Pass: tools/evidence only, standard C++ |
| Offline | Pass: no connection |
| Tools in C++ and CMake, no new Python | Pass |
| Evidence and records | Pass: no stored record or bundle is changed; the refusal protects them |
| Tests before acceptance | Pass: each requirement has a test and the main ones a plant |

No violation. Checked again after the design: the same.

## Design

1. `listAll(root, leaveOut)` and `listFolder(folder)` (files.h) walk with one iterator for each folder, so the folder at fault is known. A folder that can't be opened, an error in the middle and an entry
   whose kind can't be read throw `evidence.io.list` with the path below `root`. The order (a folder before its content) and the entering of links (not entered) are as with the walk before.
2. A name that is gone when it is looked at is left out. A link whose target is missing is still there, so it is refused.
3. `bundleWrite` lists before it reads or writes anything. On a refusal it adds what is lying there from an earlier run and that no bundle was written.
4. `lineageCheck` uses `listFolder`.
5. `setListFaultHook` lets a test end a listing at a given name. It does nothing in the program.

**Wording for the owner** (new; exit 3, `evidence.io.list`):

| Case | Text |
|---|---|
| a folder can't be listed | `cannot list all of the folder E-02 in run; no bundle was written; bundle.zip and bundle-manifest.json there are from an earlier run and are unchanged` |
| no earlier bundle | `cannot list all of the folder E-02 in run; no bundle was written` |
| an entry's kind can't be read | `cannot tell whether E-01/link in run is a file or a folder; no bundle was written` |
| the lineage folder | `cannot list all of the folder lineage` |

## Project Structure

### Documentation (this feature)

```text
specs/4089-mg-4089-bundle-listing-errors-refused/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/refusals.md
└── checklists/
```

### Source Code (repository root)

```text
tools/evidence/files.h, files.cpp      # listAll, listFolder, the test hook
tools/evidence/bundle.cpp              # bundleWrite
tools/evidence/lineage.cpp             # lineageCheck
tests/evidence/listing/test_listing.cpp, denied.cmake
tests/evidence/CMakeLists.txt
```

**Structure Decision**: the listing lives beside the other file helpers, because MG-5003 uses it in eleven more places.

## Complexity Tracking

No violation to justify.
