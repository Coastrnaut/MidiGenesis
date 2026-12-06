# Build Checklist: Critique commands

**Purpose**: Requirement-quality review of MG-731 before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are all three commands (run, list, show) and their parameters named in the requirements? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is "the studio's critique of the same revision" defined precisely enough to compare against? [Clarity, Spec §Clarifications, §FR-002]
- [ ] CHK003 - Are the thresholds reported with the result enumerated (flag threshold, max findings, metric ids)? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are the fields of a stored critique record listed? [Completeness, Spec §FR-006, §Key Entities]

## Offline, no resend, no silent switch

- [ ] CHK005 - Is the offline default for the role critic stated with its refusal code and exit? [Completeness, Spec §FR-004]
- [ ] CHK006 - Is it stated that a provider failure is never resent or sent to another provider? [Completeness, Spec §FR-004, §SC-003]
- [ ] CHK007 - Is the refusal of local and remote providers specified? [Coverage, Spec §Clarifications]
- [ ] CHK008 - Is the handling of consent and budget for mock/replay providers stated? [Gap, Spec §Clarifications]

## Determinism

- [ ] CHK009 - Is byte-identity of the report across runs a measurable criterion? [Measurability, Spec §SC-001]
- [ ] CHK010 - Is the critique id's determinism (under a fixed seed) stated? [Clarity, Spec §Assumptions]

## Privacy of records

- [ ] CHK011 - Is it stated that records hold no transcripts, prompts or credentials? [Completeness, Spec §FR-006, §Assumptions]
- [ ] CHK012 - Is the lifetime of records for an in-memory song (`--input`) specified? [Edge Case, Spec §Clarifications]

## Exit codes and errors

- [ ] CHK013 - Is every error case mapped to a code and exit from the R6-061 table (usage, refusal, provider failure, unknown id, bad revision)? [Consistency, Spec §Edge Cases, §FR-001]
- [ ] CHK014 - Is the empty-song case defined (exit 0 with the critic error, not a failure)? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the conflict between the independent critic and `--provider`/`--role` options resolved? [Consistency, Spec §Edge Cases]

## Scenario coverage

- [ ] CHK016 - Does every user story have Given/When/Then scenarios and a named independent test? [Coverage, Spec §User Scenarios]
- [ ] CHK017 - Is the listening-claim filter of the role critic covered by a scenario? [Coverage, Spec §US2]
- [ ] CHK018 - Is dry-run behaviour (computed, not stored) specified? [Edge Case, Spec §Edge Cases]

## Tests and evidence

- [ ] CHK019 - Are the test names and the ctest line stated exactly? [Traceability, Spec §SC-004]
- [ ] CHK020 - Is the evidence log (the CLI transcript) named? [Traceability, Spec §SC-004]
- [ ] CHK021 - Is the boundary with the later critique verbs (check, counterfactual, consistency) stated? [Scope, Spec §Context]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
