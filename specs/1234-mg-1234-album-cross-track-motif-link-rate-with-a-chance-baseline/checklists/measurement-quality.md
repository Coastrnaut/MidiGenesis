# Measurement quality checklist: Album cross-track motif link rate with a chance baseline

**Purpose**: Review of the written requirements of the measurement before tasks and implementation.
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned; `[x]` means the requirement is judged well written, not that code is done.

## Requirement Completeness

- [x] CHK001 - Are all outputs of the measurement named, with their meaning and unit? [Completeness, Spec §Requirements]
- [x] CHK002 - Is every case without a result (too few notes, no part, no tag, no section) given a defined outcome with a reason instead of a number? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK003 - Is the computation stated precisely enough that two people would get the same number on the planted example? [Clarity, Spec §Requirements]
- [x] CHK004 - Are the notes and tracks that count, and those that do not (percussion, zero length), stated? [Clarity, Spec §Requirements]

## Requirement Consistency

- [x] CHK005 - Do clarifications, requirements, edge cases, plan and contract use the same names, defaults and limits? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK006 - Does each ledger acceptance row have a planted pass with an exact value or a stated bound? [Measurability, Spec §Success Criteria]
- [x] CHK007 - Is the named wrong implementation of each row turned into a checkable contrast? [Measurability, Spec §User Scenarios]

## Non-Functional Requirements

- [x] CHK008 - Are offline, Qt-free, read-only and repeatable behaviour required? [Completeness, Spec §Requirements]
- [x] CHK009 - Is it required that existing metrics, scores, gates and outputs keep their values? [Completeness, Spec §Requirements]
- [x] CHK010 - Is the result framed as a measurement and not as quality? [Clarity, Spec §Requirements]

## Feature-specific

- [x] CHK011 - Is 'held out' defined for albums with, without and with too short motifs? [Clarity, Spec §FR-003]
- [x] CHK012 - Is the chance model described with its seed, number of draws and who can change them? [Gap, Spec §FR-005]
- [x] CHK013 - Is the link list bounded, with the total still given? [Coverage, Spec §FR-007]
- [x] CHK014 - Are the refusals for a missing album or revision named by reference to an existing command? [Completeness, Spec §FR-001]

## Notes

- Reviewed item by item by the building agent on 2026-12-12 against spec, plan and contract. CHK012 needed a fix: FR-005 now says that the command uses the defaults.
- `/speckit-implement` reads checklist state but does not modify markers.
