# Guides Checklist: The guides name the batches that Offline doesn't stop (MG-4331)

**Purpose**: is it specified so that a person finds the exception where they look for it, and so that nothing else changes?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [x] CHK001 Is the exact sentence given, and each place where it stands? [Completeness, Spec §FR-001] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: docs/guides/ai-composer.md:30-32, docs/guides/privacy-security.md:225-226 (and 752-753), docs/cli/README.md:760-761. True: the command line gives the runner no mode check.)
- [x] CHK003 Is it stated how a person stops such a batch? [Completeness, Spec §FR-001, §SC-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: `factory stop`.)

## Requirement Clarity

- [x] CHK004 Is it clear which batches are meant: started from the command line, not in the studio? [Clarity, Spec §FR-004, §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-004, edge case 1.)
- [x] CHK005 Can a person without technical knowledge follow the sentence? [Clarity, Spec §Input] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Requirement Consistency

- [x] CHK006 Does the sentence fit with what the guides say about `studio critique` and a stored Offline? [Consistency, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: docs/cli/README.md:3655-3657.)
- [x] CHK007 Do "no text in the program changes" and the tooltip that goes too far fit together? [Consistency, Spec §FR-005, §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: The tooltip is panels.cpp:563, reported in the Assumptions.)

## Acceptance Criteria Quality

- [x] CHK008 Can "the behaviour does not change" be measured for both modes? [Measurability, Spec §SC-002, §SC-003] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Scenario and Edge Case Coverage

- [x] CHK009 Is it covered what happens to a song that was already sent when the batch is stopped? [Coverage, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge case 3.)

## Dependencies and Assumptions

- [x] CHK010 Is it stated that a later change of the behaviour is not decided here? [Assumption, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
