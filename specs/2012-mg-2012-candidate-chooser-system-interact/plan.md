# Implementation Plan: Diverse candidate archive

**Branch**: `feat/g-musician-tools` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`orch::chooseDiverseArchive(service, recordHashes, options)` loads each stored candidate with `loadCandidate` (every hash
verified), opens its branch with `snapshot` and checks it is a draft whose content hash is the record's, fingerprints its
score with `analysis::invariantFingerprint` and keeps it greedily when its similarity to every kept member is below the
threshold. It reads only.

## Technical Context

**Language/Version**: C++20, Qt-free

**Primary Dependencies**: MG-363 candidate store, workspace service, MG-687 fingerprints (`compareFingerprints`)

**Storage**: none (reads only)

**Testing**: CTest `backlog.cap_0437.ac01_choose_diverse_candidate_archive` (Qt-free) on an in-memory workspace

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: library function in the Qt-free core

**Performance Goals**: 100 candidates in under a second (pairwise against kept members only)

**Constraints**: no writes; mg_core without Qt; deterministic

**Scale/Scope**: one header, one source file, one test

## Constitution Check

- **I**: PASS. **II Local-first, deterministic**: same input, same archive. PASS. **III Modular**: reuses store and
  fingerprints. PASS. **IV MIDI correctness**: reads only. PASS. **V Honest verification**: planted skipped step. PASS.
  **VI No unsupported claims**: similarity is a measure, not quality. PASS. **VII Provenance and privacy**: ids and hashes
  only. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/orchestration/candidate_archive.h, src/orchestration/candidate_archive.cpp
tests/core_standalone/candidate_archive_check.cpp, tests/candidate_comparison.cmake
```
