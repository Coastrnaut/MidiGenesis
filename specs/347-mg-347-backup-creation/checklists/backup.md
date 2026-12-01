# Backup Creation Requirements Checklist: MG-347 Backup creation

**Purpose**: Reviewer-owned "unit tests for English" over spec.md and plan.md (durability, snapshot consistency, privacy, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked (depth: standard; audience: lead reviewer; focus: durability and privacy).

## Requirement Completeness

- [ ] CHK001 - Is the snapshot mechanism required to exclude any copy of the live database file and its journal files? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the verification steps before publishing enumerated (integrity, foreign keys, blob hashes, schema, heads)? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is every manifest field listed with its meaning and source (computed from the copy)? [Completeness, Spec §FR-004, data-model.md]
- [ ] CHK004 - Are the exact contents of a published backup folder specified? [Completeness, Spec §FR-007]
- [ ] CHK005 - Is the default backup location and naming rule documented? [Completeness, Spec §FR-012, Clarifications]

## Requirement Clarity

- [ ] CHK006 - Is "consistent snapshot" defined in terms of committed transactions including write-ahead journal content? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is "manifest matches snapshot" defined as a field-by-field comparison with a recomputed manifest? [Clarity, Spec §FR-012, Clarifications]
- [ ] CHK008 - Is the all-or-nothing publishing rule stated without ambiguity about partial folders? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK009 - Do the privacy exclusions (transcripts, keys) agree with autocreator.md section 5 and MG-492 export exclusions? [Consistency, Spec §FR-007, research.md]
- [ ] CHK010 - Are the read-only opener rules consistent with MG-346 (read-only openers write nothing to the live workspace)? [Consistency, Spec Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK011 - Can SC-001 (all committed versions present, including journal-only ones) be measured objectively? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is the performance target (100 versions < 10 s) tied to a named host and reported as measured, not asserted? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are failure requirements defined for each step (snapshot, open, integrity, identity, manifest write, publish)? [Coverage, Spec User Story 2]
- [ ] CHK014 - Are requirements defined for an existing target name and for concurrent backups in the same millisecond? [Edge Case, Spec §FR-006]
- [ ] CHK015 - Is behavior specified when a transaction is open on the live connection? [Edge Case, Spec Edge Cases]
- [ ] CHK016 - Are stores that cannot snapshot (in-memory) given a defined typed error? [Edge Case, Spec Edge Cases]

## Non-Functional Requirements

- [ ] CHK017 - Is "no network access" stated for backup creation? [Gap, Spec Non-goals]
- [ ] CHK018 - Are error messages required to omit absolute and personal paths? [Security, Spec §FR-008]
- [ ] CHK019 - Is the absence of any studio control (keyboard access) in this feature explicitly deferred to MG-348? [Gap, Assumption]
- [ ] CHK020 - Are lock and revision invariants (no change to live heads, versions, events, save status) stated? [Completeness, Spec §FR-009]

## Dependencies and Evidence

- [ ] CHK021 - Is the dependency on ADR decision B (no incremental backup interface) recorded with its alternative? [Dependency, research.md]
- [ ] CHK022 - Is it explicit that tests use real database files for the write-ahead journal case and that no power-cut result is claimed? [Assumption, plan.md Testing]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
