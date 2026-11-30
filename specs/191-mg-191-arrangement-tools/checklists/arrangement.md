# Arrangement Tools Requirements Checklist: MG-191 Arrangement tools

**Purpose**: Requirements-quality review of the seven-role test, change scope, lock safety and evidence
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are all seven tools named with side-effect class and capabilities? [Completeness, Spec Clarifications, contracts/arrangement-tools.md]
- [x] CHK002 - Are inputs, bounds, defaults and paging specified for every tool? [Completeness, data-model.md]
- [x] CHK003 - Are error codes defined for every refusal class (source choice, malformed sections, window, empty/duplicate change, scope)? [Completeness, contracts Errors]
- [x] CHK004 - Is the seven-role fixture (roles, sections) specified so that the test is reproducible? [Completeness, plan Testing]

## Requirement Clarity

- [x] CHK005 - Is "expected register" defined by a named source per role, including roles without one? [Clarity, Spec Clarifications, research D1]
- [x] CHK006 - Is "density" defined with an exact formula and unit (onsets per beat of the meter in effect)? [Clarity, research D3]
- [x] CHK007 - Is "change scope" defined precisely (what must be identical: parts, sections, chords, meters)? [Clarity, research D6]
- [x] CHK008 - Are section bar ranges defined as 1-based and inclusive/exclusive consistently? [Clarity, research D4]

## Requirement Consistency

- [x] CHK009 - Is the orchestration preview consistent with the lock rules of the transaction engine (track and note locks)? [Consistency, research D2]
- [x] CHK010 - Are read-only guarantees (revision unchanged) stated identically for all project-reading tools? [Consistency, contracts Guarantees]

## Acceptance Criteria Quality

- [x] CHK011 - Can every figure of the seven-role test be recomputed independently of the implementation? [Measurability, plan Fixtures and oracles]
- [x] CHK012 - Are SC-001..SC-004 stated with 100% thresholds and explicit counts? [Measurability, Spec Success Criteria]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are empty parts, drum parts without a lane and locked parts addressed? [Edge Case, Spec Edge Cases]
- [x] CHK014 - Are refusal scenarios for apply (locked, stale, unknown, duplicate, empty, range) all specified? [Coverage, Spec §US3]
- [x] CHK015 - Is the recovery behaviour defined when a scope violation is detected (candidate discarded, nothing stored)? [Recovery, research D6]

## Non-Functional, Security and Dependencies

- [x] CHK016 - Are result size bounds and paging stated? [Non-Functional, contracts Guarantees]
- [x] CHK017 - Is the absence of shell, file, network and process capability and of disk writes stated (offline default)? [Security, Spec §FR-008]
- [x] CHK018 - Are reused library functions named and declared unchanged, with no new dependency or license impact? [Dependency, plan]
- [x] CHK019 - Is it stated that templates are generic conventions and no song structure is copied? [Provenance, plan Constitution Check]
- [x] CHK020 - Are evidence requirements (red log, Debug/Release, core-only, goldens limited to added tools) stated? [Evidence, plan Gate]

## Notes

- Items are left unchecked for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked read-only vs candidate-write classes with no shell, file, network or process capability, candidate writes only through MGL transactions with locks and base revision enforced and scope violations discarded, evaluation results flagged aesthetic_judgement false with unknowns omitted, and bounded seeded evolution search with recorded lineage. At merge, the stdio goldens were regenerated (24 tools added, existing tools unchanged except strategy enums) and non-ASCII dashes in tool descriptions were replaced with ASCII so captured stdout matches byte for byte.
