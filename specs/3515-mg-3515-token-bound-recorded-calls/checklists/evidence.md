# Evidence Requirements Checklist: MG-3515

**Purpose**: Requirements quality for the token-bound summary
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is every summary field listed with its exact meaning? [Completeness, Spec §FR-001]
- [x] CHK002 - Is "every recorded billed call" made checkable (how completeness is proven)? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the ordering of the no-usage ids defined? [Clarity, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is "share over the bound" defined with numerator, denominator and rounding? [Clarity, Spec §FR-001]
- [x] CHK005 - Is "over the bound" tied to MG-1153's definition? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK006 - Do the edge cases about failing and all-excluded files agree with FR-005 on when the summary is written? [Consistency]
- [x] CHK007 - Is MG-1153's unchanged output stated as a requirement, with the test that guards it? [Consistency, Spec §FR-004, §SC-004]

## Acceptance Criteria Quality

- [x] CHK008 - Are the SC numbers derivable from a described planted file (6 calls, 1 over, 2 without usage)? [Measurability, Spec §SC-001]

## Non-Functional

- [x] CHK009 - Is the no-send / local-files-only rule stated and is the forbidden-path refusal extended to the new output? [Security, Spec §FR-006, Gap]
- [x] CHK010 - Is the summary's determinism (byte-identical reruns) required? [Spec §Clarifications]
