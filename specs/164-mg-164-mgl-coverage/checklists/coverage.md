# Coverage Requirements Quality Checklist: MG-164 MGL coverage

**Purpose**: Reviewer-owned audit of requirement completeness, clarity and testability (depth: standard; audience: lead reviewer)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are all catalog attributes (id, kind, identity, text, semantics, realization, since, aliases) required? [Completeness, Spec §FR-001]
- [x] CHK002 - Is it required that every MG-163 schema field maps to a catalog entry? [Completeness, Spec §FR-004]
- [x] CHK003 - Are the realized gap constructs (phrases on tracks, DENSITY) specified for compiler, preview and transactions alike? [Completeness, Spec §FR-006, §FR-007, §Clarifications]

## Requirement Clarity

- [x] CHK004 - Is "alias" defined precisely enough that two reviewers would classify the same spellings identically? [Clarity, Spec §Clarifications]
- [x] CHK005 - Are the three realization classes defined by observable evidence? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the density selection rule specified exactly, including d = 0 and d = 1? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Is counting rule FR-002 (recorded constructs not counted) consistent with the "at least 100" acceptance? [Consistency, Spec §FR-002, §SC-001]
- [x] CHK008 - Are the new behaviours consistent with "no syntax change" and an unchanged schema? [Consistency, Spec §FR-009]
- [x] CHK009 - Is the DENSITY behaviour change reconciled with "preserve historical gates"? [Consistency, Spec §FR-008, §Assumptions]

## Acceptance Criteria Quality

- [x] CHK010 - Can "no aliases counted" be verified mechanically (unique identities)? [Measurability, Spec §SC-001]
- [x] CHK011 - Is one-to-one coverage between catalog ids and conformance cases measurable? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are density edge cases (0, 1, theme/patch/locked material) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Are phrase edge cases (rest-only phrases, name collisions, transactions) addressed? [Edge Case, Spec §Edge Cases]

## Locks, Security, Dependencies, Licensing

- [x] CHK014 - Is it explicit that density never removes locked or retained base notes? [Lock invariant, Spec §FR-007]
- [x] CHK015 - Is the offline/no-network constraint stated for new code paths? [Security, Spec §FR-009]
- [x] CHK016 - Are new dependencies excluded and conformance plans required to be original? [Dependency/Licensing, research]

## Evidence and Regression

- [x] CHK017 - Are historical compile oracles named as must-not-change evidence? [Regression, Spec §FR-008, plan]
- [x] CHK018 - Are evidence expectations (red phase, Debug/Release/core gates, raw logs) defined? [Traceability, plan]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked the DENSITY rule (d=0/d=1, applied before locked/retained base notes, theme and patch untouched) and that the historical compile oracles stay pinned; DENSITY now changes output for plans that set it, recorded as an intended behaviour change.
