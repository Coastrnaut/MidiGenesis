# Branch Switch Requirements Checklist: MG-382 Branch switch

**Purpose**: Unit tests for the requirements of the branch switch (reviewer-owned; requirement quality, not implementation)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement-quality criterion satisfied. Generated items stay unchecked.
Defaults (autonomous run): depth standard, audience reviewer (lead), focus pending-work isolation and history invariants.

## Requirement Completeness

- [ ] CHK001 Is every kind of pending work (stored candidate, workbench preview, composer proposal, assistant candidate, session task, checkpoint draft) named with the branch it is attached to? [Completeness, Spec §FR-004, §FR-006]
- [ ] CHK002 Does the spec state which records a switch may and may not write (versions, heads, names, work records, checkpoints)? [Completeness, Spec §FR-003, Clarifications]
- [ ] CHK003 Are refusal codes listed for every failure of the switch (unknown, archived, content, pending save, branch mismatch)? [Completeness, Spec §FR-009]
- [ ] CHK004 Are the selection elements to carry (tracks, active track, notes, range) enumerated with the rule for each? [Completeness, Spec §FR-007, Clarifications]

## Requirement Clarity

- [ ] CHK005 Is "pending work remains attached to its branch" defined in observable terms (same ids, statuses and hashes after a round trip)? [Clarity, Spec §US2]
- [ ] CHK006 Is "no accidental application" defined independently of the revision token, including the case of two heads at the same version? [Clarity, Spec §FR-004]
- [ ] CHK007 Is "branch unknown" behaviour for work recorded before this feature unambiguous? [Clarity, Spec §US2 scenario 4, Clarifications]

## Requirement Consistency

- [ ] CHK008 Is FR-003 (switch writes nothing) consistent with FR-008 (pending edit and drafts saved before leaving)? [Consistency, Clarifications]
- [ ] CHK009 Is the synchronization rule (FR-005) consistent with MG-366's existing contract that passes run after every gesture? [Consistency, Dependency]
- [ ] CHK010 Are lock and stale checks of approvals left unchanged and stated as such? [Consistency, Spec §FR-011]

## Acceptance Criteria Quality

- [ ] CHK011 Are SC-001..SC-004 measurable with counts rather than judgments? [Measurability, Spec §SC]
- [ ] CHK012 Does the selection oracle requirement specify sample size and independence? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are read-only workspace, moved head and content-verification failure covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Is the switch during a transient drag covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 Is the save-failure path (switch refused, error kept) specified? [Exception Flow, Spec §US4]

## Non-Functional Requirements

- [ ] CHK016 Is the absence of network or provider involvement in switching stated? [Security, Gap]
- [ ] CHK017 Do messages avoid paths, prompts and credentials (branch names and ids only)? [Privacy, Plan Constitution VII]
- [ ] CHK018 Are keyboard access, accessible name and non-colour indication of the active branch required? [Accessibility, Spec §FR-010]
- [ ] CHK019 Is the expected evidence (automated tests only, no usability claim) stated? [Evidence, Plan Constitution VI]

## Dependencies and Assumptions

- [ ] CHK020 Are the dependencies on MG-379 (durable undo per branch) and MG-381 (branch creation) recorded? [Dependency, Spec §Design basis]
- [ ] CHK021 Is the assumption "opening starts on main" justified and reversible? [Assumption, Spec §Assumptions]
- [ ] CHK022 Is the no-migration decision justified (old record bytes unchanged)? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
