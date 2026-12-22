# Launch Guard and Lint Requirements Quality Checklist: MG-1710

**Purpose**: Unit tests for the requirements of the merge-grant launch checks and the lint answer
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are both refusal causes (path-like name, missing branch) stated as separate requirements? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK002 - Is the exit code of each refusal specified? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is the stdout state on a refused launch specified? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the lint answer fields required for an invalid plan named (ok, errors, rule, line)? [Completeness, Spec §FR-001]

## Requirement Clarity

- [ ] CHK005 - Is "path-like" defined by explicit forms rather than by example only? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "invalid plan" defined to cover both unreadable and rule-breaking plans? [Clarity, Spec §FR-001]
- [ ] CHK007 - Are the refusal messages worded exactly? [Clarity, Spec §Clarifications]

## Consistency

- [ ] CHK008 - Does the moment of the refusal (before serving) agree between the user story, edge cases and FR-003? [Consistency]
- [ ] CHK009 - Is the archived-branch rule consistent between Edge Cases and FR-003? [Consistency]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are positive controls specified (valid plan, existing branch)? [Coverage, Spec §User Stories]
- [ ] CHK011 - Are nested valid names (for example draft/take-2) explicitly kept valid? [Edge Case, Spec §Edge Cases]

## Non-Functional (safety)

- [ ] CHK012 - Is it stated that no MCP tool, schema or golden changes and that the run is offline? [Security, Spec §FR-006]
- [ ] CHK013 - Is the shared-file constraint (slot 3) documented? [Dependency, Spec §Dependency]

## Acceptance Criteria Quality

- [ ] CHK014 - Are the success criteria countable (6 of 6 refusals, 2 of 2 invalid plans)? [Measurability, Spec §SC-001, §SC-002]
