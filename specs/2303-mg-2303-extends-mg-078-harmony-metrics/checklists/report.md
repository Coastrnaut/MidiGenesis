# Harmony Report Requirements Checklist: MG-2303

**Purpose**: Unit tests for the requirements of the played-harmony report and chord-fit groups
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Completeness

- [x] CHK001 - Are all report fields (bars, changes, transitions, agreement) specified with their shapes? [Completeness, Spec §FR-001..003, Contract]
- [x] CHK002 - Are the group memberships of every track role stated? [Completeness, Clarifications]
- [x] CHK003 - Is the group share's weighting defined? [Completeness, Clarifications]
- [x] CHK004 - Are the report's inputs (score, MIDI, project) and exit codes specified? [Completeness, Contract]

## Clarity and Consistency

- [x] CHK005 - Is chord equality defined (root and triad quality)? [Clarity, Edge Cases]
- [x] CHK006 - Is the declared chord of a bar defined when a chord changes mid-bar? [Clarity, Edge Cases]
- [x] CHK007 - Is "change" defined when bars without chord data sit between two chords? [Clarity, US1 scenario 2]
- [x] CHK008 - Do the spec, plan and contract name the command and schema the same way? [Consistency]

## Coverage

- [x] CHK009 - Are no-chord-track, no-melody-track and no-chord-map cases covered? [Coverage, US2, US4]
- [x] CHK010 - Are self-transitions excluded explicitly? [Coverage, Spec §FR-002]
- [x] CHK011 - Is the unchanged state of per-track chord-fit rows and metric values required? [Coverage, Spec §FR-004, SC-002]

## Rules and Acceptance

- [x] CHK012 - Is the registry-metric part of AC-1 marked as needing a research or owner ruling and left unplanned? [Dependency, Spec §FR-005]
- [x] CHK013 - Does each AC have a planted song with exact expected values? [Measurability, US1-US4]
- [x] CHK014 - Is a performance bound stated? [Non-Functional, Plan]
- [x] CHK015 - Is the descriptive (non-quality) wording of the report required? [Non-Functional, Contract note]
