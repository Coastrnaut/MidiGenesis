# Backend Option Checklist: real_validation backend option (MG-1215)

**Purpose**: Requirements-quality review of the backend option, CLI safety, records and API non-regression
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text satisfactory, not that code is done.

## Option validation

- [x] CHK001 - Are the accepted backend values, the default and the refusal code for other values specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is it specified which commands accept `cli` and which refuse it, with the exit code? [Clarity, Spec §FR-002]
- [x] CHK003 - Are the required CLI options and their missing-value errors defined? [Completeness, Spec §FR-003, Edge Cases]
- [x] CHK004 - Are the mock-only test seams and their refusal outside mock runs defined? [Coverage, Spec §Clarifications, Edge Cases]
- [x] CHK005 - Is the valid range of the loop turn budget and the out-of-range result specified? [Clarity, Spec §US3]
- [x] CHK006 - Is the default loop turn budget defined when the option is absent? [Gap resolved, Spec §Clarifications]

## CLI safety (owner rulings)

- [x] CHK007 - Is the rule that the CLI runs only on an explicit `--backend cli` stated (Q2)? [Spec §Owner rulings, FR-001]
- [x] CHK008 - Is the exclusion of API keys, shares and the key ring from CLI runs specified with a code? [Spec §FR-003]
- [x] CHK009 - Is the auth preflight's timing (before any process) and its outcome on an API-key variable defined (Q6)? [Spec §FR-004]
- [x] CHK010 - Are records required to hold no prompt, reply or credential text, hashes only (Q7)? [Spec §FR-009]
- [x] CHK011 - Is recording the isolation flags and variables on every CLI cell required (Q8)? [Spec §FR-009, FR-010]
- [x] CHK012 - Is the separate-arm marking (never pooled) and per-cell CLI version stated (Q5)? [Spec §FR-009, FR-010]
- [x] CHK013 - Is it stated that the CLI is never run to ask for its version? [Spec §Edge Cases, Assumptions]
- [x] CHK014 - Is the bridge subcommand's allowed I/O (no file, process or network beyond the named pipe) stated? [Spec §FR-006, Edge Cases]

## Record completeness

- [x] CHK015 - Is the set of fields of a CLI cell record listed, with the file and schema name? [Spec §FR-009, data-model.md]
- [x] CHK016 - Is the result record's `cli` block defined field by field? [Spec §FR-010, data-model.md]
- [x] CHK017 - Is the backend log line and its wire event defined, including when it is written? [Spec §FR-008]
- [x] CHK018 - Is the loop budget pair (comparable flag and mismatch flag) defined? [Spec §FR-007, US3]
- [x] CHK019 - Are mock labels required on every record of a fake run? [Spec §FR-011]

## API non-regression and scope

- [x] CHK020 - Is the API path's unchanged behaviour specified, naming the only added fields? [Spec §FR-012]
- [x] CHK021 - Are bench and production on the CLI explicitly out of scope? [Spec §Assumptions, FR-002]
- [x] CHK022 - Are the dependencies on groups A and B and the boundary with group D documented? [Spec §Assumptions]
- [x] CHK023 - Is each user story's acceptance written as Given/When/Then? [Spec §User Scenarios]
- [x] CHK024 - Are the success criteria measurable counts or percentages? [Spec §SC-001..004]

## Notes

- Reviewed by the feature agent against spec, plan and contracts on 2026-12-11; all items met.
