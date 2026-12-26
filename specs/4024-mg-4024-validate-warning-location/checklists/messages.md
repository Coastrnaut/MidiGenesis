# Messages Checklist: the place of a warning (MG-4024)

**Purpose**: Judge whether the requirements for the place are complete, clear and testable

**Created**: 2026-12-25

**Feature**: [spec.md](../spec.md)

**Ownership**: A reviewer other than the writer ticks these boxes. `[x]` means that the requirement is well written, not that the work is done.

## Clarity

- [x] CHK001 Are bar and tick defined so that two readers get the same number? [Clarity, Spec §Background]
- [x] CHK002 Is it clear which place is given for a construct that is used several times? [Clarity, Spec §FR-004]
- [x] CHK003 Are the four reasons distinct, and does each missing value have one? [Completeness, Spec §FR-003]

## Coverage

- [x] CHK004 Are pickup, metre change, hidden constructs and plans with errors addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK005 Are both output forms and both programs that show them covered? [Coverage, Spec §FR-005]
- [x] CHK006 Is it stated what holds for errors and notes? [Completeness, Spec §Edge Cases]

## Limits

- [x] CHK007 Is the border to MG-4575 clear enough that no message belongs to both? [Consistency, Spec §Border to MG-4575]
- [x] CHK008 Is it stated that the text sent to an AI does not change? [Completeness, Spec §FR-006]
- [x] CHK009 Is each visible new wording listed for the owner? [Completeness, Spec §Visible wording]

## Proof

- [x] CHK010 Does each acceptance point name a planted fault? [Measurability, Spec §Acceptance points]
- [x] CHK011 Can "every warning" be measured, also for warnings that are added later? [Measurability, Spec §FR-008]

## Added 2026-12-25, after research's reading

- [x] CHK012 Is it stated which bar counts when the message and the construct point to different bars? [Clarity, Spec §FR-009]
- [x] CHK013 Are the reasons for a missing bar and for a missing line kept apart? [Clarity, Spec §FR-003]
- [x] CHK014 Are all ways to check a plan listed, and the ones left out named? [Coverage, Spec §FR-001, §Assumptions]
- [x] CHK015 Can "every warning code" be met, with codes that a plan check can't give set apart? [Measurability, Spec §FR-008, §SC-001]
- [x] CHK016 Is it stated what strict readers of the published answers see? [Completeness, Spec §Story 3]

## Added 2026-12-25, after the second reading

- [x] CHK017 Is it stated whose bar a message means when it counts the bars of a theme or a harmony? [Clarity, Spec §FR-009]
- [x] CHK018 Does each case without a line have a reason, also for a plan written as text? [Completeness, Spec §FR-003]
- [x] CHK019 Is it clear which severity decides what counts as a warning? [Clarity, Spec §FR-008]
- [x] CHK020 Can MG-4560 and MG-4569 join before or after this feature without a red test? [Dependency, Spec §Assumptions]
