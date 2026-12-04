# Study Checklist: RP-169 CLI scriptability

**Purpose**: Requirements-quality review of the RP-169 spec and plan (completeness, traceability, offline/privacy)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Is the set of experiments to cover named by source file and count? [Completeness, Spec §FR-003]
- [x] CHK002 - Is the step vocabulary fixed and listed in full? [Completeness, Spec §FR-003]
- [x] CHK003 - Are all three statuses (plus the runner class) defined with a rule for when each applies? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK004 - Are the fields of a contract row (syntax, JSON fields, exit codes, determinism flags, feature ids) all required? [Completeness, Spec §FR-005]
- [x] CHK005 - Is the source of "exit codes documented" (which documents count) stated? [Gap, Plan research.md]

## Requirement Clarity

- [x] CHK006 - Is "covered by a Round 6 feature" defined by a mechanical rule? [Clarity, Clarifications]
- [x] CHK007 - Is the worst-status rule for multi-capability steps stated with an order? [Clarity, Clarifications]
- [x] CHK008 - Is "studio form" defined (which command family counts)? [Clarity, Spec §Assumptions]
- [x] CHK009 - Is the main-only status's evidence (source read, not executed) stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK010 - Do the counts required in FR-006 match the statuses in FR-003 (any CLI and studio form)? [Consistency, Spec §FR-006]
- [x] CHK011 - Are the output paths identical across spec, plan and quickstart? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 - Is every success criterion countable (42 experiments, 100% citations, identical exit codes)? [Measurability, Spec §SC-001..005]
- [x] CHK013 - Does each user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec §User Stories]
- [x] CHK014 - Is the evidence log for the probe named (file path)? [Traceability, Spec §FR-001]

## Scenario and Edge Case Coverage

- [x] CHK015 - Is the Qt-runtime failure of midigenesis_ws (exit 127) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the case of runner-side analysis steps (statistics, result JSON) addressed so they are not counted as CLI gaps? [Coverage, Spec §Edge Cases]

## Non-Functional (offline, privacy, provenance)

- [x] CHK017 - Is the zero-network, zero-provider-call rule stated, including no provider flags? [Non-Functional, Spec §FR-007]
- [x] CHK018 - Is the no-product-change boundary (src/, CMake, presets, tests, scripts/) stated? [Non-Functional, Spec §FR-007]
- [x] CHK019 - Is the rule that no credential file is read stated? [Gap, Plan Constitution Check]
- [x] CHK020 - Is `python -I` required for every helper script? [Non-Functional, Spec §FR-008]

## Dependencies and Assumptions

- [x] CHK021 - Is the pin identity (build 6e97dd06) stated as an assumption with how it is recorded? [Assumption, Spec §Assumptions]
- [x] CHK022 - Is the dependency on prompts.md as the ownership source stated? [Dependency, Spec §Assumptions]

## Notes

- Reviewed by the research agent after generation (see status.md).
