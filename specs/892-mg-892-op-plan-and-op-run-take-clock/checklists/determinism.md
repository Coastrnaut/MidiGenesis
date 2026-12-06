# Determinism and Refusal Requirements Checklist: `op plan` and `op run` take `--clock`

**Purpose**: Requirements-quality review of the clock option (determinism of outputs, refusal before side effects,
unchanged default behaviour)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfies the item; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is the accepted clock format specified exactly, including fractional seconds and the time zone? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all wall-clock fields the runner writes named, so "follow the clock" can be checked? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the error code and the exit code for an invalid clock specified? [Completeness, Spec §FR-003]
- [ ] CHK004 Is the guide change specified for both the Verbs and the Templates tables? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 Is "no process started" defined to include not creating a session and not appending to a transcript? [Clarity, Spec §FR-003]
- [ ] CHK006 Is "byte-identical twice" tied to named artifacts (plan, runner files, transcript) and to how the two sessions differ (folder only)? [Clarity, Spec §US1]
- [ ] CHK007 Is "a real calendar date" stated, so syntactically shaped but impossible dates are refused? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK008 Is the relation between the plan's clock and the run's clock stated without contradiction between Edge Cases, Clarifications and Key Entities? [Consistency]
- [ ] CHK009 Is the format consistent with the studio host's `--clock` used by `op studio`? [Consistency, Spec §FR-001]

## Scenario and Edge Case Coverage

- [ ] CHK010 Is the missing-value case (`--clock` with no value) covered with its exit code? [Edge Case]
- [ ] CHK011 Is the behaviour without the option specified as unchanged, with a test that proves it? [Coverage, Spec §FR-004, §US3]
- [ ] CHK012 Is the replay outcome for a pinned session specified? [Coverage, Spec §US1]

## Non-Functional and Assumptions

- [ ] CHK013 Is the offline, no-budget nature of the test stated? [Assumption]
- [ ] CHK014 Is the reliance on anchored paths for cross-folder identity stated as an assumption? [Assumption]
- [ ] CHK015 Is the clock's status as a non-secret argument (recorded in argv) stated? [Security]

## Traceability

- [ ] CHK016 Are the acceptance's terms "drafts" and "records" mapped to named artifacts (plan draft, runner records, transcript child records)? [Clarity, Gap, Spec §Key Entities]
