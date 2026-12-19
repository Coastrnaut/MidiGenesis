# Feature Specification: MG-1486 Playability profile (polyphony and hand span by bar and note)

**Feature Branch**: `feat/g016-evaluation` (spec folder `1486-mg-1486-evaluation-metric-catalog-and-calibration-musician-guard`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger acceptance of MG-1486 (AC-1): "Beyond pitch range (already reported per note with bar by MG-618), the playability check uses the instrument profile table to list notes that exceed the instrument's simultaneous-note limit or hand span, each by bar and note. Test core.analysis.playability_profile [fail: Violations are counted without bar and note, or polyphony above the instrument's limit is not reported.]"

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: no blocking questions); each answer is the recommended default, recorded as a reversible decision.

- Q: Do notes held over from an earlier onset count toward the hand span at a later onset? → A: Yes; the hand groups cover every pitch of the part sounding at the onset, held or new, since the hands must hold them.
- Q: When a polyphony or hand-span violation lasts over several onsets, is each onset's new note listed, or only the first? → A: Each note whose onset is over the limit is listed; a held chord adds no further finding until another note starts.
- Q: Should the report also list range violations? → A: No; range stays with the MG-618 hard gate, and this report states it does not repeat them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See every note a player could not play at once (Priority: P1)

As a musician I want the playability check to list each note that makes a part sound more notes together than its instrument can play, with the bar, beat and note name, so I can fix exactly those chords.

**Why this priority**: This is the acceptance of MG-1486; a count without a location is the named failure.

**Independent Test**: A planted song whose flute (one note at a time) plays a two-note chord in bar 3 and whose violin (two notes) plays a three-note chord in bar 5 reports those notes, located, with the limit used.

**Acceptance Scenarios**:

1. **Given** a part on an instrument whose simultaneous-note limit is N, **When** more than N of its notes sound at the onset of a note, **Then** that note is listed with the part, the 1-based bar and beat, its pitch name, the number of notes sounding and the limit N.
2. **Given** a part that never exceeds its limit, **When** the check runs, **Then** no polyphony finding is listed for it.

---

### User Story 2 - See keyboard chords wider than two hands (Priority: P1)

As a musician I want the check to list keyboard notes whose chord cannot be covered by two hands of the instrument's hand span, located by bar and note, so I can revoice them.

**Why this priority**: Hand span is the second half of the acceptance.

**Independent Test**: A planted piano part with a chord C2, C4, C6 (three groups more than a hand span apart) reports its notes; a chord C3, E3, G3, C5, E5 (two hands) reports nothing.

**Acceptance Scenarios**:

1. **Given** a keyboard part whose sounding pitches at a note's onset need more than two hands of the hand span, **When** the check runs, **Then** each note starting at that onset is listed with bar, beat, pitch name, the hands needed and the span used.
2. **Given** a non-keyboard part, **When** the check runs, **Then** no hand-span finding is listed for it, and the report says hand span was not checked for that part.

---

### User Story 3 - Nothing else changes (Priority: P2)

As a musician relying on the existing hard gate and scores, I want this report to be separate, so the gate's verdicts, its range reasons (MG-618) and every metric value stay as they were.

**Independent Test**: The hard gate output and the metric values of a song are the same before and after the feature (the report is a new, read-only reading).

**Acceptance Scenarios**:

1. **Given** any song, **When** the playability report is produced, **Then** the song is unchanged and no hard-gate reason or metric value changes.

### Edge Cases

- Drum and percussion parts (role drums or percussion, or MIDI channel 10) are skipped: they have no simultaneous-note limit in this sense.
- Notes of zero length never sound and are ignored.
- A note that ends exactly when another starts is not sounding at that onset (sounding means start <= t < end).
- Several notes starting together over the limit: every one of them is listed (each is a note the person may move).
- A part whose program has no catalogued instrument uses the role default, and the report names which instrument and source (program or role default) it used, as MG-618 does.
- An empty song gives an empty report with zero counts.
- Pitch range is not repeated here: it stays with the MG-618 hard gate.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report resolves each pitched part to an instrument through the instrument table by role and GM program (the MG-618 rule: catalogued instrument with that role and program, else the role default) and records the instrument name and the source.
- **FR-002**: For each note of positive length of a pitched part, the report counts the part's notes sounding at that note's onset; when the count is above the instrument's simultaneous-note limit, the note is listed as a polyphony finding.
- **FR-003**: A hand-span table gives, for keyboard instruments only (acoustic_piano and electric_piano), the number of hands (2) and the span one hand reaches (14 semitones, a major ninth; a playable estimate). For a keyboard part, at each note's onset the sounding pitches are split from the lowest upward into hand groups, each group spanning at most the hand span; when more groups than hands are needed, the note is listed as a hand-span finding with the hands needed.
- **FR-004**: Every finding carries the part name, the 1-based bar and beat of the onset, the pitch and its name (for example C4), the measured value (notes sounding or hands needed), the limit used and the instrument name.
- **FR-005**: The report also gives, per part, the instrument used, its source, whether hand span was checked, and the polyphony and hand-span finding counts; and totals for the song.
- **FR-006**: The report has a plain-text form: one line per finding, then one line per part with its counts, then the totals line.
- **FR-007**: The report is read-only and deterministic: the song is unchanged, and the same song gives the same report. Findings are ordered by onset, then part order, then pitch.
- **FR-008**: The hard gate (MG-618), the instrument table entries, every metric value and the locked CHART are unchanged.

### Key Entities

- **Playability finding**: kind (polyphony or hand span), part, bar, beat, tick, pitch, pitch name, measured value, limit, instrument.
- **Part summary**: part, instrument, source, hand span checked, counts.
- **Playability report**: findings, part summaries, totals.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted song every over-limit note (polyphony and hand span) is listed with a bar, a beat and a note name; no finding lacks a location (100%).
- **SC-002**: Polyphony above the instrument's limit is reported for every part with a finite limit in the planted song (flute and violin), and no finding is reported for parts within their limit.
- **SC-003**: The backlog test `core.analysis.playability_profile` passes.
- **SC-004**: No existing test, golden or fingerprint changes.

## Assumptions

- The playability check named in the acceptance is this new report; the MG-618 hard gate keeps range only, so no existing verdict changes.
- The hand span of 14 semitones per hand and two hands are playable estimates for keyboards, recorded in the table beside the instrument table; other instruments have no hand-span entry and are not checked for it.
- Polyphony counts include held notes of the same part (a sustained note plus a new note on a one-note instrument is a violation).
- Delivery is a Qt-free core reading with its backlog test (as MG-1471's located line clash report); no CLI, MCP or studio surface is added in this feature.
