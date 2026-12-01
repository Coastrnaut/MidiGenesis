# Shortcut Help Requirements Checklist: MG-538 Shortcut help

**Purpose**: Reviewer-owned unit tests for the MG-538 requirements
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/keyboard-reference.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied. Items are left unchecked for the lead.

## Completeness

- [ ] CHK001 - Are all row sources (live bindings, panel shortcuts, roll keys, focus keys) enumerated? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Is the opening path specified (menu, key, modality, closing)? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Are the tooltip hint rules (set, update, clear, custom tooltips) specified? [Completeness, Spec §FR-004]

## Clarity

- [ ] CHK004 - Is "match actual mappings" defined as the live map including overrides? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is "locale" defined (translated native key names; fixed rows stay English)? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the search rule defined precisely (all words, case-insensitive, fields searched)? [Clarity, Spec §FR-003]

## Consistency

- [ ] CHK007 - Do the fixed roll rows have a single source of truth with the keyboard reference document? [Consistency, Spec §FR-005]
- [ ] CHK008 - Is F1 consistent with MG-527's reserved keys and conflict rules? [Consistency, Spec §Clarifications]

## Coverage and Edge Cases

- [ ] CHK009 - Are unbound commands, panel shortcuts and customised tooltips addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Is the behaviour of an open reference during remapping defined? [Coverage, Spec §US2]

## Non-Functional and Evidence

- [ ] CHK011 - Is it stated that the reference never changes bindings? [Spec §NFR-001]
- [ ] CHK012 - Are regression suites named (keyboard map, naming, focus, inventory)? [Spec §NFR-002]
- [ ] CHK013 - Is the locale evidence limited to Qt's shipped translation, with other languages assumed by mechanism? [Assumption, Spec §Assumptions]
