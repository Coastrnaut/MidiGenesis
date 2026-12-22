# Diagnostics Requirements Quality Checklist: MG-2695

**Purpose**: Validate the message-quality requirements before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Is every code whose message changes listed by name? [Completeness, Spec §User Story 2, FR-002]
- [ ] CHK002 Are the parts of a diagnostic that must not change (code, severity, stage, locator, hint, count) stated? [Completeness, Spec §FR-003, Clarifications]
- [ ] CHK003 Are both generated goldens that change named, with the command that regenerates each? [Completeness, Spec §FR-005, Plan]
- [ ] CHK004 Is a planted fault defined for each of the three feature tests? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 Is "names the offending text" defined by a measurable rule (census Q3 substring)? [Clarity, Spec §SC-001]
- [ ] CHK006 Is "as written" defined for both the text and the JSON form? [Clarity, Spec §Clarifications]
- [ ] CHK007 Are the length caps for long words, unterminated strings and JSON values given as numbers? [Clarity, Spec §Edge Cases, Research R2]

## Requirement Consistency

- [ ] CHK008 Do the edge-case caps in the spec agree with the research decisions and the contract? [Consistency, Spec §Edge Cases, Research R2]
- [ ] CHK009 Does the fix-it parity requirement agree with the message format in the contract (first quote = stored scale)? [Consistency, Spec §FR-004, contracts/messages.md]
- [ ] CHK010 Is the "seeds unchanged" rule consistent with SC-001's target? [Consistency, Spec §Clarifications, SC-001]

## Acceptance Criteria Quality

- [ ] CHK011 Are SC-001..SC-004 objectively measurable from the census and test output? [Measurability, Spec §SC]
- [ ] CHK012 Is the before value of each changed Q3 rate recorded so the change can be reported? [Measurability, Spec §SC-001, SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are KEY, SCALE and MODULATE sources of unknown_scale all covered? [Coverage, Spec §FR-001]
- [ ] CHK014 Are non-ASCII, very long words and multi-track exhaustion edge cases specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 Is the already-met AC-3 scoped as proof only, with no new behaviour? [Coverage, Spec §User Story 3]

## Non-Functional and Dependencies

- [ ] CHK016 Are Qt-free core, offline and byte-identical corpus/formatter constraints stated? [Non-Functional, Spec §FR-006, Assumptions]
- [ ] CHK017 Is the dependency on the passed MG-735 census and MG-1401 emission documented? [Dependency, Spec §Input, User Story 3]
