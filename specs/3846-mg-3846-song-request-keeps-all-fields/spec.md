# Feature Specification: Stored song request keeps chord snap, section tension and end tempo (MG-3846)

**Feature Branch**: `feat/g-findings-2`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3846. The stored song request (the compose request written into packages and reproducibility manifests) drops chord_snap (role engine parameter), the section tension and the end tempo (MG-2550), so a replay from the stored request differs from the original. Store them and read them back; old requests without them read as before. AC-1: a song made with chord snap, section tension and an end tempo replays byte-identically from its stored request; a request saved before this change replays as before; a planted drop of each field is caught."

## Clarifications

### Session 2026-12-21

- Q: Should the stored request keep every role engine parameter, or only chord snap? → A: Only chord snap (beside the drum rules it already keeps); keeping every parameter would change what other stored requests mean and is reported as a follow-up finding (autonomous default, smallest change that meets the acceptance).
- Q: Must an explicit chord snap of 0 be stored? → A: Yes: any chord snap value a role carries is stored, so "set to 0" and "not set" stay distinct on replay.
- Q: Where does the "before" text for byte-identity come from? → A: The test writes a request without the three fields and compares its stored text with a literal copy of the text the earlier code wrote for it, and the existing package and manifest goldens are left unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Replay a song made with chord snap, tension and an end tempo (Priority: P1)

A musician makes a song from an AI or built-in plan (the lead runs with chord snap on, the sections carry a declared
tension) with an accelerando to an end tempo, and exports it. Later they, or a reviewer, rebuild the song from the
request stored with it (the reproducibility check). The rebuilt song is the same song: its MIDI is byte-identical.

**Why this priority**: the stored request is the record of how a song was made; a replay that silently differs breaks
reproduction claims.

**Independent Test**: compose a song from a request with chord snap on the lead, a tension on each section and an end
tempo; store the request; read it back; compose again; compare the MIDI bytes.

**Acceptance Scenarios**:

1. **Given** a request with chord snap 1 on the lead, a tension on every section and an end tempo, **When** it is stored
   and read back, **Then** the read request has the same chord snap, tensions and end tempo, and the song it composes has
   byte-identical MIDI to the original.
2. **Given** the reproducibility manifest of such a song, **When** the reproduction check runs, **Then** it reports
   identical canonical MIDI.
3. **Given** a planted store that drops one of the three fields (each in turn), **When** the replay check runs, **Then**
   it reports the difference for that field.

---

### User Story 2 - Old stored requests replay as before (Priority: P1)

A stored request written before this change (without the new fields) still reads into the same request and composes the
same song as before.

**Why this priority**: existing packages and manifests must stay valid.

**Independent Test**: read a request text without the new fields; check that chord snap is absent, no section has a
tension, there is no end tempo, and that a request without these fields is stored with exactly the same text as before.

**Acceptance Scenarios**:

1. **Given** a stored request without the new fields, **When** it is read, **Then** the request has no chord snap, no
   section tension and no end tempo, and composes the same song as before.
2. **Given** a request that does not use any of the three fields, **When** it is stored, **Then** the stored text is
   byte-identical to the text written before this change.

### Edge Cases

- A tension on only some sections: only those sections store and read back a tension.
- An end tempo equal to the start tempo: stored and read back as given (the composer already treats it as steady).
- Chord snap on a role other than the lead, or a value other than 1: stored per role with its value.
- Chord snap 0 explicitly set: stored, since an explicit 0 can differ from "not set" for engines that default to on.
- Other role engine parameters (besides chord snap and the existing drum rules): out of scope, listed as a finding.
- A stored value of the wrong type (text where a number belongs): read as absent, as other fields are today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The stored request MUST record the end tempo when it is set, and reading it back MUST restore it.
- **FR-002**: The stored request MUST record each section's declared tension when it is set, and reading it back MUST
  restore it for that section only.
- **FR-003**: The stored request MUST record chord snap per role, with its value, whenever a role carries it, and reading
  it back MUST restore it on the same role.
- **FR-004**: A request that uses none of the three fields MUST be stored with exactly the text written before this
  change, so existing packages, manifests and goldens stay byte-identical.
- **FR-005**: A stored request without the new fields MUST read into the same request as before.
- **FR-006**: The replay check MUST include a planted drop of each field and report each as a difference.

### Key Entities

- **Stored song request**: the record of a compose request kept with a song (package and reproducibility manifest).
  Gains: end tempo, per-section tension, per-role chord snap.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A song made with all three fields replays from its stored request with byte-identical MIDI (1 of 1).
- **SC-002**: 3 of 3 planted single-field drops are caught.
- **SC-003**: 0 changed bytes in the stored text of a request that uses none of the fields; 0 existing goldens change.
- **SC-004**: An old stored request reads into a request equal to the one read before this change.

## Assumptions

- The stored request text is versionless today and gains only optional fields written when set, so no version bump.
- Every route that stores a request (package export, reproducibility manifest) uses the same store and read functions.
- Other fields the stored request does not keep today (for example the final-chorus lift and recipe roles) are out of
  scope and reported as a follow-up finding.
