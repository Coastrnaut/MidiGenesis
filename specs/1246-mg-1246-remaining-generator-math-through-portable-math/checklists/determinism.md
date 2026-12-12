# Determinism and Test Coverage Checklist: Remaining generator math through portable_math

**Purpose**: Unit tests for the requirements of MG-1246 (determinism, census, governance check)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 Are all function names covered by the rule listed explicitly (sin, cos, tan, log, log2, log10, sqrt)? [Completeness, Spec §FR-001]
- [ ] CHK002 Are both scanned folders and the scanned file types named? [Completeness, Spec §FR-003, contracts/portable-math-calls.md]
- [ ] CHK003 Are the X8 census inputs (presets, seeds, command, table path) fully specified? [Completeness, Spec §Clarifications]
- [ ] CHK004 Is the behaviour defined when a converted call moves a Windows hash? [Completeness, Spec §FR-005, Clarifications]

## Requirement Clarity

- [ ] CHK005 Is "direct call" defined precisely enough to separate calls from words such as `sinc`, `logistic` or comments? [Clarity, Spec §Edge Cases, contracts]
- [ ] CHK006 Is the accuracy/determinism promise of the new log2 and sqrt stated (exact powers of two; correctly rounded sqrt)? [Clarity, Spec §FR-002, research.md]

## Requirement Consistency

- [ ] CHK007 Are the acceptance names (sin/cos/log/sqrt) consistent with the wider rule (tan/log2/log10 added) without contradiction? [Consistency, Spec §FR-001, §SC-001]
- [ ] CHK008 Is the exp/pow exclusion stated the same way in spec, research and contract? [Consistency, Spec §Edge Cases, Assumptions]

## Acceptance Criteria Quality

- [ ] CHK009 Are the success criteria countable (0 calls, 132 + 9 outputs, 0 changed hashes)? [Measurability, Spec §SC-001..003]
- [ ] CHK010 Is the negative (planted) case for the governance check defined with its expected finding count? [Measurability, Spec §US2, §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK011 Is the cross-platform evidence path (CI on the pushed branch) and its pass line named? [Coverage, Spec §Assumptions, contracts]
- [ ] CHK012 Is the Qt-free core constraint stated? [Coverage, Spec §FR-006]
- [ ] CHK013 Is the handling of frozen evidence and registration files stated (never rewritten)? [Coverage, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
