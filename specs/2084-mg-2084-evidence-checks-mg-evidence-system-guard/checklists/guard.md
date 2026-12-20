# Guard Requirements Quality Checklist: MG-2084

**Purpose**: Unit tests for the requirements of the run-all sealed/paid closure guard
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are both terms "sealed" and "paid" defined by exact record values rather than by description? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Is the closure defined for both the `--only` case and the all-entries case, including transitive dependencies? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the source of the status records (default file and override option) specified? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the refusal exit code, error codes and message contents specified? [Completeness, Spec §FR-003, data-model]
- [ ] CHK005 - Is the single-entry behaviour for the entry itself and for its dependencies both specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK006 - Is "before any sub-run" made precise as a point before any file is written and any entry started, including resume? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK007 - Is "reading only status records" made precise by naming what is not read (run folders, manifests, holdout)? [Clarity, Spec §FR-004]
- [ ] CHK008 - Is the order of the two refusal codes defined when both kinds are present? [Clarity, Spec §US2 scenario 3]

## Requirement Consistency

- [ ] CHK009 - Is the "no override" rule consistent between the spec, the contract and the ledger's "unsealing stays an owner decision"? [Consistency, Spec §FR-006, contracts/cli.md]
- [ ] CHK010 - Are the default-file-missing rule in Clarifications and the Edge Cases consistent? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 - Can "nothing written" be measured objectively (output folder absent after refusal)? [Measurability, Spec §SC-001]
- [ ] CHK012 - Does every user story have Given/When/Then scenarios? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are malformed record cases (no entries list, missing id, non-numeric spend, conflicting duplicate) addressed? [Edge Case, Spec §FR-007, data-model]
- [ ] CHK014 - Is the dry-run case addressed? [Edge Case, Spec Edge Cases]
- [ ] CHK015 - Is a closure entry without a status record addressed? [Edge Case]
- [ ] CHK016 - Is the unchanged behaviour for a guard pass stated (byte-identical outputs)? [Coverage, Spec §FR-008]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK017 - Are holdout safety and synthetic-only testing stated? [Security, Spec Assumptions, §SC-003]
- [ ] CHK018 - Is the assumption about how paid runs are recorded, and the current E43/E63 record state, documented? [Assumption, research.md]
