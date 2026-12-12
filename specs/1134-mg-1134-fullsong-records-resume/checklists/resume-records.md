# Resume and Records Requirements Checklist: FS-C fullsong records and resume

**Purpose**: Unit tests for the requirements text of resume safety, record alignment, kept songs and qualification
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement text meets the item; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is every setting that changes the requests or the limits listed in the settings line? [Completeness, Spec §FR-001]
- [x] CHK002 Are the settings that may differ between runs (output, songs root, work folder, keep-copy target) named as not recorded? [Completeness, Spec §Edge Cases]
- [x] CHK003 Is the moment the settings line reaches the disk (before the first dispatch) stated? [Completeness, Spec §FR-001]
- [x] CHK004 Are all three settings refusals (mismatch, missing, invalid) defined with codes and exit status? [Completeness, Spec §FR-002]
- [x] CHK005 Is every aisong field to be carried named with its type? [Completeness, Spec §FR-004, data-model.md]
- [x] CHK006 Is the kept-song path, index row and no-overwrite rule fully specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK007 Is "same settings" defined as an exact comparison of canonical text, with no tolerance? [Clarity, Spec §Clarifications]
- [x] CHK008 Are the three `generation.status` values defined by observable conditions? [Clarity, Spec §FR-005]
- [x] CHK009 Is the arm and unit of the kept song defined for runs with and without a brief id? [Clarity, Spec §FR-006]
- [x] CHK010 Is "planted stop" defined as the existing kill hook and the uncertain script, mock only? [Clarity, Spec §FR-008a]

## Requirement Consistency

- [x] CHK011 Is replay and no-resend defined by reference to MG-1127 FR-007 without restating it differently? [Consistency, Spec §FR-003]
- [x] CHK012 Does the song-cap stop code match MG-1127's (`real.song_cap`, `budget.credit_gate`)? [Consistency, Spec §FR-005]
- [x] CHK013 Do the local qualification rules agree between US4, FR-008 and research R7 (opt-in variable, skip 77)? [Consistency]
- [x] CHK014 Is the "earlier fields unchanged" rule consistent with MG-1127's FR-009 additions? [Consistency, Spec §FR-004]

## Scenario and Edge Coverage

- [x] CHK015 Is a stop between the settings line and the first dispatch covered? [Coverage, Spec §Edge Cases]
- [x] CHK016 Is a torn settings line distinguished from a torn last answer line? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Is a run that commits no song covered for both the record and the songs folder? [Coverage, Spec §US3]
- [x] CHK018 Is a songs folder write failure covered with its exit code and no side effect on other files? [Exception Flow, Spec §FR-007]
- [x] CHK019 Is a dry run's interaction with checkpoints stated? [Coverage, Spec §Edge Cases]

## Safety, Privacy and Non-Functional

- [x] CHK020 Is it stated that the settings line holds no path, key material or prompt text? [Privacy, Spec §FR-001]
- [x] CHK021 Is it stated that no qualification run reads a key file or sends to a paid provider? [Safety, Spec §FR-008]
- [x] CHK022 Is the protected-folder list (bin-root, freeze worktree, reserve build, MidiGenesis-out, holdout) stated for tests? [Safety, Spec §FR-009]
- [x] CHK023 Are the success criteria measurable (counts, hashes, 100% tables) for every story? [Measurability, Spec §SC-001..SC-006]
- [x] CHK024 Is each user story mapped to a named CTest? [Traceability, contracts/fullsong-records.md]

## Dependencies

- [x] CHK025 Is the dependency on MG-1127 (scripts, cap, replay, fields) and on MG-1133 options stated with a fallback? [Dependency, Spec §Assumptions]

## Review (2026-12-11)

25/25 met after two spec fixes: CHK016 found the Edge Cases calling a torn settings line "missing" while FR-002 calls
an unreadable first line "invalid" (Edge Cases now say `real.checkpoint_settings_invalid`); CHK010/CHK024 found the
kill-hook refusal code only in the contract (FR-008a now names `real.option_conflict`).
