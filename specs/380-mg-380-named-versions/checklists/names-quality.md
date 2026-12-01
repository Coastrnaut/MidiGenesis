# Named Versions Requirements Quality Checklist: MG-380 Named versions

**Purpose**: Reviewer-owned "unit tests for the requirements" of named versions (persistence, immutable references,
human control, privacy, regression, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Are the recorded fields of a named version (name, version, content identity, author, time) all specified? [Completeness, Spec §FR-001]
- [x] CHK002 Are listing, resolving and removing each specified with their outputs and errors? [Completeness, Spec §FR-002, §FR-005, contracts]
- [x] CHK003 Is behaviour for two names on one version specified? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 Is "references immutable content" defined as a check of the recorded content identity at resolution time? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK005 Are name validity rules precise (trimming, length unit, encoding, forbidden characters)? [Clarity, Spec §FR-006]
- [x] CHK006 Is case-insensitive uniqueness defined precisely (ASCII only) and is display casing preserved? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 Is "no silent move" consistent between uniqueness, removal and re-naming rules? [Consistency, Spec §FR-004, §FR-005]
- [x] CHK008 Do the error codes in the spec match the contract? [Consistency, contracts/named-versions.md]
- [x] CHK009 Is the person-only rule consistent with the agent rules of the rest of the workspace (agents propose, person decides)? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 countable over named fixtures with an oracle list? [Measurability, plan "Fixture and oracle"]

## Scenario and Edge Case Coverage

- [x] CHK011 Are concurrent naming attempts addressed? [Coverage, Clarifications]
- [x] CHK012 Is damaged named content addressed with a defined error and no fallback? [Edge Case, Spec §SC-004]
- [x] CHK013 Are removal of an unknown name and naming of an unknown version addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK014 Is persistence across restart required for both names and removals? [Durability, Spec §FR-002]
- [x] CHK015 Is privacy addressed (names are user labels; no paths, credentials or transcripts are derived or stored)? [Privacy, Gap]
- [x] CHK016 Are UI and keyboard access explicitly out of scope for this feature? [Accessibility, Spec §Non-goals]
- [x] CHK017 Is the absence of network use and migrations stated? [Non-functional, Spec §NFR-001]

## Dependencies and Assumptions

- [x] CHK018 Is the dependency on immutable version content (MG-377) and append-only history documented? [Dependency, Spec §Design basis]
- [x] CHK019 Is the exclusion of shared commands justified? [Scope, Spec §Non-goals]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent self-review (2026-12-01): CHK015 is covered by the plan's constitution check (VII); names are stored only as
  typed labels. Items remain unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; read-only graph verification, forward-only heads, attributed metadata, durable undo, immutable named versions and non-destructive branching cross-checked against tests.
