# Test Validity Checklist: MG-4875

**Purpose**: Review that the test fix keeps the requirement and its evidence, before analyze.
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means an outside reader found the requirement written well enough.

## Requirement Consistency

- [x] CHK001 Is it stated that the final "a killed start had stored its run" check is unchanged, so a product that never stores before a kill still fails? [Consistency, Spec §FR-003, §Story 1 scenario 2]
- [x] CHK002 Are the other final checks (chain intact, finished or named unfinished, run 1's log, reference answer) listed as unchanged? [Completeness, Spec §FR-003]

## Bounds

- [x] CHK003 Is the number of extra starts bounded (40) and the kill points named (3 to 6)? [Clarity, Spec §FR-001]
- [x] CHK004 Is the total within the test's time limit stated (at most 52 starts, 900 s)? [Measurability, Spec §SC-002, §Edge Cases] (open again 2026-12-26 for the outside reader's second look: the Edge Cases line now says "should end within its time limit" instead of "always ends", as the closeout read of 2026-12-26 asked) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": spec.md:47 (900 s) and SC-002 (52 starts))

## Evidence

- [x] CHK005 Is it stated that a failing run's work folder and printed lines are kept (AC-2)? [Completeness, Spec §FR-004, §Story 1 scenario 3]
- [x] CHK006 Does each start keep its own kill folder, so none overwrites another? [Completeness, Spec §FR-002]
- [x] CHK007 Is the cause supported by measured evidence (counts per load, the single failing check, the same text on three platforms)? [Assumption, Spec §Background, research R1]

## Acceptance

- [x] CHK008 Is the pass criterion measurable (0 of at least 192 under 48 copies; gate under -j 24)? [Measurability, Spec §SC-001]
