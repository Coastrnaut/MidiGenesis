# Evaluation Tools Requirements Checklist: MG-192 Evaluation tools

**Purpose**: Requirements-quality review of honest measurement (no aesthetic certainty), invalid-score rejection and evidence
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are all five tools named with side-effect class and capabilities? [Completeness, Spec Clarifications, contracts/evaluation-tools.md]
- [x] CHK002 - Are inputs, bounds, defaults and paging specified for every tool? [Completeness, data-model.md]
- [x] CHK003 - Are error codes defined for invalid scores, unknown metrics, render-level metrics and invalid objectives? [Completeness, contracts Errors]

## Requirement Clarity

- [x] CHK004 - Is "invalid score" defined precisely and distinguished from gate conformance failures (roles, ranges, length)? [Clarity, Spec Clarifications, research D1]
- [x] CHK005 - Is "no aesthetic certainty claim" made objectively checkable (fixed record, banned-word list)? [Clarity, Spec §FR-007, SC-003]
- [x] CHK006 - Is the representation of unknown values (no value, never zero) specified? [Clarity, research D2]
- [x] CHK007 - Is the choice between calibrated and advisory interpretation specified with its source? [Clarity, research D3]
- [x] CHK008 - Is the dominance relation defined, including unknown handling and the "on these objectives only" scope? [Clarity, research D5]

## Requirement Consistency

- [x] CHK009 - Is the validity refusal applied identically by every measuring tool? [Consistency, contracts Guarantees]
- [x] CHK010 - Are metric definitions declared unchanged from the analysis library (no new metric or weighting)? [Consistency, Spec Non-goals]

## Acceptance Criteria Quality

- [x] CHK011 - Can every reported figure be compared with an independent call of the library on the stored score? [Measurability, plan Fixtures and oracles]
- [x] CHK012 - Are SC-001..SC-004 stated with explicit thresholds? [Measurability, Spec Success Criteria]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are empty pieces, render-level metrics and candidates gated against their project's locks addressed? [Edge Case, Spec Edge Cases]
- [x] CHK014 - Is behaviour specified when the two compared versions belong to different projects? [Coverage, Gap]
- [x] CHK015 - Are sensitivity steps bounded and their cost acknowledged? [Non-Functional, data-model.md]

## Non-Functional, Security and Dependencies

- [x] CHK016 - Are read-only guarantees (no session change) and result bounds stated? [Security, Spec §FR-008]
- [x] CHK017 - Is the absence of shell, file, network and process capability stated (offline default)? [Security, Spec §FR-008]
- [x] CHK018 - Is it stated that calibration uses only the built-in original synthetic set (no corpus, no ratings)? [Provenance, plan Constitution Check]
- [x] CHK019 - Are reused library functions named, with no new dependency or license impact? [Dependency, plan]
- [x] CHK020 - Are evidence requirements (red log, Debug/Release, core-only, goldens limited to added tools) stated? [Evidence, plan Gate]

## Notes

- Items are left unchecked for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked read-only vs candidate-write classes with no shell, file, network or process capability, candidate writes only through MGL transactions with locks and base revision enforced and scope violations discarded, evaluation results flagged aesthetic_judgement false with unknowns omitted, and bounded seeded evolution search with recorded lineage. At merge, the stdio goldens were regenerated (24 tools added, existing tools unchanged except strategy enums) and non-ASCII dashes in tool descriptions were replaced with ASCII so captured stdout matches byte for byte.
