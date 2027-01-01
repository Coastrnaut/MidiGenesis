# Selection and Target Checklist: A contextual action works on the bars that the window shows as selected

**Purpose**: Unit tests for the requirements about the newest part, the tracks, the locks and the words
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Ownership**: an outside judge ticks a box when the requirement is well written. A tick says nothing about the code.

## Newest part

- [ ] CHK001 Is "newest" defined by named gestures, not by the order of internal calls? [Clarity, Spec §FR-001]
- [ ] CHK002 Is it stated what happens when the person selects what is already selected, for bars and for notes? [Completeness, Spec §FR-001, Story 1.3]
- [ ] CHK003 Are derived changes (song change, branch switch, repaint) listed and excluded? [Coverage, Spec §FR-002]
- [ ] CHK004 Is the difference between moving a selected note and choosing it stated? [Clarity, Spec §Clarifications]
- [ ] CHK005 Is the fallback defined when the newest part becomes empty, and when both are? [Edge Case, Spec §FR-003]

## Target and tracks

- [ ] CHK006 Can "the four places name the same bars" be checked place by place? [Measurability, Spec §FR-005, SC-001]
- [ ] CHK007 Is the rule for the range's tracks complete for playing, empty and locked tracks? [Completeness, Spec §FR-004, FR-006]
- [ ] CHK008 Is the rule for a range that starts inside a bar defined for tracks and for the notice? [Clarity, Spec §FR-008, Clarifications]
- [ ] CHK009 Is it clear which target the menu offers for the older part, and under what name? [Clarity, Spec §FR-007]
- [ ] CHK010 Does the locked case agree with the rule that the toolbar takes the menu's first usable entry? [Consistency, Spec §FR-006, Assumptions]

## Money and records

- [ ] CHK011 Is it stated that an open window sends what it names, also after a later selection? [Completeness, Spec §FR-010, Story 1.5]
- [ ] CHK012 Are consent, the press on Create and "nothing is sent twice" kept in words? [Coverage, Spec §FR-010]
- [ ] CHK013 Is it stated that stored records and fingerprints don't change? [Completeness, Spec §FR-009]
- [ ] CHK014 Is the number of requests given for the good and for the refused case? [Measurability, Spec §SC-002, SC-004]

## Scope

- [ ] CHK015 Are the classic window's roll and the section entries with notes newest named as unchanged? [Scope, Spec §Assumptions]
- [ ] CHK016 Is each sentence that a person sees given before and after? [Completeness, Contract]
- [ ] CHK017 Is the fault that was found on the way named and kept out? [Scope, Spec §Assumptions]
