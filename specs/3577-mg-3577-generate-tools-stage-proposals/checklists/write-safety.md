# Write-safety Checklist: Generate-class tools stage proposals

**Purpose**: Requirements quality for the tool write rule and theme isolation
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text sufficient; it says nothing about the code.
Reviewed by the feature agent under the autonomous rule (BUILD-1000).

## Requirement Completeness

- [x] CHK001 Are both labels and every value of each defined? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 Is the list of generate-class tools stated by name? [Completeness, Spec §Clarifications]
- [x] CHK003 Is the list of host controls stated by name, with the read-only exclusions said? [Completeness, Spec §Clarifications] (fixed: song.export and read tools excluded)
- [x] CHK004 Are all refusal codes of cloning named? [Completeness, Spec §Clarifications, §FR-006]

## Requirement Clarity

- [x] CHK005 Is "can keep" defined in terms of the declared write effect? [Clarity, Spec §FR-002] (fixed)
- [x] CHK006 Is "admissible for an AI role" tied to one named rule (read, analyze, propose)? [Clarity, Spec §FR-003] (fixed)
- [x] CHK007 Is "plays the theme" defined for override, track theme and phrase use, with muted cells? [Clarity, Spec §FR-004] (fixed)
- [x] CHK008 Is the clone name rule, including taken names, stated? [Clarity, Spec §Clarifications, data-model]

## Requirement Consistency

- [x] CHK009 Do the edge cases and FR-004 agree on muted cells and phrase use? [Consistency, Spec §Edge Cases, §FR-004]
- [x] CHK010 Does the spec agree with the existing approval path (merge, promote, autonomy unchanged)? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK011 Are SC-001..003 counts that a test can read? [Measurability, Spec §SC]
- [x] CHK012 Is "the music is unchanged after cloning" measurable (same notes)? [Measurability, Spec §US2, contract]

## Scenario and Edge Coverage

- [x] CHK013 Is the missing-registration case defined (reported, not failing)? [Coverage, Spec §FR-002]
- [x] CHK014 Is a refused clone said to leave the plan unchanged? [Edge Case, Spec §FR-006]

## Dependencies and Assumptions

- [x] CHK015 Is the no-second-provenance rule stated with its owner (MG-3573)? [Dependency, Spec §FR-008] (fixed)
- [x] CHK016 Is the run-time dispatch guard explicitly out of scope with the reason (shared files)? [Assumption, Spec §Clarifications]
- [x] CHK017 Is it said that tests are written, not run? [Assumption, Spec §Assumptions]
