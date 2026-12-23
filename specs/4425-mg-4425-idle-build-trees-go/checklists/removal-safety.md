# Removal Safety Checklist: Build output of finished or idle work folders goes with one command

**Purpose**: Are the requirements on what is never removed complete, clear and testable?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written, not that it is built. Boxes stay open for a reader
who did not write the spec.

## Requirement Completeness

- [ ] CHK001 Is each kind of work that must keep a tree (changed files, unknown files, unfinished merge) named? [Completeness, Spec §FR-006]
- [ ] CHK002 Are all protected names listed in one place, with upper and lower case settled? [Completeness, Spec "Words used here"]
- [ ] CHK003 Is it said what happens to a tree while nobody knows who holds a build token? [Completeness, Spec §FR-008]
- [ ] CHK004 Is it said what stays when a folder cannot be judged at all? [Completeness, Spec §FR-014]
- [ ] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-015]

## Requirement Clarity

- [ ] CHK006 Is "used" defined by named events, and are both times given as numbers? [Clarity, Spec §FR-004]
- [ ] CHK007 Is "merged" defined so that a branch made a moment ago does not count? [Clarity, Spec §FR-004]
- [ ] CHK008 Is it clear which folders under `build/` are build trees and which are not? [Clarity, Spec §FR-012]
- [ ] CHK009 Is it clear that a protected entry is neither opened nor counted below its top? [Clarity, Spec §FR-010]

## Requirement Consistency

- [ ] CHK010 Do FR-010 (the rest goes) and User Story 3, scenario 6 say the same about a tree with a protected entry? [Consistency]
- [ ] CHK011 Do the refusals during a gate and a quiet stretch agree between FR-013 and the edge cases? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK012 Can each "never" rule be tested with one planted case that fails without the rule? [Measurability, Spec §SC-002]
- [ ] CHK013 Is "the list and the removal agree" measurable? [Measurability, Spec §SC-003]

## Scenario Coverage

- [ ] CHK014 Is the recovery after a removal that was broken off specified? [Coverage, Spec User Story 2]
- [ ] CHK015 Is it specified what the person sees when something could not be removed? [Coverage, Edge Cases]
- [ ] CHK016 Is a host that cannot see running programs covered? [Coverage, Edge Cases]

## Dependencies & Assumptions

- [ ] CHK017 Is the assumption that nobody keeps songs or scripts inside a build tree stated, so that a reader can object? [Assumption, Spec Assumptions]
- [ ] CHK018 Is the boundary to removing work folders and branches stated? [Boundary, Spec Assumptions]
