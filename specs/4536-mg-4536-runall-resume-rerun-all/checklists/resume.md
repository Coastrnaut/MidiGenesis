# Resume Requirements Quality Checklist: run-all --resume of a --rerun-all run

**Purpose**: Unit tests for the requirements of MG-4536 (recovery after a stopped run)
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means an independent reader judged the requirement wording; it does not mean the work is done. Every
box is left open for that reader (lead, 2026-12-23).

## Requirement Completeness

- [ ] CHK001 - Is the source of the full-rerun choice on resume named exactly (file and field)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is "finished entry" defined in terms an operator can check in the run folder? [Clarity, Spec §FR-002]
- [ ] CHK003 - Is the value used for a plan.json without the field stated? [Completeness, Spec §FR-004, Edge Cases]
- [ ] CHK004 - Are the exit code and refusal code for an unreadable choice both specified? [Completeness, Spec §FR-004]
- [ ] CHK005 - Is the point before which a refusal must happen stated (what may and may not be touched)? [Clarity, Spec §FR-004, Clarifications]
- [ ] CHK006 - Is the summary field that reports the choice named? [Completeness, Spec §FR-003]

## Requirement Consistency

- [ ] CHK007 - Do FR-004 and FR-005 agree on which plan differences are refused and which re-run? [Consistency, Spec §FR-004, §FR-005]
- [ ] CHK008 - Is the kept MG-971 registry-change behaviour consistent between Story 2 scenario 3, FR-005 and SC-004? [Consistency]
- [ ] CHK009 - Is the unchanged `--resume --rerun-all` usage error consistent with the edge case and FR-006? [Consistency, Spec §FR-006]
- [ ] CHK010 - Does the lead's request for a refused "changed plan" resume match the recorded decision in Assumptions? [Conflict, Spec §Assumptions]

## Scenario Coverage

- [ ] CHK011 - Are primary (rerun-all resumed), alternate (ordinary run resumed) and exception (unreadable plan) flows all specified? [Coverage, Spec §User Stories]
- [ ] CHK012 - Is a second stop and resume of the same folder addressed? [Coverage, Edge Cases]
- [ ] CHK013 - Is the treatment of entries that were started but not finished at the stop specified? [Coverage, Spec §US1]
- [ ] CHK014 - Is the handling of leftover `.tmp` files on resume and on refusal specified? [Coverage, Edge Cases, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK015 - Can "same files" be checked objectively (sha256 per file)? [Measurability, Spec §SC-001]
- [ ] CHK016 - Is the stop point of the acceptance test defined so that exactly one entry is finished? [Clarity, Clarifications]
- [ ] CHK017 - Does SC-003 name what the planted fault restores and which checks must fail? [Measurability, Spec §SC-003]
- [ ] CHK018 - Is "deletes nothing" for the refusal expressed as a countable outcome? [Measurability, Spec §SC-002]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK019 - Is it stated that the test uses only planted entries, offline, with no provider and no registered entry? [Assumption, Spec §Assumptions]
- [ ] CHK020 - Is the dependency on the test pause point documented as test-only? [Dependency, Spec §Assumptions]
- [ ] CHK021 - Is the effect on run folders written before this change stated? [Assumption, Spec §Assumptions]

## Notes

- Readers judge each box against spec.md, plan.md and contracts/run-all-resume.md.
