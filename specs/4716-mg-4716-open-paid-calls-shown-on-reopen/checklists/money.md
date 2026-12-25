# Money and Lost-Work Requirements Checklist: Open paid Claude API calls shown on reopen

**Purpose**: Unit tests for the requirements on uncertain paid calls, never resending, pooling and the budget journal (MG-4716)
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement text satisfied, not that code is done. Every box is left open for
the implementing agent's review before /speckit-analyze (CLAUDE.md, lesson 2026-12-03).

## Requirement Completeness

- [ ] CHK001 - Are the notice's fields (time, model, key label, reserved amount, mock) all required? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is "no send, no booking, no write" required for opening, showing and dismissing? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the read-only opening case covered? [Coverage, Spec §US1 AS4, §FR-001]
- [ ] CHK004 - Are all pooling readers named with a decision each? [Completeness, Spec §FR-005, research.md R2]
- [ ] CHK005 - Is the only allowed write to the shared journal named? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 - Is "pooling" defined so a list and a count can be told apart? [Clarity, Spec §FR-005]
- [ ] CHK007 - Is the limit's scope after migration stated as a formula? [Clarity, Spec §FR-008, data-model.md]
- [ ] CHK008 - Is the notice's exact text given and marked owner wording? [Clarity, Spec §FR-002, contracts]
- [ ] CHK009 - Is "when the song has finished opening" tied to a defined point in the opening? [Ambiguity, Spec §FR-001, plan Design 2]

## Requirement Consistency

- [ ] CHK010 - Do FR-004 (notice repeats until closed) and MG-4666's door agree on who closes a call? [Consistency, Spec §FR-004, §Assumptions]
- [ ] CHK011 - Is FR-007 (shared journal kept) consistent with US3 AS1 (byte-identical) given the settlement write? [Consistency]
- [ ] CHK012 - Does the spec keep MG-3655 FR-007 (never resend) unchanged? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [ ] CHK013 - Is "zero sends" measured as a provider request count in the offscreen test? [Measurability, Spec §SC-001]
- [ ] CHK014 - Is byte-identity of the shared journal measurable (hash before and after)? [Measurability, Spec §SC-004]
- [ ] CHK015 - Is the over-limit case defined with an amount that only the held shared reservation pushes over? [Measurability, Spec §US3 AS2]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are torn lines, unreadable folders and more than 20 open calls addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is the "studio-song" key (song without project id) addressed? [Edge Case, Spec §Clarifications]
- [ ] CHK018 - Are two studio windows booking at once addressed (folder lock)? [Coverage, plan Design 4]
- [ ] CHK019 - Is a late close of a call whose reservation is in the shared journal addressed? [Recovery, Spec §FR-007]

## Dependencies and Open Decisions

- [ ] CHK020 - Are MG-4666, MG-4667 and MG-4710 overlaps stated with ownership? [Dependency, Spec §Assumptions, research.md R4]
- [ ] CHK021 - Are open owner decisions OD-1 (limit scope) and OD-2 (notice wording) named with their conservative defaults? [Assumption, Spec §Clarifications]
- [ ] CHK022 - Is the MG-4303 earlier-sends finding routed to the lead rather than silently fixed here? [Scope, research.md R2]

## Notes

- /speckit-implement reads checklist state but does not modify markers.
