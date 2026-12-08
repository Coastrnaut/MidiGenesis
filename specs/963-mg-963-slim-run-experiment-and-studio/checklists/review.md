# Requirements Review Checklist: Slim run_experiment.py and studio.py (MG-963)

**Purpose**: Requirements-quality review of the slim wrappers, the O9 forms, the removal gate, research conditions 5
and 10, the 5.3 fields, importer dispositions, the OK-line rule, inputs, registration and the build split
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation
is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Is every command-line form of run_experiment.py enumerated, including `deviations` and `deviation-summary`? [Completeness, Spec §FR-001]
- [x] CHK002 Are all nine operator verbs named as forwarded, plus the kept `client-api` form? [Completeness, Spec §FR-003]
- [x] CHK003 Are the Context methods that stay listed by name? [Completeness, Spec §FR-002]
- [x] CHK004 Is the mg_evidence location rule and its failure exit specified for both files? [Completeness, Spec §Clarifications]
- [x] CHK005 Is the moved-function list with C++ owners fixed for both files? [Completeness, Spec §FR-012]
- [x] CHK006 Is "logic site" defined or referenced to its defining feature (MG-961)? [Gap, Spec §FR-011]

## Requirement Clarity

- [x] CHK007 Is the removal gate stated as a checkable fact (report `complete` plus path-map commit)? [Clarity, Spec §FR-004]
- [x] CHK008 Is the client region bounded by named markers rather than line numbers? [Clarity, Spec §FR-003]
- [x] CHK009 Is the timing bound quantified with its noise floor? [Clarity, Spec §SC-006]
- [x] CHK010 Is "forwarding stub" distinguished from a remaining definition in the duplicate check? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK011 Do the deviations-subcommand decision and the moved list agree (names leave the list when kept)? [Consistency, Spec §Clarifications]
- [x] CHK012 Is the evidence.py import of runner helpers consistent between the edge cases and the importer table? [Consistency, Spec §Edge Cases, Plan]
- [x] CHK013 Is RUNNER_VERSION's location rule consistent with freeze.py staying unedited? [Consistency, Spec §FR-015, §Edge Cases]
- [x] CHK014 Do the 5.3 fields match MG-907, MG-952 and MG-961 declarations? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK015 Does every SC have a measurable count or ratio? [Measurability, Spec §SC-001..SC-006]
- [x] CHK016 Does the OK-line rule for both new tests name the planted failing case and FAIL_REGULAR_EXPRESSION? [Acceptance Criteria, Spec §FR-012, §FR-013]

## Scenario Coverage

- [x] CHK017 Are the O9 exit codes 0, 2, 3, 5, 7 required per form, with exit 1 listed and its reason given? [Coverage, Spec §FR-005]
- [x] CHK018 Are the O2/O3/O4/O10 refusal and verdict scenarios required old vs new? [Coverage, Spec §FR-006]
- [x] CHK019 Is the secret-like refusal scenario covered after forwarding? [Coverage, Spec §US2]
- [x] CHK020 Is the function-with-no-C++-home case covered with an exemption rule? [Edge Case, Spec §Edge Cases]

## Research Conditions

- [x] CHK021 Is condition 10 stated in full (emitter file:line, old defaults kept, exit 5 naming key and file, fix-and-rerun, every old silent default listed)? [Completeness, Spec §FR-008]
- [x] CHK022 Is condition 5 required with a raise-to-record map for each raise class? [Completeness, Spec §FR-009]

## Non-Functional, Inputs and Registration

- [x] CHK023 Are inputs restricted to dev, synthetic and planted, with `--bin-root`, registered inputs, the holdout and out/ excluded? [Coverage, Spec §FR-014]
- [x] CHK024 Is the registration rule ("dont touch the experiment regrestration") stated with the protected files and hash-pinned Python? [Completeness, Spec §FR-015]
- [x] CHK025 Is the build split stated (checks need no target; runner_slim only where midigenesis_ws and mg_evidence exist; Qt-free, no network)? [Completeness, Spec §FR-016]

## Dependencies & Assumptions

- [x] CHK026 Are the predecessor features and the possible earlier importer conversions (HA-HC) named? [Dependency, Spec §Assumptions]
- [x] CHK027 Is the split proposal and its part boundary stated? [Assumption, Spec §Clarifications]

## Refinement 2026-12-08

- [x] CHK028 Is the removal gate restated consistently in Clarifications, FR-004 and the plan summary (MG-962 removal gate for removal, `complete` for recording)? [Consistency, Spec §FR-004, Plan]
- [x] CHK029 Is the deviations forwarding target named with its arguments, and is the moved list consistent with it? [Consistency, Spec §Clarifications 2026-12-08, §FR-012]
- [x] CHK030 Is the importer disposition order (oracle export for old tests, Context kept, exemption otherwise) stated with the rule that a name leaves only with all its importers? [Completeness, Spec §FR-010, Clarifications 2026-12-08]
- [x] CHK031 Is the absent-mg_evidence contract of the entry form given with its exit code and message? [Clarity, Spec §Clarifications 2026-12-08]

## Notes

- Evaluated right after generation; fixes applied to spec/plan before ticking.
- Review 2026-12-08 (slot-1 group agent): 31/31 met. CHK007 re-read: the gate is now MG-962's removal gate (rows,
  hex path-map commit, passing check), still a checkable fact; CHK011 re-read: the deviation names stay on the moved
  list because the commands exist. tasks.md T001 is rewritten in the tasks step to the new gate.
