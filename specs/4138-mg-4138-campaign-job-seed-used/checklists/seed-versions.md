# Seed and Versions Checklist: MG-4138

**Purpose**: Requirements quality for version compatibility, byte identity, refusal wording and planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement written well enough; it does not mean the code is done. Boxes are
left open for the reader.

## Version compatibility

- [ ] CHK001 Does the spec state what a version other than 1 does today, with its code and exit code? [Completeness, Spec Input]
- [ ] CHK002 Is the absent `version` key defined as version 1? [Clarity, Gap]
- [ ] CHK003 Are versions other than 1 and 2 defined after the change? [Coverage, Spec Edge Cases]
- [ ] CHK004 Is it stated which version the checkpoint and the report carry for a version 2 file? [Completeness, Spec Clarifications]
- [ ] CHK005 Is the resume of a version 2 campaign specified, including what its copy campaign.json holds? [Coverage, Spec §FR-004]

## Byte identity

- [ ] CHK006 Is "the same bytes as today" bounded by a list of the files it covers and the one that changes? [Clarity, Spec §FR-002]
- [ ] CHK007 Are the pins named that must stay unchanged, with the test that holds them? [Traceability, Spec §SC-003]
- [ ] CHK008 Is the claim that no pin covers campaign_report.json backed by a reference? [Assumption, Plan Constitution Check]
- [ ] CHK009 Is the equality of version 1 and version 2 output for a job without seed limited to the files that can be equal? [Clarity, Spec §FR-005]

## Note and refusal wording

- [ ] CHK010 Is the note's exact sentence given, with each value it names? [Clarity, Spec §FR-001]
- [ ] CHK011 Is the channel of the note specified for both the first run and `--resume`? [Completeness, Spec Clarifications]
- [ ] CHK012 Is the refusal's exact message given, and does it name evolutionSeed? [Clarity, Spec §FR-003]
- [ ] CHK013 Are both spellings of a seed (shorthand and request.seed) covered by the refusal? [Coverage, Spec §FR-003]
- [ ] CHK014 Is "before any file is written" defined for the output folder? [Measurability, Spec §FR-003]
- [ ] CHK015 Is the note on resume of a version 1 copy, which always holds a request seed, described as intended? [Consistency, Spec Edge Cases]

## Planted faults and tests

- [ ] CHK016 Is one planted fault defined per version, and is each "today's silent field"? [Completeness, Spec §FR-007]
- [ ] CHK017 Is it stated how each planted fault is fed to the test and what rejection means? [Clarity, Contract C-3]
- [ ] CHK018 Is every acceptance scenario on the user's way (the command line), with zero network? [Coverage, Spec §FR-008]
- [ ] CHK019 Is the song kind the change covers named (campaign files, not staged campaigns)? [Scope, Spec Assumptions]
- [ ] CHK020 Are the acceptance ids AC-1, AC-2 and AC-3 mapped to requirements? [Traceability, Spec §FR]

## Notes

- `/speckit-implement` reads these boxes and never changes them.
