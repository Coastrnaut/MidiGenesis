# Branch Creation Requirements Quality Checklist: MG-381 Branch creation

**Purpose**: Reviewer-owned "unit tests for the requirements" of branch creation (source untouched, shared content,
refusals, regression, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 Are all source kinds (version id, branch head, named version) covered by requirements? [Completeness, Spec §FR-001]
- [ ] CHK002 Is "nothing existing changes" enumerated (heads, versions, names, stored content)? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the content of the creation record specified (source version, content identity, origin)? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 Is "stable shared blobs" defined as observable facts (no new item, unchanged count and size, still verifying)? [Clarity, Clarifications]
- [ ] CHK005 Is "original head unchanged" defined as observable facts (head token, history, undo state)? [Clarity, Clarifications]
- [ ] CHK006 Is the branch-name rule (length, characters, case-insensitive uniqueness) precise? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK007 Is the empty undo state of a new branch consistent with MG-379's fork-point rule? [Consistency, Spec §FR-007]
- [ ] CHK008 Is the head/fork-point rule consistent with MG-377's branch-chain check? [Consistency, Spec §FR-003, §FR-007]
- [ ] CHK009 Is the case-insensitive name rule consistent with existing branches and callers (no existing collisions)? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 Are SC-001..SC-004 countable over a named fixture with before/after captures? [Measurability, plan "Fixture and oracle"]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are damaged-source, forged-name, unknown-source, main-kind, duplicate-name and read-only cases specified? [Coverage, Spec §US3, Error states]
- [ ] CHK012 Are alternatives of alternatives and alternatives from the initial empty version addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is editing the new alternative (source unaffected) part of the acceptance? [Coverage, Spec §US1/AC3]

## Non-Functional Requirements

- [ ] CHK014 Is atomicity (one save; nothing stored on failure) required? [Durability, Spec §FR-002, contract]
- [ ] CHK015 Are privacy constraints stated (ids, hashes and the person's names only)? [Privacy, plan Constitution VII]
- [ ] CHK016 Are UI/keyboard aspects explicitly out of scope? [Accessibility, Spec §Non-goals]
- [ ] CHK017 Is the absence of network use and migrations stated? [Non-functional, Spec §NFR-001]

## Dependencies and Assumptions

- [ ] CHK018 Is the dependency on MG-380 named versions and MG-379 undo state documented? [Dependency, Spec §Design basis]
- [ ] CHK019 Is the agent permission (drafts allowed, main protected) documented as unchanged? [Assumption, Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent self-review (2026-12-01): items remain unchecked for the lead.
