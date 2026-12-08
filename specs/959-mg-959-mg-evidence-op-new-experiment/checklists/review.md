# Review Checklist: `op new-experiment` and `op freeze` (MG-959)

**Purpose**: Requirements-quality review of scaffold byte identity, the freeze refusals and lock (row O1), the lint seam split (row O5, MG-959b), the skill (row O9), inputs 5.1, rule 5.3, registration safety and the OK-line rule
**Created**: 2026-12-08
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

## Requirement Completeness

- [ ] CHK001 Are all scaffold files named, with their content source (PREREG_FIELDS, RUN_TEMPLATE, the empty fixture list) and the printed fields? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the line-end form of the written files stated (studio.py writes them in text mode: CRLF on Windows)? [Gap, Spec §FR-001, research.md]
- [ ] CHK003 Is the experiments folder location under the root defined, with the default root? [Clarity, Spec §Key Entities, Clarifications]
- [ ] CHK004 Is the rule for reading a preregistration field (the `- **Field**: value` line, value trimmed, empty means missing) stated? [Gap, Spec §FR-003]
- [ ] CHK005 Are the lock fields and its byte form (indented, sorted keys, final newline) specified? [Completeness, Spec §FR-003, Key Entities]
- [ ] CHK006 Is the fixture check defined (paths relative to the root, a missing file or a different sha256 refused)? [Clarity, Spec §FR-003, Edge Cases]

## Refusals

- [ ] CHK007 Is the refusal order of `op freeze` given with each exit and code? [Completeness, Spec §FR-003]
- [ ] CHK008 Is it stated that the refusal messages equal studio.py's, not only the codes? [Clarity, Spec §US2 scenario 1]
- [ ] CHK009 Are the name rule and the existing-experiment refusal stated with "nothing written"? [Clarity, Spec §FR-002, US1 scenario 2]
- [ ] CHK010 Is the behaviour for a fixture entry with no `path` key defined? [Edge Case, Gap]

## Lint Seam (MG-959b split)

- [ ] CHK011 Is the split to MG-959b recorded with its lead decision and the gate rule (recorded only with both parts)? [Traceability, Spec §Input, FR-004]
- [ ] CHK012 Is the seam's output before MG-959b defined (empty list) and limited to lint-free test drafts? [Clarity, Clarifications, Assumptions]
- [ ] CHK013 Is it stated that the lint never refuses? [Clarity, Spec §Edge Cases]

## Equivalence and Safety (rows O1, O9, inputs 5.1, rule 5.3)

- [ ] CHK014 Is the mapping of row O1's planted cases to `op freeze`'s own checks justified, and are the registration freeze cases assigned to MG-914? [Consistency, Clarifications, Assumptions]
- [ ] CHK015 Are the allowed inputs limited to synthetic roots and planted copies, excluding registered entries, frozen.json, the holdout, its backup and the sealed briefs? [Coverage, Spec §FR-006]
- [ ] CHK016 Is it stated that the tool never writes the experiment registration? [Completeness, Spec §FR-008]
- [ ] CHK017 Does the path map declare the code-identity fields (none)? [Traceability, Spec §FR-006, plan.md]
- [ ] CHK018 Is the skill change specified with the exact commands and the build folder it names? [Clarity, Spec §FR-005, Clarifications]
- [ ] CHK019 Is the add-only property defined measurably (the first experiment's files and lock byte-unchanged)? [Measurability, Spec §US2 scenario 3]

## Acceptance Criteria and OK Line

- [ ] CHK020 Is the OK-line rule stated with a required planted failing case? [Measurability, Spec §FR-007]
- [ ] CHK021 Is each success criterion tied to a named test? [Traceability, Spec §SC-001..SC-004]

## Dependencies

- [ ] CHK022 Are the dependencies on MG-956 (dispatcher, secret check) and MG-914 stated? [Dependency, Spec §Assumptions]
