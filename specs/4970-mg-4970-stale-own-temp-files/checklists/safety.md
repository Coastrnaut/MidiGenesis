# Safety Checklist: a stopped save's own temporary file is cleared at the next save (MG-4970)

**Purpose**: Requirements-quality review: clearing leftovers can never remove a person's file, a live save's file or
another computer's file.
**Created**: 2026-12-26 (regenerated through /speckit-checklist; the earlier file was written without the skill)
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means an outside reader found the requirement written well enough; it does not mean the code is done. The ticks follow the outside reading C:/GIT/MidiGenesis-tmp/closeout/converge-4970-g13.md at 008453580e (2026-12-28).
`/speckit-implement` reads these marks but does not change them.

## Requirement Clarity

- [x] CHK001 Is the removable name pattern defined exactly (prefix, target name, computer mark, digits, "-", digits, ".tmp", nothing else)? [Clarity, Spec §FR-000, §FR-001]
- [x] CHK002 Are the look-alike names that must be kept listed concretely enough to be tested? [Clarity, Spec §Story 1 scenario 3, §FR-005 c]
- [x] CHK003 Is the computer mark defined so that it is the same on every run of one computer and differs between computers? [Clarity, Spec §FR-000, Clarifications 2026-12-26]
- [x] CHK004 Is "not running" defined so that a process this program may not inspect counts as running? [Clarity, Spec §FR-002, §Assumptions]

## Scenario and Edge Case Coverage

- [x] CHK005 Are leftovers with another computer's mark (network or synced folder) required to be kept? [Coverage, Spec §Story 1 scenario 4, §Edge Cases]
- [x] CHK006 Are leftovers without a mark (written before this feature) required to be kept? [Coverage, Spec §Edge Cases]
- [x] CHK007 Is the behaviour stated when this computer's name cannot be read (nothing removed, save unchanged)? [Edge Case, Spec §FR-001, §Edge Cases]
- [x] CHK008 Are a reused process id and this program's own id both required to be kept? [Coverage, Clarifications 2026-12-25, §Edge Cases]
- [x] CHK009 Is it stated that only plain files are removed, never folders or links? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK010 Is a removal that fails required never to fail or change the save? [Exception Flow, Spec §FR-004]

## Scope and Consistency

- [x] CHK011 Is the clearing limited to the target being saved (no start-up scan, no other targets' files)? [Scope, Clarifications 2026-12-25, research R2]
- [x] CHK012 Are spec, plan and research consistent on the name form, the mark and the "gone" rule? [Consistency, plan §Design, research R1, R5]

## Acceptance Criteria

- [x] CHK013 Does each planted test name the plant that turns it red (no clearing; liveness not checked; looser match; mark not compared)? [Measurability, Spec §FR-005]
- [x] CHK014 Is the cost bound measurable (one folder listing per save, measured beside 10,000 entries)? [Measurability, Spec §SC-003, research R4]
- [x] CHK015 Are the success criteria countable (0 leftovers of gone processes on this computer; 0 removals of other files)? [Measurability, Spec §SC-001, §SC-002]
