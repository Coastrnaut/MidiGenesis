# Conflict Text Checklist: MG-4933

**Purpose**: Test whether the requirements for the text and data of a stale conflict are complete and clear
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written. It says nothing about the code. The boxes are the reviewer's.

- [x] CHK001 Are all facts named that the line has to hold? [Completeness, Spec §FR-001, §SC-001]
- [x] CHK002 Is the exact line given, and marked as waiting for the owner? [Clarity, Spec "Clarifications"]
- [x] CHK003 Is it said honestly whether a person can meet this conflict today? [Clarity, Spec "Clarifications"]
- [x] CHK004 Are one bar, bars with a hole and an unknown other part covered? [Edge Case, Spec "Edge Cases"]
- [x] CHK005 Is it defined when two ranges share a line? [Clarity, Spec §FR-003]
- [x] CHK006 Is it stated that every other line and older data stay the same? [Consistency, Spec §FR-004]
- [x] CHK007 Is it stated that the merge itself doesn't change? [Scope, Spec §FR-005]
