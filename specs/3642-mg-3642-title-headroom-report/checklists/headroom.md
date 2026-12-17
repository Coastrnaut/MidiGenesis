# Headroom Report Requirements Quality Checklist: MG-3642

**Purpose**: Unit tests for the requirements of the per-title headroom report (scoring arithmetic, guards, slices,
read-only and privacy, parity, determinism)
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.
Under the owner's standing rule (CLAUDE.md, "Review checklists before implement") the feature agent evaluated each item
against spec.md, plan.md and contracts/ and fixed the documents where an item failed before ticking it.

## Requirement Completeness

- [x] CHK001 - Is every output field of a term row named, with its unit (term score 0..1 or CHART points)? [Completeness, Spec §FR-002, contracts/headroom-contract.md]
- [x] CHK002 - Are the title-level values (current CHART, needed points, best witness, mixed bound) all specified? [Completeness, Spec §FR-003]
- [x] CHK003 - Are all seven guards named, each with where its result comes from? [Completeness, Spec §FR-004..FR-006]
- [x] CHK004 - Are the three title statuses and the blocking-guard rule defined? [Completeness, Spec §FR-008, Clarifications]
- [x] CHK005 - Are every refusal and its code listed for both surfaces? [Completeness, Spec §FR-013, contracts]
- [x] CHK006 - Is the reported value of the lead lane defined when no lead lane is given? [Gap, data-model]

## Requirement Clarity

- [x] CHK007 - Is "gain still needed for 90" defined by a formula (title needed points and per-term alone-needed score)? [Clarity, Spec §FR-002, contracts]
- [x] CHK008 - Is "guard-passing" defined as every one of the seven guards `pass`? [Clarity, Spec §FR-004]
- [x] CHK009 - Is "where the missing points sit" defined by a measurable slice score and a ranking rule with tie order? [Clarity, Spec §FR-009]
- [x] CHK010 - Is the threshold comparison (strictly above 0.90) stated? [Clarity, contracts]
- [x] CHK011 - Is the E1 limit stated with its direction and comparison ("O minus witness more than 0.2")? [Clarity, Spec §FR-006]
- [x] CHK012 - Is the term score with a profile target defined (one minus the distance to the target)? [Clarity, plan Design notes]

## Requirement Consistency

- [x] CHK013 - Do the spec, data model and contract use the same status values and guard names? [Consistency]
- [x] CHK014 - Is the points basis (current chart's known weight) the same in FR-002, the clarification and the contract? [Consistency]
- [x] CHK015 - Is reading guards from recorded lanes (not `blocking` flags) consistent between the edge case, FR-005 and research R2? [Consistency]

## Acceptance Criteria Quality

- [x] CHK016 - Can each success criterion be checked by a test without human judgement? [Measurability, Spec §SC-001..SC-006]
- [x] CHK017 - Is the pinned-output requirement tied to named dev fixtures? [Measurability, Spec §SC-004, plan Testing]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are the no-witness, all-failing and some-passing cases each covered by an acceptance scenario? [Coverage, Spec US3]
- [x] CHK019 - Are verdict problems (missing, error, unbound, mismatched hash, missing section) each given a defined result? [Coverage, Spec §FR-007, contracts]
- [x] CHK020 - Is the behaviour defined when the current chart's CHART itself is unknown (no known weighted term)? [Edge Case, Gap]
- [x] CHK021 - Is the behaviour defined when two verdicts match the same witness, or a verdict matches none? [Edge Case, Gap]
- [x] CHK022 - Is the behaviour defined when a witness's CHART is unknown? [Edge Case, Gap]
- [x] CHK023 - Is a slice kind that cannot measure a term reported explicitly rather than omitted? [Edge Case, Spec §FR-009]

## Non-Functional Requirements

- [x] CHK024 - Is the read-only property stated for every input and record (no file written, no score changed)? [Security, Spec §FR-011]
- [x] CHK025 - Are input size limits stated (chart bytes, witness count, verdict file size)? [Non-Functional, Gap]
- [x] CHK026 - Is a performance target quantified? [Non-Functional, Spec §SC-006]
- [x] CHK027 - Are privacy rules stated (dev fixtures only, holdout paths refused, no provider or network)? [Privacy, plan Constitution Check]
- [x] CHK028 - Is byte-for-byte determinism required and is CLI/MCP parity defined as identical results? [Non-Functional, Spec §FR-012, §FR-014]

## Dependencies and Assumptions

- [x] CHK029 - Is the dependency on accept.py's verdict schema and on MG-3637 stated, and the independence from MG-3641? [Dependency, Assumptions]
- [x] CHK030 - Is the choice to exclude O as a witness stated with its reason? [Assumption, Assumptions]

## Notes

- First pass: CHK006, CHK020, CHK021, CHK022 and CHK025 failed (not written). Fixed in spec.md (FR-015..FR-017 and Edge
  Cases) and data-model.md, then ticked. 30/30 ticked.
