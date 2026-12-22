# Feature Specification: Section-level preference between takes (MG-2546)

**Feature Branch**: `feat/r7-g136-roles`
**Created**: 2026-12-22
**Status**: Draft
**Extends**: MG-504 Preference feedback (passed). Ledger AC-1: "record section level preference between take @
preference-record" (test `backlog.r8_273.ac01`).

## Input terms

- **Take**: a stored candidate of one task (MG-363), for example two versions of the bass part the person is comparing.
- **Whole-take choice**: the MG-504 choice between two takes: first preferred, second preferred or no preference, with an
  optional reason.
- **Section choice**: the same choice made for one named section of the song (for example the chorus) instead of the
  whole take.
- **Section label**: the label of a section of the song, as shown to the person.
- **Active choice**: a choice recorded after the task's latest reset.

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: Which section labels count as "present in a take"? → A: The labels of the sections in each take's own song (the stored candidate version); both takes must have a section with exactly that label.
- Q: Does the reset record change? → A: No. The reset record keeps its MG-504 shape; its retired count now includes the section choices it retires.
- Q: What does the section summary say in plain words? → A: The MG-504 sentence with "for section <label>" after "for this task", so the person sees which section the counts belong to; it is still their stated preference, not a quality measure.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Prefer one take in the chorus and the other in the verse (Priority: P1)

The person compares two takes of the bass. The verse of take 1 is better, but the chorus of take 2 is better. They record
"take 1" for the verse and "take 2" for the chorus, each with an optional reason. Each choice is kept for its section and
does not count as a whole-take choice.

**Why this priority**: this is AC-1.

**Independent Test**: two stored takes of one task with sections verse and chorus; two section choices and one whole-take
choice recorded.

**Acceptance Scenarios**:

1. **Given** two takes of one task, **When** the person records "first" for section `verse`, **Then** the choice is stored
   with that section and listed among the active choices of `verse`.
2. **Given** a section label that one of the takes does not have, **When** the person records a choice for it, **Then**
   it is refused with `orch.preference.section` and nothing is stored.
3. **Given** section choices and whole-take choices, **When** the whole-take choices or summary are read, **Then** only
   the whole-take choices are seen, exactly as before.
4. **Given** section choices, **When** the summary of section `chorus` is read, **Then** it counts only that section's
   choices per take and fits the local Bradley-Terry model on them, with its sufficiency label.
5. **Given** an agent, **When** it tries to record a section choice, **Then** it is refused with
   `orch.preference.not_permitted`.

---

### User Story 2 - Old choices and reset keep working (Priority: P1)

Choices stored before this feature are whole-take choices. A whole-take choice recorded now is stored exactly as before.
Resetting the task's preferences retires its section choices too; the music and every take stay.

**Why this priority**: stored projects must replay unchanged.

**Independent Test**: a stored record written without a section; a whole-take choice recorded now compared byte for byte
with the MG-504 payload; a reset after mixed choices.

**Acceptance Scenarios**:

1. **Given** a stored choice without a section, **When** read, **Then** it is a whole-take choice.
2. **Given** a whole-take choice recorded now, **When** its stored payload is read, **Then** it has no section field and
   equals the MG-504 payload byte for byte.
3. **Given** whole-take and section choices, **When** the person resets the task, **Then** no choice of any section stays
   active, the reset counts every retired choice, and every take is unchanged.
4. **Given** only section choices, **When** the person resets, **Then** the reset is allowed (not a no-op).

---

### Edge Cases

- Section labels are compared exactly (case-sensitive), as shown in the song.
- An empty section label means a whole-take choice.
- A label longer than 64 bytes or with a line break is refused with `orch.preference.section`.
- Readers of an unknown section return no choices and a summary with zero choices.
- The same two takes in reversed order for a section are a separate choice, as for whole takes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A choice MUST accept an optional section label; empty means the whole take.
- **FR-002**: A section label MUST name a section present (exact label) in the song of each of the two takes; otherwise the choice is refused with
  `orch.preference.section` and nothing is stored. Labels are 1..64 bytes without line breaks.
- **FR-003**: The stored choice MUST carry the section only when one was given; a whole-take payload MUST be
  byte-identical to MG-504.
- **FR-004**: A stored choice without a section MUST read as a whole-take choice.
- **FR-005**: Every whole-take reader (active choices, summary, and the MG-506 ranking, listening import, revision
  request and comparison journey that use them) MUST see only whole-take choices.
- **FR-006**: The core MUST list one section's active choices and summarise them (tallies per take, Bradley-Terry fit,
  sufficiency and the same plain-words label naming the section).
- **FR-007**: A reset of the task MUST retire whole-take and section choices together and count all of them; a reset with
  only section choices active MUST be allowed.
- **FR-008**: Only the person records section choices; they stay local, never in a role context or provider payload.
- **FR-009**: No provider call, no metric, no network; the takes, versions and music are never changed.

### Key Entities

- **Section choice**: a whole-take choice plus a section label.

## Success Criteria *(mandatory)*

- **SC-001**: In the fixture, 2 of 2 section choices are listed under their own sections and 0 of them under the whole
  take; 1 of 1 whole-take choice is listed under the whole take only.
- **SC-002**: The whole-take payload is byte-identical to the MG-504 payload (1 of 1).
- **SC-003**: Every refusal (unknown section, bad label, agent) stores nothing (event count unchanged).
- **SC-004**: The MG-504 check and the readers' checks (MG-506 ranking, listening import, revision request, comparison
  journey) pass unchanged.

## Assumptions

- The studio preference panel (GUI) is another slot's area; showing section choices there is proposed as a split.
- No command-line or musical-tool surface records preferences today; adding one is proposed as a split.
