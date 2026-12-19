# Requirements Quality Checklist: section selectors (MG-3765)

**Purpose**: Check the selector requirements are complete, clear and testable before tasks
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all accepted selector forms listed (number, name, KIND[N], KIND[last])? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all commands that take the selector named? [Completeness, Spec §FR-001, §FR-002, Assumptions]
- [ ] CHK003 Are all refusal cases listed (no match, index too high, ambiguous bare kind, malformed)? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 Is "kind" of a section defined so it can be computed from the name alone? [Clarity, Edge Cases]
- [ ] CHK005 Is letter case handling stated for names, kinds and `last`? [Clarity, Clarifications]
- [ ] CHK006 Is the content of the refusal message specified (selector, matches, section list)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK007 Do selector refusals (exit 2) and number refusals (unchanged) agree with MG-3749's code split? [Consistency, Clarifications, Spec §FR-005]
- [ ] CHK008 Is MCP behaviour consistent with the CLI (same forms, same code, exactly one of section or section_selector)? [Consistency, Spec §FR-002, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK009 Do AC-1 checks name the planted sections and the expected numbers? [Measurability, Spec §SC-001]
- [ ] CHK010 Do AC-2 checks name the inputs and the expected code and exit? [Measurability, Spec §SC-002]

## Scope

- [ ] CHK011 Is the MGL `IN CHORUS#last` syntax explicitly out of scope? [Scope, Assumptions]
- [ ] CHK012 Is it stated that downstream requests keep the numeric section? [Dependency, Spec §FR-004]

## Notes

- `/speckit-implement` reads these markers and does not change them.
