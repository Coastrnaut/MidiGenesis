# MIDI Input Requirements Quality Checklist: MG-521 MIDI input

**Purpose**: Reviewer audit of requirement quality for MIDI input: explicit device choice, no automatic recording, disconnect handling, evidence separation, privacy and network, and keyboard access
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Is the condition under which a device may be opened stated, along with what counts as an explicit choice? [Completeness, Spec §FR-001, §FR-008]
- [x] CHK002 Are all input states (off, connected, lost, failed) listed, with the text the musician sees for each? [Completeness, Spec §FR-003]
- [x] CHK003 Are the classes of incoming messages that are offered, and those that are dropped, enumerated? [Completeness, Spec §FR-005]
- [x] CHK004 Is it stated what is persisted (the device name only) and where, and that nothing is stored in the song or workspace? [Completeness, Spec §FR-008, Clarifications]

## Requirement Clarity

- [x] CHK005 Is "no automatic recording" defined as no change to the song, its undo history or its workspace revision? [Clarity, Spec §FR-006]
- [x] CHK006 Is the presence-check interval quantified (2 seconds) and are its triggers named? [Clarity, Spec §FR-011]
- [x] CHK007 Is the native interface choice named and justified against the alternatives (Windows MIDI Services SDK, WinRT)? [Clarity, Clarifications, research.md D1]
- [x] CHK008 Is device identity defined by name rather than index, with a rule for duplicate names? [Clarity, Spec Edge Cases]

## Requirement Consistency

- [x] CHK009 Is "no silent switch to another device" consistent across the loss, missing-device and startup scenarios? [Consistency, Spec §FR-004, US3]
- [x] CHK010 Are the evidence labels (MOCK, API-ENUMERATION, ACTUAL) consistent between the spec, research and quickstart? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK011 Can SC-001 through SC-004 be measured with a mock adapter, without real hardware? [Measurability, Spec §SC-001..004]
- [x] CHK012 Is the volume used to show that the song does not change specified (1,000 messages)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK013 Are requirements defined for the case where no devices are present? [Coverage, Spec Edge Cases]
- [x] CHK014 Is the busy device (held by another program) covered, with a user-facing reason? [Coverage, Spec US3]
- [x] CHK015 Is recovery after a loss (an explicit new choice) specified? [Recovery, Spec §FR-011]
- [x] CHK016 Is behaviour on studio close and on a repeated close specified? [Edge Case, Spec Edge Cases]
- [x] CHK017 Is delivery after a close or a loss (late, in-flight messages) addressed? [Edge Case, Spec §SC-002]

## Non-Functional Requirements

- [x] CHK018 Is the absence of network use for MIDI input stated? [Security, Spec §FR-010]
- [x] CHK019 Is the boundary that the composition core does not depend on the platform MIDI API stated? [Architecture, Spec §FR-010]
- [x] CHK020 Are keyboard operation, accessible names and focus-less status announcements required for the dialog? [Accessibility, Spec §FR-009, US4]
- [x] CHK021 Is it addressed whether incoming MIDI is personal data that is logged or stored? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK022 Is the assumption that the agent machine may have no MIDI device documented, with the real-device check marked owner-pending? [Assumption, Spec Assumptions]
- [x] CHK023 Is live monitoring (hearing the notes) explicitly excluded, with a reason? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent note: CHK021 was a gap. Incoming MIDI is kept only in memory as a count and the last message; it is not logged or written to disk. The spec states this in FR-006 and Key Entities, and the privacy statement was added to FR-010. Boxes remain unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; user-chosen device opening, single-step recording, safe reset on every stop path, byte-identical guided export and non-focus-stealing status cross-checked against mock-device tests.
