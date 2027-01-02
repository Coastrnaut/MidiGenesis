# Implementation Plan: Undo, redo and reject say which notes changed (MG-5376)

**Branch**: `feat/night-group-2-ways` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

## Summary

Two commands call the comparison of MG-3494 and put it into their answer as `note_difference`. For a rejection the library gets a
second form of `rejectDifference` that takes two stored versions.

## Technical Context

C++20, no new dependency. Reads stored versions only. Tests: CTest, in memory and through the released `midigenesis_ws`.

## Constitution Check

- Qt-free core: the comparison stays in src/orchestration; the commands are in src/cli/studio. Pass.
- Offline: nothing is sent. Pass.
- The person's song: nothing is written beyond the decision that `proposals reject` stores today. Pass.

Checked again after the design (research.md, data-model.md, contracts): Pass, no violation.

## Decisions

- The field stands beside the other facts and appears only where it has a meaning (AC-4), as `restore_target` and `draft` do.
- An unreadable version gives an error inside the field: the rejection is the person's decision and must not depend on it.
- The proposal's base comes from its stored record (`ProposalRecord::baseRevision`), never from main's head.

## Project Structure

- include/midigenesis/orchestration/restore_difference.h, src/orchestration/restore_difference.cpp: second form, JSON
- src/cli/studio/studio_branch.cpp, src/cli/studio/studio_proposals.cpp: the field and the catalogue text
- tests/cli/studio/reports/note_difference_check.cpp; the user path in tests/cli/studio/reports/locked_song_user_path.cpp
- docs/cli/README.md; the command catalogue is a generated list (renewed once, last)
