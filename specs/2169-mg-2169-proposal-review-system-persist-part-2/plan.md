# Implementation Plan: Accept a proposal made on an older version, when asked

**Branch**: `feat/b1000-studio-edit-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`studio proposals accept` gets one flag. With it, an earlier version of main is a valid `--base`, and the proposal is checked
against the newest version before the existing promotion runs. The check is one new pure function in `workspace/stale_edit`
(MG-1633), which already does the same for parts made in the Develop idea window.

## Technical Context

**Language/Version**: C++20, no Qt
**Primary Dependencies**: `contextFindings` (MG-1238), `semanticFindings` (MG-745), `stagePromotion` and `runMergeAction`
(MG-654, MG-690)
**Storage**: the existing refusal event with two more codes; no new format
**Testing**: `backlog.cap_0534.ac02_stale_proposal_merged_when_asked` (mode `merge_stale` of `r6_studio_roles_check`),
`backlog.cap_0534.ac02_stale_candidate_check` (core function)
**Target Platform**: Windows x64 of record; same code on Linux and macOS
**Project Type**: command-line tool over the Qt-free core
**Performance Goals**: one more staging per call, only with the flag
**Constraints**: without the flag the same output; existing error codes keep their meaning
**Scale/Scope**: 1 core function, 1 flag, 2 exit-code mappings

## Constitution Check

*GATE: passed before research and again after design.*

- One song workspace service: the check is pure; the commit goes through `runMergeAction` with the token of the version that was
  checked, so the service still refuses a moved or locked song.
- Human control: one explicit flag per call; the default refuses.
- Qt-free core, offline, deterministic: yes.

No violation to justify.

## Project Structure

```text
include/midigenesis/workspace/stale_edit.h, src/workspace/stale_edit.cpp   checkStaleCandidate; the clash comparison shared
src/cli/studio/studio_proposals.cpp       the flag
src/cli/studio/studio_proposal_records.h  comment: the recorded codes
src/cli/studio/studio_core.cpp            flag name, exit code 7 for the two codes
tests/workspace/stale_edit/stale_candidate_check.cpp, tests/workspace/CMakeLists.txt
tests/cli/studio/roles/roles_check.cpp, roles.cmake
tests/resources/generated/reference/cli/command-catalog.md   the generated reference
```

**Structure Decision**: `acceptIfDisjoint` takes a part with declared tracks and bars; a whole-song proposal has none, so its
range is taken from its changed notes and the three-way merge is the existing one.

## Complexity Tracking

None.
