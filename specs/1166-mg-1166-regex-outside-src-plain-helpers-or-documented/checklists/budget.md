# Regex Budget Requirements Checklist: plain helpers or documented

**Purpose**: Unit tests for the requirements of MG-1166 (counting rule, allowlist, plain steps, equivalence, docs/lab readers, eng-support scope, protected files)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Clarity

- [x] CHK001 - Is "test data" (whose pattern text does not count) defined by named paths? [Clarity, Spec §FR-011]
- [x] CHK002 - Is the "recorded size" of the allowlist defined (where it is recorded and who may lower it)? [Ambiguity, Spec §FR-004, §FR-012]
- [x] CHK003 - Is the program that runs `governance.regex_budget` named, with its exit codes? [Gap, Spec §FR-004]
- [x] CHK004 - Is the home of the plain steps (which library and header) named in the requirement? [Clarity, Spec §FR-015]

## Requirement Completeness

- [x] CHK005 - Is the generated/vendored/frozen exclusion list given a location and form? [Gap, Edge Cases]
- [x] CHK006 - Is the equivalence evidence (planted inputs, output hashes) given a named file? [Completeness, Spec §FR-005]
- [x] CHK007 - Is the baseline count re-taken with the FR-011 rule and recorded before conversion? [Gap, Spec §SC-002]
- [x] CHK008 - Is the src/ share (MG-1032) scanned by this check consistent with MG-1032 owning the src conversions? [Completeness, Assumptions]

## Requirement Consistency

- [x] CHK009 - Do FR-007 ("routed to MG-1099, not changed") and FR-014 ("may be allowlisted with reason MG-1099") agree on what the check does with routed tools? [Consistency]
- [x] CHK010 - Does the allowlist comment column carry the "MG-1099" reason consistently with FR-003's "plain comment and example" for routed entries? [Consistency, Spec §FR-003, §FR-014]
- [x] CHK011 - Are the eng-support tools frozen or pinned by any record, and is FR-009 applied to them? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK012 - Is SC-002's "below the baseline" measurable with both numbers recorded? [Measurability, Spec §SC-002]
- [x] CHK013 - Is SC-001's scope (src through MG-1032) consistent with when MG-1032 lands? [Measurability, Dependency]

## Scenario and Edge Case Coverage

- [x] CHK014 - Is a plain replacement that differs on some input covered by a required planted input? [Edge Case, Spec §FR-005]
- [x] CHK015 - Is CMake's capture use (`CMAKE_MATCH_n`) covered as an allowed allowlist case? [Coverage, Edge Cases]
- [x] CHK016 - Are the 23 registration paths and repath.cpp excluded from both edits and failing counts? [Coverage, Spec §FR-008]

## Non-Functional Requirements

- [x] CHK017 - Is a run-time bound stated for the check? [Gap, Non-Functional]
- [x] CHK018 - Is Qt-free core preserved by the plain-steps location stated as a constraint? [Coverage, Constitution]

## Dependencies and Assumptions

- [x] CHK019 - Are MG-1006's trace output and RP-227's table named as inputs with where they are read? [Dependency, Spec §FR-013]
