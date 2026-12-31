# Song Cost Checklist: honesty of the figures (MG-4019)

**Purpose**: Are the requirements on divisors, unknown figures, mock runs and possibly charged requests complete and clear?
**Created**: 2026-12-31
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader found the requirement well written. The writer leaves the boxes open.

## Divisors

- [ ] CHK001 Is "attempted song" defined, including songs whose only attempt was refused before sending? [Clarity, Spec §Clarifications]
- [ ] CHK002 Is "accepted song" bound to one rule, with and without picks? [Consistency, Spec §FR-002, §FR-003]
- [ ] CHK003 Is it specified what stands in place of a figure when the divisor is 0? [Edge Case, Spec §FR-003]
- [ ] CHK004 Does the spec say that local attempts count in every figure, and what "local" means? [Completeness, Spec §FR-004, §Assumptions]

## Unknown cost and time

- [ ] CHK005 Are "at least" and "at most" defined for a song and for each total? [Clarity, Spec §FR-002, §Edge Cases]
- [ ] CHK006 Is a missing time defined for no end, a lost folder and a clock that went backwards? [Coverage, Spec §Edge Cases]
- [ ] CHK007 Is the percentile rule exact enough for one answer key? [Measurability, Spec §Clarifications]
- [ ] CHK008 Is it specified how an accepted song with one missing time enters the times of the songs? [Coverage, Spec §User Story 2]

## Outcome of the planned songs

- [ ] CHK009 Does every state that a song can have lead to exactly one of the six groups? [Completeness, Spec §FR-007, data-model.md]
- [ ] CHK010 Is it clear when a failed request may be called "not sent"? [Clarity, Spec §FR-008]
- [ ] CHK011 Are earlier requests that may have been charged required to stay visible? [Coverage, Spec §User Story 3]
- [ ] CHK012 Is the limit of "kept" stated: stored whole, chart not checked? [Clarity, Spec §Clarifications]
- [ ] CHK013 Are the requirements for a mock run the same for costs and for the share? [Consistency, Spec §FR-007, §FR-010]

## Safety

- [ ] CHK014 Is "read only" measurable? [Measurability, Spec §FR-009, §SC-004]
- [ ] CHK015 Is it stated which contents of the records must never be shown? [Completeness, Spec §FR-009]
- [ ] CHK016 Are the refusals and their exit code the same as in the sister report? [Consistency, Spec §FR-001]
