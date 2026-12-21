# Requirements Quality Checklist: full turn lists and refusal rules (MG-3103)

**Purpose**: Unit tests for the requirements of the full per-turn diagnostic lists
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Clarity

- [x] CHK001 Is "full diagnostic list" defined by a checkable rule (list length equals count)? [Clarity, Spec §FR-001]
- [x] CHK002 Are all refusal rules listed, each objectively checkable on a stored record? [Clarity, Spec §FR-002]
- [x] CHK003 Is the refusal error named, and is its message content (arm, prompt, seed, turn) specified? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK004 Is the change to MG-1255's 100-line cut stated as a rule-8 change without editing MG-1255's folder? [Consistency, Spec §Assumptions]
- [x] CHK005 Do FR-004 (repair message unchanged) and FR-001 (uncut list) agree on what the model is sent? [Consistency, Spec §FR-004]

## Scenario and Edge Case Coverage

- [x] CHK006 Are the first turn, repair turns, accepted and refused turns all covered by scenarios? [Coverage, Spec §User Story 1]
- [x] CHK007 Are the reader's "too many diagnostics" line, an answer with no plan text and a provider failure mid-cell addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK008 Are older reports without turns and offline cells explicitly kept readable and byte-identical? [Coverage, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK009 Is each planted fault enumerated, with the expected outcome counted (5 of 5)? [Measurability, Spec §SC-002]
- [x] CHK010 Is the test named, and is its failure on an accepted planted record stated? [Measurability, Spec §FR-006]

## Constraints and Assumptions

- [x] CHK011 Are offline, mock-only and 0 USD stated as requirements? [Completeness, Spec §FR-005]
- [x] CHK012 Is the assumption that no committed record has a cut list stated and backed by a search? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
