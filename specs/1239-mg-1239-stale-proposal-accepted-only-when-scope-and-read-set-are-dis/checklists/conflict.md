# Concurrency and Conflict Requirements Checklist: Stale proposal accepted only when disjoint

**Purpose**: Unit tests for the requirements on accepting a proposal after the head moved
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Is the order of the three checks (context, placement, semantic) stated? [Completeness, Spec §FR-002..FR-004]
- [x] CHK002 - Is "placement" defined by tracks and a tick range? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the fields of `semantic_check` listed with their values? [Completeness, Spec §FR-005]
- [x] CHK004 - Are both refusal codes and their message content specified? [Completeness, Spec §FR-002, §FR-004]

## Requirement Clarity

- [x] CHK005 - Is "a finding the placement adds" distinguished from a finding already on the head? [Clarity, Spec §Edge Cases]
- [x] CHK006 - Is the default behaviour without the option stated as unchanged? [Clarity, Spec §FR-001]
- [x] CHK007 - Is the id rule for placed notes defined? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 - Is the read set the same as MG-1238's (no silent widening or narrowing)? [Consistency, Spec §Clarifications]
- [x] CHK009 - Are commit path, locks and declared scope consistent with the single commit path rule? [Consistency, Spec §FR-005]

## Scenario and Edge Coverage

- [x] CHK010 - Is the unmoved-head case defined (`not_needed`)? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Is a head that moves again between the check and the commit addressed? [Gap]
- [x] CHK012 - Is a missing scope track on the head addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is "nothing stored on refusal" stated for every refusal? [Coverage, Spec §FR-002, §FR-004]

## Acceptance Criteria Quality

- [x] CHK014 - Does each SC name the planted failure it catches? [Measurability, Spec §SC-001..SC-003]
- [x] CHK015 - Are the CLI exposure and its absence documented as an assumption? [Assumption, Spec §Assumptions]
