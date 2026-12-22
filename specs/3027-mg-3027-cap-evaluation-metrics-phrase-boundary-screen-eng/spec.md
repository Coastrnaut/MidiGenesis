# Feature Specification: MG-3027 Phrase boundaries shown with their reasons and real durations

**Feature Branch**: `feat/spec-ahead-5`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3027 (capability evaluation-metrics, phrase-boundary screen). AC-1: "inferred breaks and actual durations shown" (CX012-0206). AC-2: "inferred boundaries shown; cadence without rest handled" (CX012-0201). For each, a planted run where it does not hold must be rejected.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which melody line does the report read? → A: The one the phrase-length metric reads: the Lead-role tracks, else the Theme tracks, else the pitched track with the highest mean pitch, top note per onset, notes with length only; the report names its source (lead, theme, fallback or none).
- Q: Which cadence kinds count as a cadence boundary? → A: Every kind the section-boundary reading names as a cadence (PAC, IAC, HC, PC, DC); "none" and "unknown" (with its reason) are shown, but are not cadence boundaries.
- Q: Which cadence reading is used? → A: The existing section-boundary cadence labels (closing, open or unknown per section end, from the section-end cadence reading with the key in force), the same reading the studio's boundary cadence panel shows; it has fewer unknowns than the seam cadence and adds no new check. (Revised at plan: the first default named the seam check settings.)
- Q: Where does the report appear? → A: As a `phrases` part of the normal `midigenesis analyze` output for any song analyze reads (.mgproj, MGL or MIDI); it is left out of `analyze --all`, which stays byte-identical.
- Q: In what unit are durations and rests shown? → A: Quarter notes (unrounded, as the metric), plus start and end as bar and beat; the rest before a phrase is its first onset minus the latest note end of the phrase before.

## Background

The form metrics already split the melody line into phrases: a new phrase starts when a note begins at least one beat (the beat of the bar where that note starts) after every earlier note has ended (a rest of at least one beat). The phrase lengths feed the phrase-length metric, but nobody can see where the breaks fell, how long each phrase really lasted or how long each rest was. A phrase that ends on a cadence and runs straight into the next one with no rest is not split at all, and nothing tells the reader that.

The ledger text is short. This spec takes its smallest testable reading: a read-only phrase report beside the existing analysis that lists the phrases exactly as the metric sees them, with where each starts and ends, its real duration and the rest before it, and separately lists the section ends where a cadence closes a phrase without a rest. The metric and every stored value stay exactly as they are.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where the phrases break and how long they last (Priority: P1)

A person analysing a song sees each melody phrase with its start and end (bar and beat), its real duration in beats, and the length of the rest that started it.

**Why this priority**: AC-1; without it the phrase-length metric cannot be checked by eye.

**Independent Test**: a planted 8-bar melody in 4/4 (no sections needed) with three phrases: 1:1 to 3:1 (8 quarters), a 1-beat rest, 3:2 to 5:1 (7 quarters), a 2-beat rest, 5:3 to 9:1 (14 quarters).

**Acceptance Scenarios**:

1. **Given** the planted melody, **When** it is analysed, **Then** the report lists 3 phrases, each with start, end and real duration, the second and third with the rest length before them (1 and 2 beats), and the phrase lengths equal the ones the phrase-length metric reads.
2. **Given** a melody whose gap is half a beat, **When** it is analysed, **Then** no break is shown there (the gap is under one beat) and the phrase runs through it.

---

### User Story 2 - See cadences that close a phrase without a rest (Priority: P2)

A person sees the section ends where the section-boundary cadence reading finds a cadence and the melody goes on with no rest, marked as a boundary of their own kind, so a phrase that closes on a cadence is not hidden inside a longer one.

**Why this priority**: AC-2 ("cadence without rest handled").

**Independent Test**: a planted 2-section song (A bars 1-4, B bars 5-8) in C major whose A section ends on an authentic cadence (G7 in bar 4 beats 1-2, C from bar 4 beat 3, melody top note C from bar 4 beat 3 to the end of bar 4) while the next melody note starts at bar 5 beat 1, so there is no rest.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** it is analysed, **Then** the report shows one cadence boundary at bar 5 with the cadence kind, marked "no rest", inside the one rest-split phrase that spans it, and the rest-split phrases are unchanged.
2. **Given** the same song with a one-beat rest before bar 5, **When** it is analysed, **Then** the bar-5 boundary is a rest break and the cadence is shown on it, not as a separate no-rest boundary.

---

### Edge Cases

- No melody line or no notes with length: the report is shown with source none, the note "no melody" and no phrases; section ends are listed with their kind and the join song_end for the last, and the join "none" for the others (there is no melody to join).
- A melody with one phrase: one phrase, no rest before it.
- Section ends where the reading finds no cadence (none) or cannot decide (unknown, with its reason): no cadence boundary; the kind or reason is shown.
- A song without sections: the section-boundary reading uses its 8-bar windows; the report names them as windows. The last section or window ends the song: it is marked "song end", neither rest nor no rest.
- A metre change: beats are counted in the beat of the bar where they fall, as the metric does.
- The full analysis listing (all metrics) is unchanged; the report appears only in the normal analysis view.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The normal analysis view (not the full listing) MUST show a phrase report for any song it reads, listing the phrases of the melody line the phrase-length metric reads (Lead-role tracks, else Theme tracks, else the pitched track with the highest mean pitch) split by the rule the phrase-length metric uses (a rest of at least one beat), in order.
- **FR-002**: Each phrase MUST show its start and end (bar and beat), its real duration in quarter notes (end of its latest note minus its first onset), and, from the second phrase on, the rest length before it in quarter notes (its first onset minus the latest note end of the phrase before).
- **FR-003**: The phrase durations MUST equal, value for value, the phrase lengths the phrase-length metric reads.
- **FR-004**: The report MUST list every section end (or 8-bar window end) with the kind and label of the section-boundary cadence reading. A section end of kind PAC, IAC, HC, PC or DC is a cadence boundary. Every section end gets a join: "song end" for the last one; otherwise "no rest" when the first melody onset at or after the section end does not start a rest-split phrase (the boundary then names the phrase that runs through it), and "rest" when it does; "none" when there is no melody.
- **FR-005**: A section end whose kind is none, or unknown (reasons no_change, silent, unlabelled, no_key), MUST show the kind or reason and count as no cadence boundary.
- **FR-006**: No metric value, metric meaning, stored project or song, and no line of the full analysis listing changes; the report is read-only.
- **FR-007**: The feature's test MUST reject three planted wrong reports, each made from the real report by one edit: a phrase duration that differs from the metric's length; a rest break shown for a gap under one beat; a no-rest cadence boundary missing on the planted song of US2.

### Key Entities

- **Phrase**: start, end, real duration, rest before.
- **Cadence boundary**: section end, cadence kind or reason, rest or no rest.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted melody of US1 the report shows exactly 3 phrases with durations 8, 7 and 14 quarter notes and rests 1 and 2 before phrases 2 and 3; the durations equal the metric's phrase lengths.
- **SC-002**: On the planted song of US2, exactly one no-rest cadence boundary is shown, and with the added rest it becomes a rest boundary.
- **SC-003**: Each planted wrong report of FR-007 is rejected: 3 of 3.
- **SC-004**: The full analysis listing and every metric value of the existing metric tests stay byte-identical.

## Assumptions

- "Inferred breaks" are the breaks of the existing phrase rule; the report does not invent a second rule for the metric.
- "Cadence without rest handled" means shown as a boundary of its own kind; changing the phrase-length metric to split at cadences would change what a metric means, which needs a new metric version and a registry row: that is marked "needs research or owner ruling" and is not planned here.
- The cadence reading is the existing section-boundary cadence labels; no new cadence rule.
- The window part (a phrase lane in the studio) is a later split for the studio window slot.

## Notes

- Size: about 2.5-3 hours. Split proposed: MG-3027a (US1, about 1.5 h) and MG-3027b (US2, about 1.5 h); MG-3027-gui for the studio window slot.
- Ruling needed only for the optional metric change named in Assumptions.
