# Experiment and Recorded-Data Requirements Checklist: E13 telemetry and stored-attempt mining

**Purpose**: Unit tests for the requirements of a preregistered census experiment over recorded LLM data
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is the preregistered entry named with its id and entry sha256, and is it stated to run unchanged? [Completeness, Spec §Input]
- [x] CHK002 Are the primary metric and every secondary of E13 traced to a requirement? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK003 Are all four outcome classes (support, null, contrary, not_estimable) defined with the condition that yields each? [Gap, Spec §US1, §US2]
- [x] CHK004 Is the divergence note present, naming MG-769 as the only open predecessor and what pass still needs? [Completeness, Spec §Divergence note]
- [x] CHK005 Is the result's evidence path named (result.md under results/E-13)? [Completeness, Spec §Divergence note]

## Requirement Clarity

- [x] CHK006 Is "call class" defined precisely enough that two readers count the same classes? [Clarity, Spec §Key Entities]
- [x] CHK007 Are "cap hit", "refusal" and "malformed reply" defined by the recorded fields they come from? [Ambiguity, Spec §FR-002]
- [x] CHK008 Is "too few records" quantified with a threshold? [Clarity, Spec §US1 AC4]
- [x] CHK009 Is the primary estimate's denominator (calls with a result) stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK010 Is the "no interval, no p" rule consistent between the FRs and the entry's analysis plan? [Consistency, Spec §FR-005]
- [x] CHK011 Are the falsifier conditions in the spec the same as E13's (parity and paper figures)? [Consistency, Spec §US2 AC2, §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 Can every success criterion be measured with a planted corpus of known counts? [Measurability, Spec §SC-001..004]
- [x] CHK013 Do both named tests appear in the success criteria? [Traceability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 Is the behaviour defined when the local recorded sources are absent? [Coverage, Spec §US1 AC3]
- [x] CHK015 Is the behaviour defined when no studio binaries are available for the audit arm? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is the behaviour defined when no paper figures are provided for the comparison? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Are records without a provider or class covered (never dropped)? [Edge Case, Spec §Edge Cases]

## Recorded Data, Privacy and Offline Rules

- [x] CHK018 Is the single-reader rule (R6-220 loader only) a requirement with a detecting test? [Completeness, Spec §FR-001, §US2 AC3]
- [x] CHK019 Are transcript, prompt, reply and request-id exclusions stated? [Completeness, Spec §FR-008]
- [x] CHK020 Are zero provider contact, 0 USD and the model-and-date labelling of recorded figures stated? [Completeness, Spec §Clarifications, §US1]
- [x] CHK021 Is the exclusion rule (only pre-declared technical failures, listed) stated? [Gap]
- [x] CHK022 Is the repair-turn funnel stated as out of scope (E58 part 3)? [Completeness, Spec §Clarifications]

## Dependencies & Assumptions

- [x] CHK023 Is the dependency on the R6-043 audit export and its mock fixture documented? [Dependency, Spec §FR-007]
- [x] CHK024 Is the assumption that dry runs are never of record stated? [Assumption, Spec §Assumptions]
