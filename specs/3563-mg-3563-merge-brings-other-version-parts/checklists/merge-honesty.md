# Merge Honesty Checklist: A merge brings the other version's song-wide parts

**Purpose**: Review the quality of the requirements for taking and naming song-wide parts in a merge
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are all six parts of the finding (region locks, motifs, engine records, tempo, metre, key) covered by a rule to take or to name? [Completeness, Spec §FR-001, §FR-005]
- [x] CHK002 - Is every reason a part can be left out listed with a fixed code? [Completeness, Spec §FR-005]
- [x] CHK003 - Are all doors that must show the list named (JSON report, plain text, window, MCP tools)? [Completeness, Spec §FR-007, §Clarifications]
- [x] CHK004 - Is the case "nothing of these parts changed" specified to behave exactly as before? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Is "only the other version changed" defined against the common version? [Clarity, data-model.md]
- [x] CHK006 - Is "the key" defined as key, declared flag and key changes together, and "the tempo" as all tempo changes with the declared flag? [Clarity, data-model.md]
- [x] CHK007 - Is "locked music stays as it was" tied to the same rule as the save? [Clarity, Spec §FR-002, research.md]
- [x] CHK008 - Is the engine-record rule precise about which tracks count (came from the other version, record lost)? [Clarity, Spec §Clarifications, research.md]

## Requirement Consistency

- [x] CHK009 - Is "never take region locks" consistent with the service rule that only a lock change may change locks? [Consistency, research.md]
- [x] CHK010 - Are the part names identical in spec, data model and contract? [Consistency, Spec §FR-005, contracts/merge-song-parts.md]
- [x] CHK011 - Is "the merge is stored" for a new lock on the other side consistent with locks never being taken? [Consistency, Spec §User Story 2, §SC-003]

## Acceptance Criteria Quality

- [x] CHK012 - Does each acceptance scenario state the expected merged value and the expected report entry? [Measurability, Spec §User Stories]
- [x] CHK013 - Are SC-001 and SC-002 countable on the planted cases? [Measurability, Spec §Success Criteria]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are both-changed, outside-scope and locked cases each covered by a scenario? [Coverage, Spec §User Story 2]
- [x] CHK015 - Are motif removal, equal changes on both sides and promotion addressed? [Edge Case, Spec §Edge Cases]

## Safety, Dependencies and Guard Rail

- [x] CHK016 - Is it stated that no lock is ever changed by a merge and that the person changes locks only by a lock change? [Safety, Spec §Clarifications]
- [x] CHK017 - Is the assumption that chart commands and the Music lane do not merge recorded with how it was checked? [Assumption, research.md]
- [x] CHK018 - Is the effect on other users of the merge (selective acceptance reading `applied`) addressed? [Dependency, research.md]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
