# Privacy Text Requirements Checklist: The texts say loopback sends are exempt and audits are kept

**Purpose**: Unit tests for the requirements of MG-4598
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [ ] CHK001 - Is every wrong text listed with file and line (header, two engines.md lines, three audit lines)? [Completeness, Spec §Facts]
- [ ] CHK002 - Is each replacement sentence written out in full? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Are the lines that stay (ai-composer.md:733-737, :1322) named with the reason? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK004 - Is "a model server on this computer" distinguished from a local server reached over the network? [Clarity, Spec §Edge Cases]
- [ ] CHK005 - Is the audit table the sentences describe named (provider_audit, not the older audit table)? [Clarity, Spec §Facts]

## Requirement Consistency

- [ ] CHK006 - Do the header and engines.md sentences name the same check box with the same words? [Consistency, Spec §Clarifications]
- [ ] CHK007 - Does "open for writing" agree with the studio's read-only message? [Consistency, Spec §Edge Cases]
- [ ] CHK008 - Is the shared header file with MG-4597 named so the two do not overwrite each other? [Dependency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK009 - Can SC-001 and SC-002 be counted from the files alone? [Measurability]
- [ ] CHK010 - Is the test tied to the consent default so a default change is caught? [Measurability, Spec §FR-005]

## Owner and Scope

- [ ] CHK011 - Is the header sentence marked WAITING FOR OWNER, with what ships until then? [Gap, Spec §FR-001]
- [ ] CHK012 - Is it stated that the MG-171 exemption and all behaviour stay? [Scope, Spec §FR-004]
- [ ] CHK013 - Is the B10.5 limit (nothing of MG-1171..1183) stated? [Constraint, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
