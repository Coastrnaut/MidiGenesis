# Controller curve checklist: requirements quality

**Purpose**: Check that the events in the file can be predicted and that nobody's exact events are lost
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Are first event, last event and the line between them defined? [Clarity, Spec FR-002, SC-001]
- [X] CHK002 Is the number of events bounded? [Measurability, Spec FR-003, Clarifications]
- [X] CHK003 Are the allowed controllers and values given, with the outcome for others? [Completeness, Spec Edge Cases]
- [X] CHK004 Is it clear what wins when an exact event meets a curve, and what clearing does? [Conflict, Spec FR-005, Clarifications]
- [X] CHK005 Are repeated sections, muted and locked tracks, shared channels and very short sections covered? [Edge Case, Spec FR-004, Edge Cases]
- [X] CHK006 Is the state of the controller after the section stated? [Completeness, Spec Edge Cases]
- [X] CHK007 Are notes and old plans protected, and both written forms covered? [Consistency, Spec FR-006, FR-007, SC-002]

## Review 2026-12-13

- CHK001: Met; the very short section is a stated exception
- CHK002: Met: one event per changed value, at most eight per quarter note
- CHK003: Met: 0 to 119, values 0 to 127, others refused
- CHK004: Met since the second clarify pass
- CHK005: Met since the second clarify and plan pass
- CHK006: Met: it stays
- CHK007: Met
