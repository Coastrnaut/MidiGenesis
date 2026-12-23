# Replay Fingerprint Checklist: A replay notices a different tool result (MG-4170)

**Purpose**: Unit tests for the requirements of the versioned request fingerprint and the replay comparison
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer who did not write the spec judged the item met. Boxes are left open for that reader.

## Requirement Completeness

- [ ] CHK001 - Are all parts of a tool call and a tool result that the version-2 fingerprint covers named (id, name, input; the answered call, content, error flag)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is it stated which parts of a turn are never fingerprinted (the opaque answer blocks)? [Completeness, Spec §Edge Cases]
- [ ] CHK003 - Is the behaviour for an audit record with an unknown fingerprint version defined, including the error code? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are all other users of the version-1 fingerprint listed by name, so "keep their values" can be checked? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 - Is "the replay stops" defined by the code and exit the person sees and by what is not staged? [Clarity, Spec §US1]
- [ ] CHK006 - Is "say which version they carry" defined by where the version appears (record field, divergence message)? [Clarity, Spec §FR-003, §FR-005]

## Requirement Consistency

- [ ] CHK007 - Do FR-002 (tool-free equal) and FR-001 (tool parts added) agree on when the tool keys are present? [Consistency, Spec §FR-001, §FR-002]
- [ ] CHK008 - Do the clarification on tool call ids and the assumption on fresh identifiers in tool results agree on what counts as a divergence? [Consistency, Spec §Clarifications, §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK009 - Is a planted fault named for AC-1 that makes its test fail? [Acceptance Criteria, Spec §SC-004]
- [ ] CHK010 - Is the positive control (the unchanged song replays) required, so a drifting test cannot pass by always diverging? [Measurability, Spec §SC-002]
- [ ] CHK011 - Can "audits written before the change are read" be measured against a named kind of file (no version field)? [Measurability, Spec §SC-003]

## Scenario Coverage

- [ ] CHK012 - Is the user's way (the studio role run with a replay provider) the primary scenario, not only a library call? [Coverage, Spec §US1]
- [ ] CHK013 - Is the limit of a version-1 record that had tool results stated (a different tool result cannot be noticed)? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK014 - Is it stated that the fingerprint holds no prompt, answer or tool text and that the recorded-fields guide lists the new field? [Privacy, Spec §FR-007]
- [ ] CHK015 - Is the audit format number's behaviour (unchanged, older readers) stated? [Compatibility, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK016 - Is the assumption that the role run builds the same first request on replay stated and tied to a check? [Assumption, Spec §Assumptions]
- [ ] CHK017 - Is the scope boundary with MG-4171 (audit writing and transcript redaction) stated? [Dependency, Spec §Assumptions]

## A Redacted Recording (2026-12-23)

- [ ] CHK018 - Is it stated what the message must say when an earlier answer was redacted at recording time, and which cause it must leave out? [Clarity, Spec §FR-008]
- [ ] CHK019 - Is it stated that such a replay still stops, and why it can't run to its end? [Completeness, Spec §Clarifications 2026-12-23]
- [ ] CHK020 - Does the requirement avoid claiming that the redaction is the only possible cause (the song may have changed too)? [Clarity, Spec §FR-008]
- [ ] CHK021 - Are both forms of the message covered, the one for tool parts and the one for prompt or text? [Coverage, Spec §FR-008, §SC-007]
- [ ] CHK022 - Is the behaviour of version-1 recordings with a redacted tool call stated? [Coverage, Spec §Clarifications 2026-12-23]
- [ ] CHK023 - Which public page names this behaviour, and does it change with this feature? [Completeness, Plan, docs/guides/ai-composer.md "Transcripts and replay", docs/cli/README.md replay file]

## Notes

- Judged by a reader who did not write the spec, before the id is recorded.
