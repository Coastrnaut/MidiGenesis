# Seed and Versions Checklist: MG-4138

**Purpose**: Requirements quality for version compatibility, byte identity, refusal wording and planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement written well enough; it does not mean the code is done. Boxes are
left open for the reader.

## Version compatibility

- [x] CHK001 Does the spec state what a version other than 1 does today, with its code and exit code? [Completeness, Spec Input] (reader acac, 2026-12-23: right)
- [x] CHK002 Is the absent `version` key defined as version 1? [Clarity, Gap] (reader acac, 2026-12-23: right)
- [x] CHK003 Are versions other than 1 and 2 defined after the change? [Coverage, Spec Edge Cases] (reader acac, 2026-12-23: right)
- [x] CHK004 Is it stated which version the checkpoint and the report carry for a version 2 file? [Completeness, Spec Clarifications] (reader acac, 2026-12-23: right)
- [x] CHK005 Is the resume of a version 2 campaign specified, including what its copy campaign.json holds? [Coverage, Spec §FR-004] (reader acac, 2026-12-23: right)

## Byte identity

- [x] CHK006 Is "the same bytes as today" bounded by a list of the files it covers and the one that changes? [Clarity, Spec §FR-002] (reader acac, 2026-12-23: right)
- [x] CHK007 Are the pins named that must stay unchanged, with the test that holds them? [Traceability, Spec §SC-003] (reader acac, 2026-12-23: right)
- [x] CHK008 Is the claim that no pin covers campaign_report.json backed by a reference? [Assumption, Plan Constitution Check] (reader acac, 2026-12-23: right)
- [x] CHK009 Is the equality of version 1 and version 2 output for a job without seed limited to the files that can be equal? [Clarity, Spec §FR-005] (reader acac, 2026-12-23: right)

## Note and refusal wording

- [x] CHK010 Is the note's exact sentence given, with each value it names? [Clarity, Spec §FR-001] (reader acac, 2026-12-23: right)
- [x] CHK011 Is the channel of the note specified for both the first run and `--resume`? [Completeness, Spec Clarifications] (reader acac, 2026-12-23: right)
- [x] CHK012 Is the refusal's exact message given, and does it name evolutionSeed? [Clarity, Spec §FR-003] (reader acac, 2026-12-23: right)
- [x] CHK013 Are both spellings of a seed (shorthand and request.seed) covered by the refusal? [Coverage, Spec §FR-003] (reader acac, 2026-12-23: right)
- [x] CHK014 Is "before any file is written" defined for the output folder? [Measurability, Spec §FR-003] (reader acac, 2026-12-23: right)
- [x] CHK015 Is the note on resume of a version 1 copy, which always holds a request seed, described as intended? [Consistency, Spec Edge Cases] (reader acac, 2026-12-23: right)

## Planted faults and tests

- [x] CHK016 Is one planted fault defined per version, and is each "today's silent field"? [Completeness, Spec §FR-007] (reader acac, 2026-12-23: right)
- [x] CHK017 Is it stated how each planted fault is fed to the test and what rejection means? [Clarity, Contract C-3] (gate 4c review 2026-12-25: open, outside reader: contract C-3 says what each fault holds but not how it is fed to the test or what rejected means, and it lacks the parts both and v1_resume that SC-004 counts (they exist only in tests/cli/campaign_seed.cmake:13-15)) (2026-12-25: contract C-3 now has the parts both, v1_resume and rejected and says how a fault is fed and what rejected means; judged met by the outside reader CLOSE-3B, 2026-12-25)
- [x] CHK018 Is every acceptance scenario on the user's way (the command line), with zero network? [Coverage, Spec §FR-008] (reader acac, 2026-12-23: right)
- [x] CHK019 Is the song kind the change covers named (campaign files, not staged campaigns)? [Scope, Spec Assumptions] (reader acac, 2026-12-23: right)
- [x] CHK020 Are the acceptance ids AC-1, AC-2 and AC-3 mapped to requirements? [Traceability, Spec §FR] (reader acac, 2026-12-23: right)

## Notes

- `/speckit-implement` reads these boxes and never changes them.
