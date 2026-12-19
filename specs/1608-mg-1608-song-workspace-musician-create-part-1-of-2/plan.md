# Implementation Plan: Apply exactly what was previewed

**Branch**: `feat/w1-g006-workspace` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free rule `applyPreviewExact` writes a stored strategy preview into a song through the existing pipeline apply
(which uses the stored result, never a second run) and refuses with `preview.differs` when any previewed note would be
dropped or shortened. A small workspace holder keeps one preview with the revision token and branch it was made against:
apply stores one version by the person through the document bridge (stale and branch guards of the service), dismiss
clears the holder and writes nothing. The studio Generators panel calls the same rule.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new (mg_core generators and workspace modules)

**Storage**: song workspace versions through the existing document bridge; nothing new is stored

**Testing**: CTest `backlog.cap_0223.ac01_apply_equals_preview` (mg_core_tests, Qt-free, in-memory workspace)

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: none beyond the existing apply

**Constraints**: Qt-free core; offline; refusals store nothing; previews and the A/B comparison unchanged

**Scale/Scope**: one header and source in generators, one in workspace, one line in the studio panel, one test

## Constitution Check

- I (native toolchains, Qt-free core): new code is in mg_core without Qt. Pass.
- II (offline, deterministic): no network; the stored preview is written, nothing is regenerated. Pass.
- III, IV (modules, MIDI correctness): the existing pipeline apply is reused; notes are compared field by field. Pass.
- V (proportionate verification): one named test with planted refusal cases. Pass.
- VI (honest results): refusals name how many notes would differ. Pass.
- VII (privacy, provenance): nothing sent or collected; the version records the person. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/generators/preview_apply.h, src/generators/preview_apply.cpp   # applyPreviewExact
include/midigenesis/workspace/preview_slot.h, src/workspace/preview_slot.cpp       # hold / apply / dismiss
src/gui/generator_browser.cpp                                                      # applyNow uses applyPreviewExact
tests/core_standalone/preview_apply_check.cpp, tests/workspace_alternatives.cmake # the AC test
```

## Complexity Tracking

No violation.
