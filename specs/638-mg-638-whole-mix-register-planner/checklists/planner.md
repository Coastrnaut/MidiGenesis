# Requirements Quality Checklist: Whole-mix register planner (MG-638)

**Purpose**: Reviewer audit of the MG-638 requirements (acceptance on lab songs, proposal-only semantics, regressions,
locks/revision, network, durability, human control, privacy, keyboard access, evidence)
**Created**: 2026-12-03
**Depth**: Standard; **Audience**: lead reviewer before the batch gate

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is done. Agents leave every item unchecked.

## Requirement Completeness

- [ ] CHK001 - Is the register-collision measure defined precisely enough to recompute (pitched tracks, time overlap, 2-semitone window, rate denominator)? [Completeness, Spec §Definitions]
- [ ] CHK002 - Are the role-to-lane bands documented with exact values and their lab provenance? [Completeness, Spec §FR-001, research.md R2]
- [ ] CHK003 - Are requirements defined for every surface named in the scope (MGL/CLI, MCP, studio)? [Completeness, Spec §FR-008/009/011]
- [ ] CHK004 - Are all error codes listed with the condition that raises each? [Completeness, Spec §FR-013, data-model.md]
- [ ] CHK005 - Is the content of an overlap flag (pair, bands, overlap, sections, colliding notes, hint) fully specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK006 - Is "lowers register collisions" quantified with seeds, aggregation (mean) and a strict/equal rule? [Clarity, Spec §SC-001, §FR-005]
- [ ] CHK007 - Is "sustained" defined by a measurable threshold shared with the plan lint? [Clarity, Spec §FR-003, research.md R2]
- [ ] CHK008 - Is the "no layout" comparison (REGISTERs removed) defined unambiguously for the measurement? [Clarity, Spec §Clarifications, §SC-001]
- [ ] CHK009 - Is the octave-shift search space (offsets, passes, acceptance rule) stated? [Clarity, Spec §NFR-002, §FR-010]

## Requirement Consistency

- [ ] CHK010 - Do the planner's collision definition and the product metric `arrangement.register_collisions` agree, with a requirement that keeps them in step? [Consistency, research.md R1]
- [ ] CHK011 - Are the planner's band-sharing rule and the MG-619 lint rule `lint.band.sustained_overlap` consistent? [Consistency, Spec §FR-003]
- [ ] CHK012 - Is the gate range used for suggested bands the same one the hard gate and lint use (MG-618)? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [ ] CHK013 - Can SC-001 be verified from recorded evidence per lab song, including non-improving songs? [Measurability, Spec §SC-001]
- [ ] CHK014 - Is the studio after-value requirement (shown value equals the applied song's measure) objectively testable? [Measurability, Spec §SC-004]
- [ ] CHK015 - Is there an automated (CTest) acceptance independent of the lab files? [Acceptance Criteria, Spec §SC-002]

## Scenario Coverage

- [ ] CHK016 - Are proposal-only semantics stated for every surface (no input mutation, explicit acceptance only)? [Coverage, Spec §FR-007, §Data ownership]
- [ ] CHK017 - Are stale-revision and lock refusals specified for the studio apply path? [Coverage, Spec §US3 scenario 5, §FR-011]
- [ ] CHK018 - Is the "keep current layout" outcome specified for all surfaces (report, disabled apply, unchanged text)? [Coverage, Spec §US1 scenario 3, §US3 scenario 4]
- [ ] CHK019 - Are compile failures of the current plan and of individual candidates handled distinctly? [Coverage, Exception Flow, Spec §Clarifications]

## Edge Case Coverage

- [ ] CHK020 - Are no-pitched-track, single-part, theme-only, drums-only and out-of-gate-REGISTER cases addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK021 - Is behaviour defined when an engine refuses every candidate band? [Edge Case, Spec §Edge Cases]
- [ ] CHK022 - Is the CLI output path equal to the input path refused, including path spelling differences? [Edge Case, Spec §FR-008, contract]

## Non-Functional Requirements

- [ ] CHK023 - Is "no network, no provider" stated for core, CLI, MCP and studio? [Security, Spec §NFR-001, §SC-005]
- [ ] CHK024 - Are cost bounds (compiles, candidates, seeds, overlap list size, MCP input size) quantified? [Performance, Spec §NFR-002/004, §FR-009]
- [ ] CHK025 - Are keyboard access and accessible names required for the studio controls, with a capability-map row? [Accessibility, Spec §FR-012]
- [ ] CHK026 - Is it stated that nothing new is persisted and no plan or song content leaves the machine? [Privacy/Durability, Spec §Data ownership]
- [ ] CHK027 - Is determinism required and testable (same inputs, same report)? [Reliability, Spec §FR-006]

## Dependencies & Assumptions

- [ ] CHK028 - Is the predecessor divergence (MG-637 not started, MG-636 in progress) recorded with the reason it does not block? [Dependency, Spec §Divergence note]
- [ ] CHK029 - Is the assumption that lab plans are read-only inputs (no edits to docs/lab) explicit? [Assumption, Spec §Clarifications]
- [ ] CHK030 - Are regressions of existing MGL validate/lint/compile, MCP tools and fixture hashes covered by a requirement? [Dependency, Spec §NFR-003]

## Notes

- `/speckit-implement` reads this checklist but does not modify markers; the lead reviews.
