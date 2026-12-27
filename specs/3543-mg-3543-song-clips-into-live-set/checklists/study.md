# Study Requirements Quality Checklist: MG-3543

**Purpose**: Check that the study's requirements make evidence, untested claims, scope and the decision rule clear
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.

## Evidence

- [x] CHK001 Is a source label required for every finding, with the three label kinds defined? [Completeness, Spec §FR-002, §SC-001]
- [x] CHK002 Is evidence seen only as a search summary required to be marked weaker? [Clarity, Spec §Assumptions]
- [x] CHK003 Is it stated what private material may be named (the study folder) and what may not (files, song titles, song data)? [Clarity, Spec §FR-002]

## No tested-Live claims

- [x] CHK004 Is the ban on tested-Live claims stated as a requirement with a countable criterion? [Measurability, Spec §FR-008, §SC-002]
- [x] CHK005 Is the list of facts only Live can prove required, so untested parts are explicit? [Completeness, Spec §FR-003]
- [x] CHK006 Is the trial's status (optional, owner-initiated, never a gate step) consistent with the owner's DAW rule? [Consistency, Spec §FR-008, §Clarifications]

## Scope

- [x] CHK007 Is "no product code, test, CMake or docs/ change" stated with a countable criterion? [Measurability, Spec §FR-007, §SC-004]
- [x] CHK008 Is the decision that a build would change (MG-295) named, with who may change it? [Completeness, Spec §FR-003, §US2/AC3]
- [x] CHK009 Is the build sketch required to name its refusals, dependency question, tests without Live and an estimate marked as such? [Completeness, Spec §FR-004]
- [x] CHK010 Are the edge cases (version, lane faults, metre, key maps, outside samples) each tied to a risk or refusal? [Coverage, Spec §Edge Cases]

## Decision rule

- [x] CHK011 Does each trial outcome (pass, problems, not run) have a defined next step? [Completeness, Spec §FR-005, §US2]
- [x] CHK012 Is the ledger state after this work stated (stays a study, not pass)? [Clarity, Spec §FR-009, §Clarifications]
- [x] CHK013 Is the safe current route (plain MIDI import, per-lane fallback) and the REAPER comparison required? [Completeness, Spec §FR-006, §FR-010]

## Notes

- Review 2026-12-18: CHK001 failed at first: research.md section 6 (what only Live can prove) had no source label.
  It now carries [proto] and says the study claims none of it. All 13 met.
