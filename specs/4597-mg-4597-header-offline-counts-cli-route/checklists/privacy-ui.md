# Privacy and UI Text Requirements Checklist: The header counts the Claude Code route

**Purpose**: Unit tests for the requirements of MG-4597 (privacy signal, shown text, owner gate)
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [ ] CHK001 - Are all route states named (not chosen, chosen, chosen but stopped by Offline, chosen but stopped by Local only, program not found)? [Completeness, Spec §FR-001, §FR-003, §Edge Cases]
- [ ] CHK002 - Is the combination with other providers (Claude in the Models panel, a local model, a routing-table profile) specified? [Coverage, Spec §User Story 1]
- [ ] CHK003 - Is the refresh moment for each change (tick, untick, network mode change) specified? [Completeness, Spec §FR-002]
- [ ] CHK004 - Are the accessible name and the tooltip covered as well as the visible label? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 - Are the proposed label and tooltip given word for word for each state? [Clarity, Spec §FR-004]
- [ ] CHK006 - Is "names Claude Code" precise enough for a test (exact label or substring)? [Measurability, Spec §FR-001]
- [ ] CHK007 - Is it clear that "chosen" means the person's tick and never a detection? [Clarity, Spec §Words]

## Requirement Consistency

- [ ] CHK008 - Is the tooltip wording consistent with MG-4598's change of the "Nothing is sent without your consent." line in the same element? [Consistency, Spec §Assumptions]
- [ ] CHK009 - Does the proposed tooltip match what the route really does (preview before each send, per-project consent)? [Consistency, Spec §FR-004]

## Owner Gate

- [ ] CHK010 - Is the shown text marked as waiting for the owner, with where the yes is recorded? [Traceability, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK011 - Can SC-001..SC-003 be measured offscreen without a `claude` process? [Measurability, Spec §Assumptions]
- [ ] CHK012 - Does the planted fault turn exactly one named test red? [Measurability, Spec §SC-002]

## Scope

- [ ] CHK013 - Is the exclusion of command-line batches stated with its reason? [Scope, Spec §Clarifications]
- [ ] CHK014 - Are other windows (start screen, new-song window) intentionally out of scope or missing? [Gap]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
