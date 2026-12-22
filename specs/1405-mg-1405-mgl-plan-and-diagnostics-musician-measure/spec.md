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

- Q: Which commands are "new briefs" that take the ranges route? → A: Every `midigenesis generate --prompt` run (the request it builds and the tempo note it prints); the lab P-text arm takes it too, so it stays equal to `generate --prompt` (MG-2603 parity, test cli.r6_studio_lab_commands); a request can ask for the earlier reading.
- Q: How does a lab arm request re-run a recorded prompt with the earlier reading? → A: With the field `tempo_words: "earlier"`; any other value is refused as a usage error, and a missing field takes the route of `generate --prompt`. (Implement-time correction: the first answer kept the MG-2603 route as the default, which broke the MG-2603 parity of P-text and `generate --prompt` in cli.r6_studio_lab_commands; runs of record are reproduced at their frozen revision.)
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

A stored request (a project's saved request) keeps its numeric tempo. A recorded experiment prompt re-run by the lab
arm with `tempo_words: "earlier"` keeps the earlier MG-2603 reading. Nothing stored changes.

**Why this priority**: provenance (owner rule "new songs only", MG-1544 / MG-3844).

**Independent Test**: run a lab arm with and without the earlier-route field; with it the tempo equals the MG-2603
value, without it the tempo equals `generate --prompt`; a stored project request replays byte-identically.

**Acceptance Scenarios**:

1. **Given** a lab arm request with `tempo_words: "earlier"`, **When** it re-runs a prompt with "slow", **Then** the
   tempo is the preset's lowest tempo as before.
2. **Given** the same request without the field, **Then** the tempo is in 60-80 BPM, as `generate --prompt` gives.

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
- **FR-005**: Stored requests MUST replay with their numeric tempo; a lab arm request with `tempo_words: "earlier"`
  MUST use the MG-2603 reading; a missing field means the route of `generate --prompt`; any other value is a usage error.
- **FR-006**: Every golden or test whose expected output changes for new briefs MUST be named in the report with old
  and new values.
- **FR-007**: Test `core.brief.tempo_words` MUST exist, pass and catch its planted fault (the preset tempo used for a
  word).

### Key Entities

- **Tempo word**: the word, its kind (slow, fast, upbeat, moderate) and its range.
- **Tempo route**: MG-2603 preset band (stored work) or MG-1405 ranges (new briefs).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every preset, "slow", "fast" and "upbeat" prompts give tempos inside 60-80, 130-160 and 110-130 BPM.
- **SC-002**: 100% of tempo notes for word tempos name the word and its range.
- **SC-003**: Replays of stored requests, and lab prompts run with `tempo_words: "earlier"`, equal their MG-2603 tempos (0 changes).

## Scope

- Built: AC-4.
- Proposed split (each stands alone, not built here): AC-1 ambiguous readings listed
  (`core.brief.ambiguous_readings_listed`), AC-2 follow-the-chords phrase mapped to FOLLOW HARMONY
  (`core.brief.follow_harmony_mapped`), AC-6 bar, tick and source line on every validation warning
  (`mgl.validate.warning_bar_tick_line`).

## Assumptions

- The ranges are those of the ledger acceptance; moderate words keep the preset default (not part of AC-4).
- Offline, no model calls; the core stays Qt-free.
