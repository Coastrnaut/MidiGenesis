# Replay Fingerprint Checklist: A replay notices a different tool result (MG-4170)

**Purpose**: Unit tests for the requirements of the versioned request fingerprint and the replay comparison
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer who did not write the spec judged the item met. Boxes are left open for that reader.

## Requirement Completeness

- [x] CHK001 - Are all parts of a tool call and a tool result that the version-2 fingerprint covers named (id, name, input; the answered call, content, error flag)? [Completeness, Spec §FR-001] (right, rechecks/round3-boxes-l.md: FR-001)
- [x] CHK002 - Is it stated which parts of a turn are never fingerprinted (the opaque answer blocks)? [Completeness, Spec §Edge Cases] (right, rechecks/round3-boxes-l.md: Edge Cases 2)
- [x] CHK003 - Is the behaviour for an audit record with an unknown fingerprint version defined, including the error code? [Completeness, Spec §FR-004] (right, rechecks/round3-boxes-l.md: FR-004 and Edge Cases 4, `audit.format`)
- [x] CHK004 - Are all other users of the version-1 fingerprint listed by name, so "keep their values" can be checked? [Completeness, Spec §FR-006] (right, rechecks/round3-boxes-l.md: FR-006 names four; the reader found no other caller in src/)

## Requirement Clarity

- [x] CHK005 - Is "the replay stops" defined by the code and exit the person sees and by what is not staged? [Clarity, Spec §US1] (right, rechecks/round3-boxes-l.md: US1-AC2 `replay.diverged`, command code, exit 10, nothing staged)
- [x] CHK006 - Is "say which version they carry" defined by where the version appears (record field, divergence message)? [Clarity, Spec §FR-003, §FR-005] (right, rechecks/round3-boxes-l.md: FR-003 the field, FR-005 the message)

## Requirement Consistency

- [x] CHK007 - Do FR-002 (tool-free equal) and FR-001 (tool parts added) agree on when the tool keys are present? [Consistency, Spec §FR-001, §FR-002] (right, rechecks/round3-boxes-l.md: last half sentence of FR-001, and FR-002)
- [x] CHK008 - Do the clarification on tool call ids and the assumption on fresh identifiers in tool results agree on what counts as a divergence? [Consistency, Spec §Clarifications, §Assumptions] (right, rechecks/round3-boxes-l.md: Clarifications 1, ids come from the recorded answers; last assumption, fresh ids in results stop it)

## Acceptance Criteria Quality

- [x] CHK009 - Is a planted fault named for AC-1 that makes its test fail? [Acceptance Criteria, Spec §SC-004] (right, rechecks/round3-boxes-l.md: SC-004)
- [x] CHK010 - Is the positive control (the unchanged song replays) required, so a drifting test cannot pass by always diverging? [Measurability, Spec §SC-002] (right, rechecks/round3-boxes-l.md: SC-002, US1-AC1)
- [x] CHK011 - Can "audits written before the change are read" be measured against a named kind of file (no version field)? [Measurability, Spec §SC-003] (right, rechecks/round3-boxes-l.md: SC-003, records without `request_hash_version`)

## Scenario Coverage

- [x] CHK012 - Is the user's way (the studio role run with a replay provider) the primary scenario, not only a library call? [Coverage, Spec §US1] (right, rechecks/round3-boxes-l.md: US1 text and Independent Test)
- [x] CHK013 - Is the limit of a version-1 record that had tool results stated (a different tool result cannot be noticed)? [Coverage, Spec §Edge Cases] (right, rechecks/round3-boxes-l.md: Edge Cases 3)

## Non-Functional Requirements

- [x] CHK014 - Is it stated that the fingerprint holds no prompt, answer or tool text and that the recorded-fields guide lists the new field? [Privacy, Spec §FR-007] (right, rechecks/round3-boxes-l.md: FR-007, both halves)
- [x] CHK015 - Is the audit format number's behaviour (unchanged, older readers) stated? [Compatibility, Spec §Edge Cases] (right, rechecks/round3-boxes-l.md: Edge Cases 5)

## Dependencies & Assumptions

- [x] CHK016 - Is the assumption that the role run builds the same first request on replay stated and tied to a check? [Assumption, Spec §Assumptions] (right, rechecks/round3-boxes-l.md: Assumptions 2, tied to SC-002)
- [x] CHK017 - Is the scope boundary with MG-4171 (audit writing and transcript redaction) stated? [Dependency, Spec §Assumptions] (right, rechecks/round3-boxes-l.md: Assumptions 4)

## A Redacted Recording (2026-12-23)

- [x] CHK018 - Is it stated what the message must say when an earlier answer was redacted at recording time, and which cause it must leave out? [Clarity, Spec §FR-008] (right, rechecks/round3-boxes-l.md: last sentence of FR-008, US1-AC4)
- [x] CHK019 - Is it stated that such a replay still stops, and why it can't run to its end? [Completeness, Spec §Clarifications 2026-12-23] (right, rechecks/round3-boxes-l.md: Clarifications 2026-12-23, second question; US1-AC4)
- [x] CHK020 - Does the requirement avoid claiming that the redaction is the only possible cause (the song may have changed too)? [Clarity, Spec §FR-008] (right, rechecks/round3-boxes-l.md: FR-008 "can differ even if the song is unchanged"; Clarifications "as a cause")
- [x] CHK021 - Are both forms of the message covered, the one for tool parts and the one for prompt or text? [Coverage, Spec §FR-008, §SC-007] (right, rechecks/round3-boxes-l.md: FR-008 "either message"; SC-007 has two tool calls and one answer text)
- [x] CHK022 - Is the behaviour of version-1 recordings with a redacted tool call stated? [Coverage, Spec §Clarifications 2026-12-23] (right, rechecks/round3-boxes-l.md: Clarifications 2026-12-23, last sentence)
- [x] CHK023 - Which public page names this behaviour, and does it change with this feature? [Completeness, Plan, docs/guides/ai-composer.md "Transcripts and replay", docs/cli/README.md replay file] (right, rechecks/round3-boxes-l.md: plan.md source list names both pages; both changed)

## Notes

- Judged by a reader who did not write the spec, before the id is recorded.
