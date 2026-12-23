# Feature Specification: Tempo words set a tempo in a documented range (MG-1405, AC-4)

**Feature Branch**: `feat/r7-g047-mgl`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1405 (source CAP-0109, actor musician, artifact MGL plan and diagnostics). The ledger row has four
acceptance criteria: AC-1 (ambiguous brief readings listed), AC-2 (a follow-the-chords phrase gives FOLLOW HARMONY),
AC-4 (tempo words set a tempo inside a documented range) and AC-6 (every validation warning gives bar, tick and source
line). This feature builds AC-4. AC-1, AC-2 and AC-6 each stand alone and are proposed as a split (see Scope).

## Clarifications

### Session 2026-12-22

- Q: Which commands are "new briefs" that take the ranges route? → A: Every `midigenesis generate --prompt` run (the request it builds and the tempo note it prints) and every new lab arm request; both carry the stamp `tempo_words: "ranges"` when they are created, so P-text stays equal to `generate --prompt` (MG-2603 parity, test cli.r6_studio_lab_commands).
- Q: What does a lab arm request without `tempo_words` mean? → A: (Lead correction 2026-12-22, replacing the implement-time correction that made a missing field follow the ranges and added `tempo_words: "earlier"`.) A missing field is the earlier MG-2603 reading, so recorded lab requests and prompts replay unchanged; `"ranges"` is the only accepted value and selects the new route; any other value (including `"earlier"`) is the usage error lab.usage.tempo_words.
- Q: Where is the stamp written and read? → A: A new lab arm request (created through the lab library, which the studio lab command uses unchanged) carries `tempo_words: "ranges"`, and the P-text and P-hint manifests record it; a stored manifest read back as a request keeps a missing field missing, and its replay omits the field, so it is byte-identical to the recorded output. `generate --prompt --project` stores the stamp in the project metadata (`tempoWords`). src/cli/studio is not changed.
- Q: Which words count as slow and fast? → A: The existing MG-2603 lists: slow = slow, slowly, laid back, laid-back, largo, adagio; fast = fast, quick, up-tempo, uptempo, allegro, presto; "upbeat" moves from fast to its own kind.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - "slow", "fast" and "upbeat" give a tempo in a known range (Priority: P1)

A musician runs `midigenesis generate --prompt "a slow blues"` without a number. Today the tempo word reads the
genre preset's band (its lowest, highest or default tempo), so "slow" can mean 90 BPM in one genre and 60 in another,
and "upbeat" is treated as "fast". The musician wants the word to mean the same range everywhere.

**Why this priority**: it is AC-4, the part of MG-1405 the lead scheduled.

**Independent Test**: generate from prompts with each word and read the tempo note and the song tempo.

**Acceptance Scenarios**:

1. **Given** a prompt with "slow" and no tempo number, **When** the musician generates, **Then** the tempo is between
   60 and 80 BPM and the tempo note says it came from the word "slow" and its 60-80 BPM range.
2. **Given** a prompt with "fast", **Then** the tempo is between 130 and 160 BPM, with a note naming the word and range.
3. **Given** a prompt with "upbeat", **Then** the tempo is between 110 and 130 BPM, with a note naming the word and range.
4. **Given** a prompt with a stated number and a tempo word, **Then** the stated number wins and the unused word is
   announced, as today.

---

### User Story 2 - Stored work replays unchanged (Priority: P1)

A stored request (a project's saved request) keeps its numeric tempo. A recorded lab arm request has no `tempo_words`
field, so its re-run keeps the earlier MG-2603 reading. Nothing stored changes.

**Why this priority**: provenance (owner rule "new songs only", MG-1544 / MG-3844).

**Independent Test**: run a lab arm with and without `tempo_words: "ranges"`; without it the tempo equals the MG-2603
value, with it (every new request) the tempo equals `generate --prompt`; a stored lab request without the field
replays byte-identically (same MIDI bytes, same JSON).

**Acceptance Scenarios**:

1. **Given** a stored lab arm request without `tempo_words`, **When** it re-runs a prompt with "slow", **Then** the
   tempo is the preset's lowest tempo as before and the MIDI and result JSON equal the recorded ones byte for byte.
2. **Given** a new lab arm request (stamped `tempo_words: "ranges"`), **Then** the tempo is in 60-80 BPM, as
   `generate --prompt` gives, and its manifest records `tempo_words: "ranges"`.
3. **Given** a lab arm request with `tempo_words` set to any value other than `"ranges"`, **Then** it is refused with
   lab.usage.tempo_words.

### Edge Cases

- A preset whose band lies outside a range: the value is the preset value clamped into the range (for example a
  preset low of 50 gives 60 for "slow"; a preset high of 180 gives 160 for "fast").
- "moderate" words (mid-tempo, moderato, andante, medium tempo) are not part of AC-4: they keep the preset default.
- "up-tempo" and "uptempo" stay "fast" words; only "upbeat" becomes its own word with the 110-130 range.
- Several tempo words: the first one is used and the others are listed, as today.
- The `--tempo` option still overrides everything.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For a new brief, "slow" (and its slow synonyms) MUST give a tempo in 60-80 BPM: the preset's lowest
  tempo clamped into that range.
- **FR-002**: For a new brief, "fast" (and its fast synonyms) MUST give a tempo in 130-160 BPM: the preset's highest
  tempo clamped into that range.
- **FR-003**: For a new brief, "upbeat" MUST give a tempo in 110-130 BPM: the preset's default tempo clamped into
  that range.
- **FR-004**: The tempo note MUST say the value came from a tempo word and name the word, its range and the preset.
- **FR-005**: Stored requests MUST replay with their numeric tempo; a lab arm request without `tempo_words` MUST use
  the MG-2603 reading and replay byte-identically; `tempo_words: "ranges"` selects the new route; any other value is
  the usage error lab.usage.tempo_words.
- **FR-008**: New requests MUST carry `tempo_words: "ranges"` from the moment they are created: every new lab arm
  request (recorded in the P-text and P-hint manifests) and every `generate --prompt --project` (project metadata
  `tempoWords`).
- **FR-006**: Every golden or test whose expected output changes for new briefs MUST be named in the report with old
  and new values.
- **FR-007**: Test `core.brief.tempo_words` MUST exist, pass and catch its planted fault (the preset tempo used for a
  word).

### Key Entities

- **Tempo word**: the word, its kind (slow, fast, upbeat, moderate) and its range.
- **Tempo route**: MG-2603 preset band (stored work, a missing `tempo_words`) or MG-1405 ranges (new briefs, stamped
  `tempo_words: "ranges"`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every preset, "slow", "fast" and "upbeat" prompts give tempos inside 60-80, 130-160 and 110-130 BPM.
- **SC-002**: 100% of tempo notes for word tempos name the word and its range.
- **SC-003**: Replays of stored requests, and stored lab requests without `tempo_words`, equal their MG-2603 output byte for byte (0 changes).

## Scope

- Built: AC-4.
- Proposed split (each stands alone, not built here): AC-1 ambiguous readings listed
  (`core.brief.ambiguous_readings_listed`), AC-2 follow-the-chords phrase mapped to FOLLOW HARMONY
  (`core.brief.follow_harmony_mapped`), AC-6 bar, tick and source line on every validation warning
  (`mgl.validate.warning_bar_tick_line`).

## Assumptions

- The ranges are those of the ledger acceptance; moderate words keep the preset default (not part of AC-4).
- Offline, no model calls; the core stays Qt-free.
