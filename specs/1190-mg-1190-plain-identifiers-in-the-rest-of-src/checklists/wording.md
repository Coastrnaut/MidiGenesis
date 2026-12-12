# Wording Requirements Quality Checklist: Plain identifiers in the rest of src/

**Purpose**: Check that the MG-1190 requirements are complete, clear and testable before tasks and implementation
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

`[x]` means the reviewer found the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Is the area listed folder by folder, including CMake files under `src/`, with the boundary to MG-1189 and MG-1192 stated? [Completeness, Spec FR-001, Clarifications]
- [x] CHK002 - Is every kind of match (comment, help text, generated text, schema id, record label, test name, dated path, other meaning) given a treatment? [Completeness, Spec FR-002..FR-005, Plan R2]
- [x] CHK003 - Is the regeneration of the command catalog page required, with the check that must pass? [Completeness, Spec FR-003]
- [x] CHK004 - Are the sources of the command, option and tool name lists named? [Completeness, Spec Clarifications, FR-010]
- [x] CHK005 - Are the evidence files named with their capture time? [Completeness, Spec FR-008]

## Requirement Clarity

- [x] CHK006 - Is "history" wording in help text defined with an example of the plain replacement? [Clarity, Spec FR-003, contract]
- [x] CHK007 - Is the alias rule for a round-named command stated precisely (old name kept, same output)? [Clarity, Spec FR-004]
- [x] CHK008 - Is "persisted" defined so the listening label and default branch are clearly kept? [Clarity, Spec FR-005, Edge Cases]
- [x] CHK009 - Is "the rules of MG-1189" pinned to a named document rather than paraphrased? [Clarity, Spec FR-002]

## Requirement Consistency

- [x] CHK010 - Do FR-007 (outputs unchanged) and FR-003 (catalog page regenerated) agree on the one allowed output change? [Consistency]
- [x] CHK011 - Do the Input's area list and FR-001 name the same folders? [Consistency]
- [x] CHK012 - Is the drafted acceptance phrase "CLI command names unchanged or aliased" matched by FR-004 and SC-002? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 - Can SC-001 be measured with a named command and expected value? [Measurability, Spec SC-001, FR-009]
- [x] CHK014 - Is SC-004's exception (the catalog page) the only expected-file change allowed? [Measurability, Spec SC-004]

## Scenario and Edge Case Coverage

- [x] CHK015 - Is a schema id shared with the core area addressed? [Edge Case, Spec Edge Cases]
- [x] CHK016 - Are GUI tests' run conditions stated? [Coverage, Spec FR-010]
- [x] CHK017 - Is a help string that also appears in a test's expected output addressed? [Edge Case, Gap]

## Dependencies and Assumptions

- [x] CHK018 - Are MG-1189, MG-1030, MG-1165 and MG-1195 named with what each supplies or owns? [Dependency, Spec Input, FR-002]
- [x] CHK019 - Is the assumption that no recorded run stores help text stated? [Assumption, Spec Clarifications]

## Notes

- `/speckit-implement` reads this state but does not change markers.
