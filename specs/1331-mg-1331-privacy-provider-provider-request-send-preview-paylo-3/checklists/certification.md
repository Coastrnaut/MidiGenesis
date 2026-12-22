# Certification Checklist: MG-1331

**Purpose**: Unit tests for the requirements on pin certification, the two stop reasons, replay and the bypass proof
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is the rule for "pin held" stated for every reply kind (the pin, another model, no model)? [Completeness, Spec §FR-002] (met: FR-002 covers the pin, another model (pin not held) and no model; FR-003 the stops)
- [x] CHK002 - Is the treatment of failed calls (no answer) stated? [Completeness, Gap] (met: FR-002: a failed call keeps today's record and reads "not reported", never "held")
- [x] CHK003 - Are both stop reasons named with their codes? [Completeness, Spec §FR-003] (met: FR-003 names connect.served_model_mismatch and connect.served_model_not_reported)

## Requirement Clarity

- [x] CHK004 - Is "exactly equal" defined (no alias or prefix match)? [Clarity, Spec §FR-002] (met: FR-002 "no alias or prefix match" added at checklist review)
- [x] CHK005 - Is "fresh process" defined in testable terms? [Clarity, Spec §FR-005, §Assumptions] (met: FR-005 and Assumptions (a new connect flow and session; nothing read back))
- [x] CHK006 - Are the bypass forms listed concretely, with a minimum count? [Clarity, Spec §Clarifications Q4, §SC-003] (met: Clarifications Q4 lists six forms; SC-003 says at least 6)

## Requirement Consistency

- [x] CHK007 - Does FR-001 (the list check certifies nothing) agree with the connect's existing "Connected" text? [Consistency, Spec §FR-001, §Clarifications Q2] (met: FR-001 and Clarifications Q2 (Connected text is the list check; certification only on records))
- [x] CHK008 - Do the two stop codes agree with MG-1329's single code, with the conflict stated? [Consistency, Spec §Assumptions, Plan §Summary B] (met: MG-1329 has the same two codes since the lead's ruling; Clarifications on part B)
- [x] CHK009 - Is "already on main" for AC-2 consistent with FR-007 (no new product behaviour for the grant and one-call proof)? [Consistency, Spec §Already on main, §FR-007] (met: Already-on-main note and FR-007 (proof only; the bypass plant is the new part))

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..SC-004 countable with stand-ins? [Measurability, Spec §SC-001..004] (met: SC-001..SC-004 counts with scripted stand-ins)
- [x] CHK011 - Are the three planted pin faults and the bypass plant each tied to a scenario? [Measurability, Spec §US1 scenario 5, §US2 scenario 4] (met: US1 scenario 5 (three pin faults) and US2 scenario 4 (always-accept rule))

## Scenario and Edge Coverage

- [x] CHK012 - Are a missing ring key, a malformed label, a pin not listed, a later mismatch, no pin and an unreachable server covered? [Coverage, Spec §Edge Cases] (met: Edge Cases list all six)
- [x] CHK013 - Is the case of a platform where no bypass form resolves to the stand-in addressed? [Coverage, Gap, Plan §Design C] (met: Edge case added at checklist review: no form resolves, the proof fails and names the platform)

## Replay, Privacy and Dependencies

- [x] CHK014 - Is it stated that stored records replay unchanged (fields read as written; absent "model reported" reads true)? [Replay, Spec §FR-006] (met: FR-006 (old records read as written; absent model reported reads as reported))
- [x] CHK015 - Are planted keys, the loopback stand-in, 0 USD and "stand-ins never count as real models" stated? [Privacy, Spec §FR-009] (met: FR-009)
- [x] CHK016 - Is the dependency on MG-1329 stated, with what can be built before it? [Dependency, Spec §Assumptions, Plan §Summary] (met: Assumptions rewritten at checklist review: what needs MG-1329 and what does not)
- [x] CHK017 - Is no resend and no switch after a stop stated? [Privacy, Spec §FR-004] (met: FR-004)
