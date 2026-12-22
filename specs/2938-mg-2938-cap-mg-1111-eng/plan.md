# Implementation Plan: Draft album review by album identity (MG-2938)

**Branch**: `feat/r7-g145-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2938-mg-2938-cap-mg-1111-eng/spec.md`

## Summary

A contract test over the existing album commands proves that a draft album is reviewed by its token: two offline
`studio auto album` runs on one project give drafts T1 and T2; `album duplicates --album T` and `album check
--album-revision T` show that draft's ordered tracks, draft branches, song versions and pairs; main is never changed;
planted mismatches are rejected. No product change unless a check fails against MG-1111's contract.

## Technical Context

**Language/Version**: CMake script mode (3.25+)

**Primary Dependencies**: `midigenesis_ws` (`studio auto album`, `studio album duplicates|check`, `info`), the clean-4 album brief

**Storage**: a temporary project folder in WORK

**Testing**: CTest `cli.album_draft_review`

**Target Platform**: Windows x64 (record), Linux, macOS CI

**Project Type**: CLI contract test

**Performance Goals**: under 15 minutes (TIMEOUT 900; two offline album runs of 2 iterations)

**Constraints**: provider offline, 0 USD, no promotion, no product change

**Scale/Scope**: 2 drafts x 4 tracks

## Constitution Check

- II Offline: offline provider only. PASS
- V Proportionate verification: one test, two planted faults. PASS
- Studio 2.0 human control: drafts stay on draft branches; no promotion is run. PASS

Post-design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2938-mg-2938-cap-mg-1111-eng/ spec.md plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
```

### Source Code (repository root)

```text
tests/cli/studio/auto_album/album_draft_review.cmake   # new contract test
tests/cli/CMakeLists.txt                               # registration beside cli.auto_album_persisted_handoff
```

**Structure Decision**: beside the MG-2832 handoff test that uses the same runs.

## Complexity Tracking

None.
