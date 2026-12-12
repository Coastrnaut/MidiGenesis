# Requirements Quality Checklist: Screen report locates shared passages

**Purpose**: Reviewer check of the passage requirements (span definition, bars rule, per-source attribution,
not-located case, determinism) before implementation.
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Are all span fields (track, first tick, end tick, bars) named for both the song and the reference? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the source of the passage (the longest exact run) stated? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the content of a not-located passage (flag and reason) defined? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is the bar rule defined, including a passage that ends on a bar line? [Clarity, Spec §Edge Cases]
- [x] CHK005 - Is it stated whose resolution and meter the ticks and bars use? [Clarity, Spec §Edge Cases]
- [x] CHK006 - Is the choice of song line, when a track has several, defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Is the passage consistent with the MG-1243 shared run reported in the same match? [Consistency, Spec §FR-002]
- [x] CHK008 - Is it stated that existing fields and the outcome do not change? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK009 - Does each ledger row map to a scenario with its pass fixture and planted failure (track-level only; span copied from the first source)? [Acceptance Criteria, Spec §User Stories 1-2]
- [x] CHK010 - Are the expected bars given as exact numbers for every scenario? [Measurability, Spec §SC-001..002]
- [x] CHK011 - Is the swapped-label control defined so that spans must follow the notes, not label order? [Coverage, Spec §User Story 2]

## Edge Cases and Non-Functional

- [x] CHK012 - Is a reference known only as lines (no whole song) covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Are offline, determinism and Qt-free stated? [Non-Functional, Spec §FR-005]
- [x] CHK014 - Is the one-passage-per-match limit recorded as an assumption? [Assumption, Spec §Assumptions]
- [x] CHK015 - Is the fixture rule (synthetic or project-owned) stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
