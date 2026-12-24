# Verdict Display Requirements Checklist: The studio window shows the reasoning-setting verdict

**Purpose**: Requirements-quality review of the verdict wordings, the never-a-pass rule, the core match, privacy and
placement of MG-3943
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text to meet the item; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Is a wording specified for each core verdict (honoured, ignored, unknown) and for no verdict? [Completeness, Spec §US1, §US2, §FR-002] (reader ae11, 2026-12-23: right)
- [x] CHK002 - Is the wording specified for every setting value, including thinking off and a future value? [Completeness, Spec §Clarifications, §Edge Cases] (reader ae11, 2026-12-23: right)
- [x] CHK003 - Is the line before any call specified? [Completeness, Spec §FR-005] (reader ae11, 2026-12-23: right)
- [x] CHK004 - Is the case of a verdict without a breakdown (a record read back from a file) specified? [Gap fixed, Spec §FR-009] (reader ae11, 2026-12-23: right)

## Requirement Clarity

- [x] CHK005 - Is it clear which call the line describes when several were made? [Clarity, Spec §Clarifications] (reader ae11, 2026-12-23: right)
- [x] CHK006 - Is it clear that the verdict word is the record's and never recomputed by the window? [Clarity, Spec §FR-002, §US3] (reader ae11, 2026-12-23: right)
- [x] CHK007 - Is "unknown with a reported 0" given its own wording so it cannot read as a pass? [Clarity, Spec §FR-004] (reader ae11, 2026-12-23: right)

## Requirement Consistency

- [x] CHK008 - Do the spec scenarios, the data model's wording table and the contract give the same texts? [Consistency, data-model.md, contracts/verdict-line.md] (reader ae11, 2026-12-23: right)
- [x] CHK009 - Is the placement the same in the spec and the contract (directly under "Last status check")? [Consistency, Spec §FR-001] (reader ae11, 2026-12-23: right)

## Scenario and Edge Case Coverage

- [x] CHK010 - Are failed calls covered, both after a reply and refused before the audit? [Coverage, Spec §Edge Cases] (reader ae11, 2026-12-23: right)
- [x] CHK011 - Is the full set of 15 setting-and-report combinations required, with a measurable outcome? [Coverage, Spec §SC-001] (reader ae11, 2026-12-23: right)

## Non-Functional (Never a Pass, Privacy, Accessibility)

- [x] CHK012 - Is it stated that no verdict and an unknown verdict never read as honoured? [Safety, Spec §US2, §SC-001] (reader ae11, 2026-12-23: right)
- [x] CHK013 - Is it stated that the line holds no reasoning, prompt or answer text, key or credential? [Privacy, Spec §FR-007] (reader ae11, 2026-12-23: right)
- [x] CHK014 - Is it stated that showing the line makes no request? [Privacy, Spec §FR-008] (reader ae11, 2026-12-23: right)
- [x] CHK015 - Are the accessible name and text-not-colour rule specified? [Accessibility, Spec §FR-006] (reader ae11, 2026-12-23: right)

## Dependencies and Assumptions

- [x] CHK016 - Is the reading of "the open song" as the window's current session, and the workspace audit having no verdict field, documented? [Assumption, Spec §Assumptions, research.md R1] (reader ae11, 2026-12-23: right)

## Notes

- Reviewed 2026-12-22 against spec, plan, data model and contract. Fixes made during review: FR-009 and its data-model
  row for a verdict without a breakdown (CHK004); edge case for a call refused before the audit (CHK010).
