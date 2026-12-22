# Consent and Routing Checklist: MG-1359

**Purpose**: Unit tests for the requirements on local-first routing of free text, explicit cloud choice, fallback,
stored choices and the proof
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Is "free-text request" defined with the exact path it covers? [Completeness, Spec §Key Entities, §Clarifications]
- [ ] CHK002 - Is "the person chooses otherwise" defined as an explicit act plus recorded consent? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are the none-found and not-ready local states covered? [Completeness, Spec §US1 scenario 3, §Clarifications]
- [ ] CHK004 - Is what happens when the local model fails on its first request stated? [Completeness, Spec §FR-004, §Edge Cases]

## Requirement Clarity

- [ ] CHK005 - Is "default choice" defined so a test can tell it apart (the Enter button)? [Clarity, Spec §Key Entities, §FR-001]
- [ ] CHK006 - Is "found" defined by the existing detection rule (embedding models excluded)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 - Does the stored-Claude rule (FR-005) agree with "cloud only by explicit choice" (FR-002)? [Consistency]
- [ ] CHK008 - Is the "no behaviour change" scope consistent with the fix-if-found clarification? [Consistency, Spec §Context, §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK009 - Is SC-001 counted on recording stand-ins rather than inferred? [Measurability, Spec §SC-001, §Clarifications]
- [ ] CHK010 - Are the planted faults named that must make the proof fail? [Measurability, Spec §SC-002, Plan §Design]

## Scenario and Edge Coverage

- [ ] CHK011 - Is the cancel path (nothing contacted, earlier state restored) covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Is the out-of-scope status of role routing stated? [Coverage, Spec §Clarifications]

## Non-Functional, Privacy and Dependencies

- [ ] CHK013 - Are zero outbound connections, no spend and "stand-ins never count" stated for the proof? [Spec §FR-006]
- [ ] CHK014 - Are the on-main sources of the behaviour named so a reader can see what is new? [Dependency, Plan §Already on main]
- [ ] CHK015 - Is it stated that any fix is a studio-window change? [Assumption, Spec §Assumptions, §Clarifications]
