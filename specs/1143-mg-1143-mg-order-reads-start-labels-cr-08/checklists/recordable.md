# Recordable-List Requirements Checklist: MG-1143 mg_order reads start labels (CR-08)

**Purpose**: Unit tests for the requirements of `mg_ledger backlog --recordable`: completeness, clarity, consistency, edge cases, read-only and determinism rules
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item, not that the work is done.

## Requirement Completeness

- [x] CHK001 - Is graph closure defined by naming both rules it uses (predecessors passed and enforced later-id edges)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the label file's path, encoding, header and row shape fully specified? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the full label vocabulary listed, with no open-ended "and similar" values? [Completeness, Spec §FR-003]
- [x] CHK004 - Is every refusal case (unknown label, duplicate id, id not in ledger) required to name the row? [Completeness, Spec §FR-004]
- [x] CHK005 - Are all output sections named, including where a graph-open PRE id is listed with its open predecessor? [Completeness, Spec §FR-008, US1 scenario 4]
- [x] CHK006 - Are the exit codes for success, refused row and usage error each stated? [Gap, Spec §FR-004, Clarifications]
- [x] CHK007 - Is the planted fixture set for the CTest enumerated case by case? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK008 - Is the default set of open labels stated unambiguously (PRE only)? [Clarity, Spec §FR-005]
- [x] CHK009 - Is "unlabelled" defined as a held state rather than an error? [Clarity, Spec §FR-004, US2 scenario 3]
- [x] CHK010 - Is the sort order of every list defined (by id number)? [Clarity, Spec §FR-008]
- [x] CHK011 - Is the form of `--open-labels` values (separator, allowed values, unknown value handling) specified? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK012 - Do FR-008's named sections agree with User Story 1 scenario 4 (graph-open ids listed with the open predecessor)? [Consistency, Spec §FR-008]
- [x] CHK013 - Does the "no per-id override" rule in FR-008 agree with clarification 3 (labels changed only by reviewed commits)? [Consistency, Spec §FR-008, Clarifications]
- [x] CHK014 - Is the label source consistent between Assumptions (coverage index not reused) and FR-003 (one versioned file)? [Consistency, Spec §FR-003, Assumptions]

## Acceptance Criteria Quality

- [x] CHK015 - Are SC-001..SC-004 each measurable on the planted fixture without human judgement? [Measurability, Spec §SC-001..004]
- [x] CHK016 - Is the CTest name and its pass condition (exit 0 only when every case behaves as stated) given? [Acceptance Criteria, Spec §FR-007]

## Edge Case Coverage

- [x] CHK017 - Are passed ids, label rows for passed ids and an empty label file each addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is the behaviour for a soft (non-enforced) later-id edge stated? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK019 - Is the read-only rule stated for every file the command touches (ledger, backlog page, label file) and for the network? [Non-Functional, Spec §FR-006, Edge Cases]
- [x] CHK020 - Is determinism stated as byte-equal output for equal inputs? [Non-Functional, Spec §FR-006, SC-004]

## Dependencies & Assumptions

- [x] CHK021 - Is the predecessor (CR-19 backlog view) named, and is the premerge ORDER finding stated as unchanged? [Dependency, Spec §Input, Assumptions]
- [x] CHK022 - Is ownership of the real label rows (written in this feature, reviewed by the lead) stated? [Assumption, Spec §Assumptions]
