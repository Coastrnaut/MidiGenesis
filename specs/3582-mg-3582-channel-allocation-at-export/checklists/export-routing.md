# Export Routing Checklist: Channel allocation at export

**Purpose**: Unit tests for the requirements of MG-3582 (channels, ports, compatibility, source routes)
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met. Reviewed by the feature agent against spec.md, plan.md and contracts/channel-plan.md before analyze.

## Requirement Completeness

- [x] CHK001 Is "compatible" defined by concrete properties (instrument, controller list, same-key overlap), including empty lanes and drums? [Completeness, Spec §Clarifications]
- [x] CHK002 Is the placement order (document channel, free, compatible share, next port) written down, including replayed lanes? [Completeness, Spec §Clarifications, §FR-004]
- [x] CHK003 Are the refusal codes and their message contents (ports needed, first lane) specified? [Completeness, Spec §FR-005, Contract]
- [x] CHK004 Is a source route defined as both parts or none, with the read-time refusal for half a route? [Completeness, Spec §FR-007] (fixed in review: the spec allowed a port without a channel)

## Requirement Clarity

- [x] CHK005 Is "port" defined (0-based, one song or file per port) and its default (1) stated? [Clarity, Spec §Clarifications, Data model]
- [x] CHK006 Is "needed ports" in the refusal defined as what the rule would use with no limit? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 Is FR-004 (keep document channels) consistent with MGL's 15-channel allocation and CHANNELS REPEAT? [Consistency, Spec §US3, Research]
- [x] CHK008 Is SC-002's exception for replayed routes consistent with FR-007? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001..SC-004 countable (ports, pairs, percent of channels, bytes)? [Measurability]
- [x] CHK010 Does each user story have Given/When/Then and an independent test? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [x] CHK011 Are invalid document channels, an empty song, a second incompatible drum lane and a too-high source port covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Are bend-only and note-clash-only differences covered separately? [Coverage, Spec §US2]

## Dependencies and Assumptions

- [x] CHK013 Is it stated that wiring into CLI, studio and MCP export is out of scope and handed to the lead? [Dependency, Spec §Clarifications, §Assumptions]
- [x] CHK014 Is the byte-identity of songs without routes stated and tied to a requirement? [Assumption, Spec §SC-004]
