# Performance Baseline Requirements Checklist: MG-542 Performance baseline

**Purpose**: Unit tests for the requirements of the studio performance baseline (metadata, p50/p95, memory, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that
implementation is complete. Generated unchecked for the lead (autonomous run; depth standard; audience PR reviewer).

## Requirement Completeness

- [x] CHK001 Are all six journeys (paint, edit, save, open, generate, playback) defined with a start and stop point for timing? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Is every metadata field needed to compare two runs listed (CPU, processors, memory, OS, compiler, Qt, configuration, platform, revision, time, load)? [Completeness, Spec §US2]
- [x] CHK003 Are the memory quantities to report (peak working set, peak private bytes) and their scope (one journey per process) specified? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK004 Is the storage location and format of the recorded baseline specified? [Completeness, Clarifications]
- [x] CHK005 Are the fixture song, compose request and audio region fixed so runs are repeatable? [Completeness, Spec §Assumptions, Plan]

## Requirement Clarity

- [x] CHK006 Is the percentile definition (nearest rank) stated so p50/p95 are unambiguous for small n? [Clarity, Research]
- [x] CHK007 Is "loaded host" quantified with a threshold and sampling window? [Clarity, Clarifications]
- [x] CHK008 Is "repeatable" defined (same output hash per repetition; two complete runs with a spread)? [Clarity, Spec §FR-003, §US3]

## Requirement Consistency

- [x] CHK009 Are repetition counts consistent between the clarification, FR-002 and the checker's baseline rule? [Consistency, Spec §FR-002, Contract]
- [x] CHK010 Is the statistic definition consistent with MG-289 and MG-430 so earlier numbers remain comparable? [Consistency, Research]

## Acceptance Criteria Quality

- [x] CHK011 Can each success criterion be checked from the recorded files alone? [Measurability, Spec §SC-001..SC-004]
- [x] CHK012 Are the negative cases the checker must reject enumerated? [Measurability, Spec §SC-004, Contract]

## Scenario and Edge Case Coverage

- [x] CHK013 Is the behaviour defined when one journey fails while others succeed? [Exception Flow, Clarifications]
- [x] CHK014 Are offscreen/no-display, no temp directory and storage failures addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Is a Debug-build report explicitly excluded from being a baseline? [Edge Case, Spec §US2]

## Non-Functional: privacy, network, durability, control

- [x] CHK016 Is it required that reports carry no user names, personal paths, keys or e-mail? [Privacy, Spec §FR-004]
- [x] CHK017 Is offline operation (no providers, no external synthesizer) required? [Network, Spec §FR-006]
- [x] CHK018 Are edits and saves required to use the studio's durable workspace path rather than direct storage writes? [Durability, Plan Constitution Check]
- [x] CHK019 Is it required that the user's own projects are never touched (temporary workspaces only)? [Data ownership, Spec §FR-007]
- [x] CHK020 Is it stated that lock/revision invariants and keyboard access are unaffected because no product behaviour changes? [Coverage, Spec §SC-005]

## Dependencies and Assumptions

- [x] CHK021 Is the absence of a designated reference host recorded as an owner blocker rather than assumed away? [Assumption, Clarifications]
- [x] CHK022 Are design targets explicitly excluded from assertion here and deferred to MG-544/MG-545? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured misses are reported as measured per the spec's met/missed contract, not hidden
