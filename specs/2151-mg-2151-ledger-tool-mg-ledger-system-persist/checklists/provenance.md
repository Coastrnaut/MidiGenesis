# Provenance Requirements Checklist: MG-2151

**Purpose**: Requirements quality for origin records of references and licence labels
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean implementation is done.

## Completeness and Clarity

- [x] CHK001 - Are all origin fields named, each with its validity rule (non-empty, date form)? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK002 - Is "reference" given a defined set of kinds? [Clarity, Spec §Key Entities]
- [x] CHK003 - Are the refusal codes named for every refusal case? [Clarity, Spec §Clarifications]

## Consistency

- [x] CHK004 - Is "refused and nothing saved" stated as byte-identical ledger, consistently in FR and SC? [Consistency, Spec §FR-003, §SC-001]
- [x] CHK005 - Does the relabel rule (keep history) agree with the edge case on changing a label? [Consistency, Spec §FR-006, §Edge Cases]

## Coverage

- [x] CHK006 - Is a stored reference without origin (hand-edited ledger) covered by the check? [Coverage, Spec §FR-004]
- [x] CHK007 - Is the old route (no references block) required to give identical output? [Coverage, Spec §FR-005]
- [x] CHK008 - Are the forbidden path values listed concretely? [Security, Spec §Clarifications]
- [x] CHK009 - Is the "unknown" licence label case defined? [Edge Case, Spec §Edge Cases]

## Assumptions

- [x] CHK010 - Is it stated that no existing references are migrated or filled in by this feature? [Assumption, Spec §Assumptions]
