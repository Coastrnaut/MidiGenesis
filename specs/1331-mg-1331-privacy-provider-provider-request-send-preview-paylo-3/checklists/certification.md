# Certification Checklist: MG-1331

**Purpose**: Unit tests for the requirements on pin certification, the two stop reasons, replay and the bypass proof
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Is the rule for "pin held" stated for every reply kind (the pin, another model, no model)? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the treatment of failed calls (no answer) stated? [Completeness, Gap]
- [ ] CHK003 - Are both stop reasons named with their codes? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 - Is "exactly equal" defined (no alias or prefix match)? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is "fresh process" defined in testable terms? [Clarity, Spec §FR-005, §Assumptions]
- [ ] CHK006 - Are the bypass forms listed concretely, with a minimum count? [Clarity, Spec §Clarifications Q4, §SC-003]

## Requirement Consistency

- [ ] CHK007 - Does FR-001 (the list check certifies nothing) agree with the connect's existing "Connected" text? [Consistency, Spec §FR-001, §Clarifications Q2]
- [ ] CHK008 - Do the two stop codes agree with MG-1329's single code, with the conflict stated? [Consistency, Spec §Assumptions, Plan §Summary B]
- [ ] CHK009 - Is "already on main" for AC-2 consistent with FR-007 (no new product behaviour for the grant and one-call proof)? [Consistency, Spec §Already on main, §FR-007]

## Acceptance Criteria Quality

- [ ] CHK010 - Are SC-001..SC-004 countable with stand-ins? [Measurability, Spec §SC-001..004]
- [ ] CHK011 - Are the three planted pin faults and the bypass plant each tied to a scenario? [Measurability, Spec §US1 scenario 5, §US2 scenario 4]

## Scenario and Edge Coverage

- [ ] CHK012 - Are a missing ring key, a malformed label, a pin not listed, a later mismatch, no pin and an unreachable server covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is the case of a platform where no bypass form resolves to the stand-in addressed? [Coverage, Gap, Plan §Design C]

## Replay, Privacy and Dependencies

- [ ] CHK014 - Is it stated that stored records replay unchanged (fields read as written; absent "model reported" reads true)? [Replay, Spec §FR-006]
- [ ] CHK015 - Are planted keys, the loopback stand-in, 0 USD and "stand-ins never count as real models" stated? [Privacy, Spec §FR-009]
- [ ] CHK016 - Is the dependency on MG-1329 stated, with what can be built before it? [Dependency, Spec §Assumptions, Plan §Summary]
- [ ] CHK017 - Is no resend and no switch after a stop stated? [Privacy, Spec §FR-004]
