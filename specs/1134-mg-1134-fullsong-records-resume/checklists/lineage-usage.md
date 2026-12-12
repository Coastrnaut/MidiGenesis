# Lineage, Usage, Pause and Summary Requirements Checklist: FS-C fullsong records and resume

**Purpose**: Unit tests for the requirements text of the 2026-12-12 extension (US5-US9, FR-010..FR-018)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement text meets the item; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is every field that MG-1147, MG-1149 and MG-1153 read named with the file that holds it? [Completeness, Spec §FR-010..FR-014, contracts/fullsong-records.md]
- [ ] CHK002 Is the retention rule of the tool-result log stated as a number and a cut rule? [Completeness, Spec §FR-010]
- [ ] CHK003 Are the records of a run without a kept song specified, so that rejected answers are not lost? [Gap, Spec §FR-011]
- [ ] CHK004 Are the output and exit code of every refusal of the new options and the new command defined? [Completeness, contracts/fullsong-records.md]
- [ ] CHK005 Is the cell name defined once and used for every file? [Completeness, Spec §FR-010]

## Requirement Clarity

- [ ] CHK006 Is "a run that commits a song" defined by an observable condition, including a run where only some windows go to a provider? [Ambiguity, Spec §FR-005, §FR-006]
- [ ] CHK007 Is each window class separated from the others, in particular a timeout from an uncertain request? [Clarity, Spec §FR-016, data-model.md]
- [ ] CHK008 Is the rule for a tool-selected note exact enough to give one answer? [Clarity, Spec §FR-012]
- [ ] CHK009 Is it stated when the bound of a usage row is taken (before the send)? [Clarity, Spec §FR-014]
- [ ] CHK010 Is "qualified" in the summary defined by conditions a reader can check? [Clarity, Spec §FR-017]
- [ ] CHK011 Is the unit at which a pause takes effect stated, with the reason it differs from the ledger's wording? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK012 Do the origin names match MG-1149's rule, with `unattributed` as a status and not a sixth origin? [Consistency, Spec §FR-012]
- [ ] CHK013 Are the 14 usage columns identical in name and order to MG-1153's? [Consistency, Spec §FR-014]
- [ ] CHK014 Does the settings line agree between FR-001, data-model.md and MG-1127's resume test? [Consistency, Spec §FR-001]
- [ ] CHK015 Do the pause rules agree with the no-resend rule of FR-003? [Consistency, Spec §FR-015, US8]
- [ ] CHK016 Is the exit code of a records failure the same in the spec and the contract? [Consistency, Spec §Edge Cases, contracts/fullsong-records.md]

## Scenario and Edge Coverage

- [ ] CHK017 Are identical notes, shortened notes and unexplained notes each covered? [Coverage, Spec §US6]
- [ ] CHK018 Is a second run in the same folder covered for every new file? [Coverage, Spec §Edge Cases]
- [ ] CHK019 Are unreported usage and an unreported tier covered without inventing a value? [Exception Flow, Spec §US7, §Clarifications]
- [ ] CHK020 Are an unrun cell, a changed byte and a missing file covered by the summary? [Coverage, Spec §US9, §FR-017]
- [ ] CHK021 Is the Claude Code CLI route's missing request data stated as a limit? [Coverage, Spec §Assumptions]

## Privacy and Safety

- [ ] CHK022 Is it stated where answer text may be stored and that it is never committed? [Privacy, Spec §Edge Cases]
- [ ] CHK023 Is it stated that the summary sends nothing and changes no run folder? [Safety, Spec §FR-017]

## Measurability and Traceability

- [ ] CHK024 Does each new story have a numeric success criterion? [Measurability, Spec §SC-007..SC-011]
- [ ] CHK025 Is each new requirement mapped to a named test? [Traceability, contracts/fullsong-records.md]
- [ ] CHK026 Is every acceptance item the ledger added to MG-1134 covered by a requirement? [Traceability, Spec §Input]

## Notes

- `/speckit-implement` reads the checkbox state but does not change it.
