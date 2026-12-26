# Consent and Limits Checklist: What a person sets for the AI roles holds in the run

**Purpose**: Check whether the requirements keep a saved "offline" and saved limits in every way a run can start or go on
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that an independent reader found the requirement well written. It does not mean that the work is done. The builder ticks nothing here.

## Requirement Completeness

- [ ] CHK001 Is every way to start a run of the roles named: Session tab, "Compose with AI steps", resuming? [Completeness, Spec §User Story 1, §FR-006]
- [ ] CHK002 Are the limits required for tool turns and second reviews as well as for single requests? [Completeness, Spec §FR-002]
- [ ] CHK003 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK004 Is it clear what a role without saved settings does, and that the form says so? [Clarity, Spec §Clarifications, §FR-008]
- [ ] CHK005 Is "another AI than the connection of the run" defined closely enough to decide each case? [Clarity, Spec §Words; research R2]

## Requirement Consistency

- [ ] CHK006 Do the rules agree on which limit holds when the role, the run and the connection differ? [Consistency, Spec §FR-002, §Clarifications]
- [ ] CHK007 Is it excluded that a saved setting leads to a second AI, or to a request that today's run would not send? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK008 Can SC-001 to SC-004 be decided from recorded requests and shown texts alone? [Measurability, Spec §Success Criteria]

## Edge Case Coverage

- [ ] CHK009 Are unreadable settings, settings changed during a run or between a stop and the resume, and all roles offline covered? [Edge Case, Spec §Edge Cases, §FR-003]
- [ ] CHK010 Is it stated what an older record of a stopped run means, and what an older program does with a new one? [Edge Case, Spec §Edge Cases; data-model.md]
