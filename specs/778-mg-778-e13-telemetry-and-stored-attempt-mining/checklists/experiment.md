# Experiment and Recorded-Data Requirements Checklist: E13 telemetry and stored-attempt mining

**Purpose**: Unit tests for the requirements of a preregistered census experiment over recorded LLM data
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Is the preregistered entry named with its id and entry sha256, and is it stated to run unchanged? [Completeness, Spec §Input]
- [ ] CHK002 Are the primary metric and every secondary of E13 traced to a requirement? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK003 Are all four outcome classes (support, null, contrary, not_estimable) defined with the condition that yields each? [Gap, Spec §US1, §US2]
- [ ] CHK004 Is the divergence note present, naming MG-769 as the only open predecessor and what pass still needs? [Completeness, Spec §Divergence note]
- [ ] CHK005 Is the result's evidence path named (result.md under results/E-13)? [Completeness, Spec §Divergence note]

## Requirement Clarity

- [ ] CHK006 Is "call class" defined precisely enough that two readers count the same classes? [Clarity, Spec §Key Entities]
- [ ] CHK007 Are "cap hit", "refusal" and "malformed reply" defined by the recorded fields they come from? [Ambiguity, Spec §FR-002]
- [ ] CHK008 Is "too few records" quantified with a threshold? [Clarity, Spec §US1 AC4]
- [ ] CHK009 Is the primary estimate's denominator (calls with a result) stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK010 Is the "no interval, no p" rule consistent between the FRs and the entry's analysis plan? [Consistency, Spec §FR-005]
- [ ] CHK011 Are the falsifier conditions in the spec the same as E13's (parity and paper figures)? [Consistency, Spec §US2 AC2, §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 Can every success criterion be measured with a planted corpus of known counts? [Measurability, Spec §SC-001..004]
- [ ] CHK013 Do both named tests appear in the success criteria? [Traceability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK014 Is the behaviour defined when the local recorded sources are absent? [Coverage, Spec §US1 AC3]
- [ ] CHK015 Is the behaviour defined when no studio binaries are available for the audit arm? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 Is the behaviour defined when no paper figures are provided for the comparison? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Are records without a provider or class covered (never dropped)? [Edge Case, Spec §Edge Cases]

## Recorded Data, Privacy and Offline Rules

- [ ] CHK018 Is the single-reader rule (R6-220 loader only) a requirement with a detecting test? [Completeness, Spec §FR-001, §US2 AC3]
- [ ] CHK019 Are transcript, prompt, reply and request-id exclusions stated? [Completeness, Spec §FR-008]
- [ ] CHK020 Are zero provider contact, 0 USD and the model-and-date labelling of recorded figures stated? [Completeness, Spec §Clarifications, §US1]
- [ ] CHK021 Is the exclusion rule (only pre-declared technical failures, listed) stated? [Gap]
- [ ] CHK022 Is the repair-turn funnel stated as out of scope (E58 part 3)? [Completeness, Spec §Clarifications]

## Dependencies & Assumptions

- [ ] CHK023 Is the dependency on the R6-043 audit export and its mock fixture documented? [Dependency, Spec §FR-007]
- [ ] CHK024 Is the assumption that dry runs are never of record stated? [Assumption, Spec §Assumptions]
