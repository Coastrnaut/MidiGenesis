# Requirements Review Checklist: evidence.py thin wrapper (MG-964)

**Purpose**: Requirements-quality review of the forwarding verb table, the O9 forms, the removal gate, research
conditions 5 and 10, the 5.3 fields, importers and the oracle, the cli-reference removal, the OK-line rule, inputs,
registration and the build split
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation
is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Is every evidence.py subcommand form enumerated, including the test-only options and the self-test forms? [Completeness, Spec §US1, §Clarifications]
- [x] CHK002 Does every form name exactly one mg_evidence command and owner feature? [Completeness, Spec §Clarifications]
- [x] CHK003 Is the mg_evidence location rule and its failure exit specified? [Completeness, Spec §Clarifications]
- [x] CHK004 Is the cli-reference replacement specified with its exit code, message and the re-pointed guard tests? [Completeness, Spec §FR-003, §US3]
- [x] CHK005 Are behaviour additions of the ported commands that evidence.py never had (for example MG-950's secret-like refusal) named and handled in the comparison? [Gap]

## Requirement Clarity

- [x] CHK006 Is "thin wrapper" bounded by what may remain in evidence.py? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the output form of the forwarded call (no `--json`, bytes passed through) stated? [Clarity, Spec §FR-002]
- [x] CHK008 Is the removal gate a checkable fact? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK009 Do the 5.3 fields match MG-907, MG-952 and MG-961 and the declaration rule for new journal fields? [Consistency, Spec §FR-007]
- [x] CHK010 Is the importer list consistent between the edge cases and the plan's disposition table? [Consistency, Spec §Edge Cases, Plan]
- [x] CHK011 Is the e26/analysis.py rule consistent with MG-948 and with "not edited here"? [Consistency, Spec §Edge Cases]
- [x] CHK012 Are the registration files listed identically in FR-014, SC-005 and the quickstart? [Consistency, Spec §FR-014]

## Acceptance Criteria Quality

- [x] CHK013 Is each SC measurable (count, ratio, bytes or time)? [Measurability, Spec §SC-001..SC-006]
- [x] CHK014 Does the OK-line rule name the planted failing case and FAIL_REGULAR_EXPRESSION? [Acceptance Criteria, Spec §FR-013]

## Scenario Coverage

- [x] CHK015 Are O9 exit codes required per form with exit 1 listed and its reason given? [Coverage, Spec §FR-005]
- [x] CHK016 Are resume, damaged-journal and pause scenarios covered? [Coverage, Spec §US1]
- [x] CHK017 Are cleanroom, release and drift negative scenarios covered on planted inputs? [Coverage, Spec §US2]
- [x] CHK018 Is the missing-counterpart case (verb without an mg_evidence form) covered with an exemption rule? [Edge Case, Spec §Edge Cases]

## Research Conditions

- [x] CHK019 Is condition 10 stated in full (emitter file:line, old defaults kept, exit 5 naming key and file, fix-and-rerun, every old silent default listed)? [Completeness, Spec §FR-008]
- [x] CHK020 Is condition 5 required with a raise-to-record map? [Completeness, Spec §FR-009]

## Inputs, Registration, Build Split

- [x] CHK021 Are inputs restricted to dev, synthetic and planted, excluding `--bin-root`, registered inputs, the holdout and out/? [Coverage, Spec §FR-012]
- [x] CHK022 Is the owner's registration rule quoted with the protected files and hash-pinned Python? [Completeness, Spec §FR-014]
- [x] CHK023 Is the build split stated (registration condition, Qt-free, no network, no tag/upload/release)? [Completeness, Spec §FR-015]
- [x] CHK024 Does the oracle test keep an independent oracle after the slimming? [Coverage, Spec §FR-010]

## Dependencies & Assumptions

- [x] CHK025 Are all predecessor commands and the MG-963 ordering stated? [Dependency, Spec §Assumptions]

## Notes

- Evaluated right after generation; fixes applied to spec/plan before ticking.
