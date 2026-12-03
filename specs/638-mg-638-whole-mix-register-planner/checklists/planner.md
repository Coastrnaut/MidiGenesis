# Requirements Quality Checklist: Whole-mix register planner (MG-638)

**Purpose**: Reviewer audit of the MG-638 requirements (acceptance on lab songs, proposal-only semantics, regressions,
locks/revision, network, durability, human control, privacy, keyboard access, evidence)
**Created**: 2026-12-03
**Depth**: Standard; **Audience**: lead reviewer before the batch gate

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the register-collision measure defined precisely enough to recompute (pitched tracks, time overlap, 2-semitone window, rate denominator)? [Completeness, Spec §Definitions]
- [x] CHK002 - Are the role-to-lane bands documented with exact values and their lab provenance? [Completeness, Spec §FR-001, research.md R2]
- [x] CHK003 - Are requirements defined for every surface named in the scope (MGL/CLI, MCP, studio)? [Completeness, Spec §FR-008/009/011]
- [x] CHK004 - Are all error codes listed with the condition that raises each? [Completeness, Spec §FR-013, data-model.md]
- [x] CHK005 - Is the content of an overlap flag (pair, bands, overlap, sections, colliding notes, hint) fully specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK006 - Is "lowers register collisions" quantified with seeds, aggregation (mean) and a strict/equal rule? [Clarity, Spec §SC-001, §FR-005]
- [x] CHK007 - Is "sustained" defined by a measurable threshold shared with the plan lint? [Clarity, Spec §FR-003, research.md R2]
- [x] CHK008 - Is the "no layout" comparison (REGISTERs removed) defined unambiguously for the measurement? [Clarity, Spec §Clarifications, §SC-001]
- [x] CHK009 - Is the octave-shift search space (offsets, passes, acceptance rule) stated? [Clarity, Spec §NFR-002, §FR-010]

## Requirement Consistency

- [x] CHK010 - Do the planner's collision definition and the product metric `arrangement.register_collisions` agree, with a requirement that keeps them in step? [Consistency, research.md R1]
- [x] CHK011 - Are the planner's band-sharing rule and the MG-619 lint rule `lint.band.sustained_overlap` consistent? [Consistency, Spec §FR-003]
- [x] CHK012 - Is the gate range used for suggested bands the same one the hard gate and lint use (MG-618)? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK013 - Can SC-001 be verified from recorded evidence per lab song, including non-improving songs? [Measurability, Spec §SC-001]
- [x] CHK014 - Is the studio after-value requirement (shown value equals the applied song's measure) objectively testable? [Measurability, Spec §SC-004]
- [x] CHK015 - Is there an automated (CTest) acceptance independent of the lab files? [Acceptance Criteria, Spec §SC-002]

## Scenario Coverage

- [x] CHK016 - Are proposal-only semantics stated for every surface (no input mutation, explicit acceptance only)? [Coverage, Spec §FR-007, §Data ownership]
- [x] CHK017 - Are stale-revision and lock refusals specified for the studio apply path? [Coverage, Spec §US3 scenario 5, §FR-011]
- [x] CHK018 - Is the "keep current layout" outcome specified for all surfaces (report, disabled apply, unchanged text)? [Coverage, Spec §US1 scenario 3, §US3 scenario 4]
- [x] CHK019 - Are compile failures of the current plan and of individual candidates handled distinctly? [Coverage, Exception Flow, Spec §Clarifications]

## Edge Case Coverage

- [x] CHK020 - Are no-pitched-track, single-part, theme-only, drums-only and out-of-gate-REGISTER cases addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Is behaviour defined when an engine refuses every candidate band? [Edge Case, Spec §Edge Cases]
- [x] CHK022 - Is the CLI output path equal to the input path refused, including path spelling differences? [Edge Case, Spec §FR-008, contract]

## Non-Functional Requirements

- [x] CHK023 - Is "no network, no provider" stated for core, CLI, MCP and studio? [Security, Spec §NFR-001, §SC-005]
- [x] CHK024 - Are cost bounds (compiles, candidates, seeds, overlap list size, MCP input size) quantified? [Performance, Spec §NFR-002/004, §FR-009]
- [x] CHK025 - Are keyboard access and accessible names required for the studio controls, with a capability-map row? [Accessibility, Spec §FR-012]
- [x] CHK026 - Is it stated that nothing new is persisted and no plan or song content leaves the machine? [Privacy/Durability, Spec §Data ownership]
- [x] CHK027 - Is determinism required and testable (same inputs, same report)? [Reliability, Spec §FR-006]

## Dependencies & Assumptions

- [x] CHK028 - Is the predecessor divergence (MG-637 not started, MG-636 in progress) recorded with the reason it does not block? [Dependency, Spec §Divergence note]
- [x] CHK029 - Is the assumption that lab plans are read-only inputs (no edits to docs/lab) explicit? [Assumption, Spec §Clarifications]
- [x] CHK030 - Are regressions of existing MGL validate/lint/compile, MCP tools and fixture hashes covered by a requirement? [Dependency, Spec §NFR-003]

## Notes

- Reviewer pass 2026-12-03 (after merging main with MG-637): all 30 items met. Spec fixes for the review: CHK004 every
  error code with its condition (FR-013; data-model no longer lists a non-error `registers.no_pitched` code); CHK005
  hint in FR-004; CHK007/CHK011 "sustained" defined as the plan lint's 0.75 mean-polyphony threshold; CHK009/CHK024
  offsets, passes, 18-compile bound and MCP input limits stated (NFR-002, FR-009); CHK010 NFR-005 keeps the measure
  identical to the product metric via `core.register_planner`; CHK012 MG-618 gate range named in FR-002; CHK018 keep
  outcome per surface in FR-005; CHK020 drums-only and theme-only edge cases; CHK028 divergence note updated for the
  MG-637 merge; data-model candidate names list all five candidates.
