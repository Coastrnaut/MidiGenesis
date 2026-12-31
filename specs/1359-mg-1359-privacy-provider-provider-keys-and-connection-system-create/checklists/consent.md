# Consent and Routing Checklist: MG-1359

**Purpose**: Unit tests for the requirements on local-first routing of free text, explicit cloud choice, fallback,
stored choices and the proof
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is "free-text request" defined with the exact path it covers? [Completeness, Spec §Key Entities, §Clarifications] (met: Key Entities and Clarifications Q1: the brief prompt sent by the AI song flow)
- [x] CHK002 - Is "the person chooses otherwise" defined as an explicit act plus recorded consent? [Completeness, Spec §FR-002] (met: FR-002: explicit choice and recorded consent)
- [x] CHK003 - Are the none-found and not-ready local states covered? [Completeness, Spec §US1 scenario 3, §Clarifications] (met: Story 1 scenario 3 and Clarifications Q2 (not ready = none found))
- [x] CHK004 - Is what happens when the local model fails on its first request stated? [Completeness, Spec §FR-004, §Edge Cases] (met: FR-004 and Edge Cases second bullet: announced offline, no switch)

## Requirement Clarity

- [ ] CHK005 - Is "default choice" defined so a test can tell it apart (the Enter button)? [Clarity, Spec §Key Entities, §FR-001] (met: Key Entities: the button taken on Enter; FR-001) To judge again: the spec changed on 2026-12-30, the term is "offered first")
- [x] CHK006 - Is "found" defined by the existing detection rule (embedding models excluded)? [Clarity, Spec §Clarifications] (met: Clarifications Q2: MG-589 detection, embedding models excluded)

## Requirement Consistency

- [x] CHK007 - Does the stored-Claude rule (FR-005) agree with "cloud only by explicit choice" (FR-002)? [Consistency] (met: FR-005 keeps an earlier explicit choice, which FR-002 allows)
- [x] CHK008 - Is the "no behaviour change" scope consistent with the fix-if-found clarification? [Consistency, Spec §Context, §Clarifications] (met: Context and Clarifications Q4 both say: no change unless the proof finds a breaking path)

## Acceptance Criteria Quality

- [x] CHK009 - Is SC-001 counted on recording stand-ins rather than inferred? [Measurability, Spec §SC-001, §Clarifications] (met: SC-001 and Clarifications Q3: recording stand-ins count contacts)
- [x] CHK010 - Are the planted faults named that must make the proof fail? [Measurability, Spec §SC-002, Plan §Design] (met: SC-002 and plan Design: plants F1-F4)

## Scenario and Edge Coverage

- [x] CHK011 - Is the cancel path (nothing contacted, earlier state restored) covered? [Coverage, Spec §Edge Cases] (met: Edge Cases third bullet; already proved on main by gui.r6_connect_cancel_restores_offer (plan names the on-main proofs))
- [x] CHK012 - Is the out-of-scope status of role routing stated? [Coverage, Spec §Clarifications] (met: Clarifications Q1: role tasks out of scope)

## Non-Functional, Privacy and Dependencies

- [x] CHK013 - Are zero outbound connections, no spend and "stand-ins never count" stated for the proof? [Spec §FR-006] (met: FR-006)
- [x] CHK014 - Are the on-main sources of the behaviour named so a reader can see what is new? [Dependency, Plan §Already on main] (met: plan section Already on main (file lines and localJourney))
- [x] CHK015 - Is it stated that any fix is a studio-window change? [Assumption, Spec §Assumptions, §Clarifications] (met: Assumptions second bullet and Clarifications Q4)
