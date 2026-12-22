# Disclosure Accuracy and Privacy Checklist: MG-1317 (part 1 of 2)

**Purpose**: Review whether the requirements say exactly what the musician is told, when, and what is never recorded
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement text sufficient for that item; it does not mean the
work is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Is the mode change alert required exactly once per change, with no alert when the mode is unchanged? [Completeness, Spec §FR-001, §FR-002]
  - Met: FR-001 "one provider alert", FR-002 "No alert when the mode is unchanged", SC-001.
- [x] CHK002 - Are labels defined for all three network modes and the hosts that are listed? [Completeness, Spec §FR-001, Plan step 1]
  - Met: FR-001 names Offline, This computer only, Approved remote hosts; data-model NetworkModeChange lists the
    allowlist hosts of the new mode, only for approved remote hosts.
- [x] CHK003 - Are all three reset reasons (damaged text, unknown version, invalid list) named, and is a missing list excluded? [Completeness, Spec §FR-003]
  - Met: Story 2 scenario 1 and Key Entities name the reasons; FR-003 "a missing list is not a reset"; data-model
    ProviderProfilesState defines Absent separately.
- [x] CHK004 - Is "handed to a provider" defined so that requests refused by consent, budget or privacy are never listed? [Completeness, Spec §FR-004, Edge Cases]
  - Met: Edge Cases "a refused request ... was not sent and is not listed"; plan step 3 and research R3 count at the
    adapter, below every refusing layer.
- [x] CHK005 - Are notes, song details (metadata) and tool arguments each defined in countable terms? [Completeness, Spec Assumptions]
  - Met: Assumptions list the song detail fields and "note events count as notes"; data-model RequestShare defines
    notes, fields, tool arguments (calls plus results) and free text only.

## Requirement Clarity

- [x] CHK006 - Is a destination's identity (provider, host, mock) defined, including two models on one host and a loopback server? [Clarity, Spec Edge Cases]
  - Met: Edge Cases AC-3 (two models one destination, 127.0.0.1 its own); data-model DestinationKey equality on
    provider, host and mock.
- [x] CHK007 - Is the offline role rule (distinct roles, last outcome, mock not offline) stated without ambiguity? [Clarity, Spec §FR-006]
  - Met: FR-006 and Clarifications Q4; Edge Cases AC-4 "counts once, by its last outcome".
- [x] CHK008 - Are both required parts of the start screen text (from this computer, only after connecting) stated? [Clarity, Spec §FR-007]
  - Met: FR-007; contract "Start screen" gives the two phrases; Story 5 scenario 2 rejects either missing.

## Requirement Consistency

- [x] CHK009 - Is the offline session wording consistent between the Edge Cases and the data model (same condition, same text)? [Consistency, Spec Edge Cases, data-model]
  - Fixed at review: Edge Cases said "no role outcome"; now "an offline session (started with no provider, or
    reopened)", matching data-model OfflineRoles and plan step 4 (`providerMode_ == "offline"`).
- [x] CHK010 - Is "this studio session" for the send list the same scope in the spec, the plan and the data model? [Consistency, Spec §FR-004, data-model]
  - Fixed at review: plan and data-model said "program run"; all three now say this studio window's run (Edge Cases
    "AC-3 scope").

## Scenario and Edge Case Coverage

- [x] CHK011 - Is the disconnect direction (remote to offline) and a failed save covered for the mode alert? [Coverage, Spec Edge Cases]
  - Met: Edge Cases AC-1 covers both; research R1 explains why one comparison covers disconnect.
- [x] CHK012 - Is the reset alert limited to once per studio session and is writing the stored list on read excluded? [Coverage, Spec §FR-003, Clarifications]
  - Met: FR-003 "one alert per session" and "Reading never rewrites the stored text"; Clarifications Q2.
- [x] CHK013 - Is the empty send list (nothing sent) given its own text? [Coverage, Spec Story 3 scenario 3]
  - Met: Story 3 scenario 3; data-model DestinationRow "Nothing was sent this session."
- [x] CHK014 - Does each of the five acceptance stories name a planted skip-the-step case that must be rejected? [Coverage, Spec §FR-008, §SC-005]
  - Met: Stories 1-5 each end with a planted scenario; FR-008, SC-005 (5 of 5).

## Privacy and Non-Functional

- [x] CHK015 - Is the record limited to counts and field names, never note values, text or tool argument values, and kept in memory only? [Privacy, Spec §FR-005]
  - Met: FR-005; data-model RequestShare "Never holds values or text"; plan Constitution Check privacy line.
- [x] CHK016 - Are mock destinations required to be labelled mock and never counted as real models? [Privacy, Spec Edge Cases, §FR-009]
  - Met: Edge Cases AC-3 "listed as mock, never as a real model"; data-model text "(mock, not a real model)"; FR-006
    mock outcomes are not offline.
- [x] CHK017 - Is it stated how the alerts reach screen reader users? [Accessibility, Spec Clarifications]
  - Met: Clarifications Q1 (alert center: status line, screen reader announcement, history); contract gives the
    Provider studio label an accessible name.
- [x] CHK018 - Is it stated that tests use no network and planted settings only? [Non-Functional, Spec §FR-009]
  - Met: FR-009; quickstart names scripted providers, planted INI files and a planted detection result.

## Notes

- Review notes are added under each item as it is ticked.
