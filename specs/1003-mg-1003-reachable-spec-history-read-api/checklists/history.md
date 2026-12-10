# Spec History Checklist: Reachable spec history read API (MG-1003)

**Purpose**: Unit tests for the requirements of the history reader and the reader census (citation exactness,
reachability vs presence, no network, shallow clone, missing metadata, census)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Is the commit a citation names defined for folders changed several times, including a deleting commit? [Completeness, Spec §Clarifications, §FR-001]
- [x] CHK002 Is the digest input (raw blob bytes vs working-tree bytes, line ends) defined? [Completeness, Spec §FR-001]
- [x] CHK003 Is the read command's behaviour defined when the stored bytes do not match the cited digest? [Gap, Spec §FR-002]
- [x] CHK004 Are all verify finding codes and the clean-run line defined? [Completeness, Spec §FR-003]
- [x] CHK005 Is the remedial line content for missing metadata defined without permitting a guessed commit? [Completeness, Spec §FR-004]
- [x] CHK006 Are the reader classes and the required fields of a declaration defined? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK007 Is "reachable" distinguished from "present in the object store"? [Clarity, Spec §Assumptions, §US2]
- [x] CHK008 Is the order of checks defined when an object is both absent and not an ancestor (one finding, which one)? [Ambiguity, Spec §FR-003]
- [x] CHK009 Is "no network" stated as a property each Git call enforces, not only as an intention? [Clarity, Spec §FR-005]
- [x] CHK010 Is the census scan scope (roots, file kinds, what counts as a reference) defined in the requirement itself? [Clarity, Spec §FR-007, §Clarifications]

## Requirement Consistency

- [x] CHK011 Do the reader classes agree between User Story 5, FR-007 and Clarifications? [Consistency]
- [x] CHK012 Does FR-006 (ordinary commands never read history) agree with User Story 3 scenario 1? [Consistency, Spec §FR-006, §US3]
- [x] CHK013 Is the "no ledger schema change" assumption consistent with the citation file being separate (FR-008)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK014 Are SC-001..SC-005 each measurable as counts or percentages over named cases? [Measurability, Spec §SC]
- [x] CHK015 Does each acceptance case (AC01, AC02, AC03, AC05) map to a named test? [Traceability, Gap, Spec §FR-009]

## Scenario and Edge Case Coverage

- [x] CHK016 Are null spec_path, deleted folder, non-ASCII paths and malformed citation files addressed? [Coverage, Spec §Edge Cases]
- [x] CHK017 Is a spec_path whose folder exists only untracked in the working tree addressed? [Edge Case, Gap]
- [x] CHK018 Is a source archive without Git addressed for both history and ordinary commands? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK019 Are read-only guarantees (refs, index, work tree) stated as a measurable outcome? [Non-Functional, Spec §SC-003]
- [x] CHK020 Is the soft ordering after MG-1006 and the incomplete reader list stated with its closing condition? [Dependency, Spec §FR-010]
- [x] CHK021 Are out-of-scope acceptance cases (AC04, AC06, build in shallow clone) declared with where they go? [Assumption, Spec §Assumptions]
