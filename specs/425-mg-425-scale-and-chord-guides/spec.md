# Feature Specification: MG-425 Scale and chord guides

**Feature Branch**: `worktree-agent-af14609098ad1970f` (spec directory `425-mg-425-scale-and-chord-guides`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-425 Scale and chord guides: Highlight key/scale and current chord tones without modifying notes. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Variable harmony and color-independent markings; disable option. Preserve existing functionality and approved Round 3 decisions."

**Context**: Songs carry a key with key changes by bar and a chord progression. The layered roll shows pitches but
not which rows belong to the current scale or the chord sounding at a given time. This feature draws guides behind the
notes: scale rows and chord-tone rows, following key and chord changes along the timeline, with pattern and text
markings that do not rely on colour, and a way to switch each guide off. Notes are never changed.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Are guides on when the roll opens? → A: The roll starts with both guides off (like snapping, MG-417), so existing views and pixel fixtures are unchanged until the host or the musician turns them on (K / J or the API); the guide settings themselves default to "on" when a host enables guides as a set.
- Q: Where do guides sit in the drawing order? → A: Right after the background rows and before grid lines and notes, so notes, outlines and labels are drawn over them; chord symbols and key names go in the label layer at the top of the view.
- Q: How are pitch classes of a key and a chord obtained? → A: The key's scale comes from the theory library's scale table by name and tonic; a chord uses its stored pitch classes (root added if missing); chord root from the stored root.
- Q: How is "variable harmony" demonstrated? → A: A Qt-free randomized check builds songs with random key changes (random bars, tonics and scales) and random progressions, computes the guide segments for random viewports, and compares every marked (row, x-span) against an independent brute-force reference per pixel column; plus fixed examples (C major then A minor at bar 3; Dm7 G7 Cmaj7).
- Q: How is "colour-independent" demonstrated? → A: Every guide batch in the draw list uses a non-solid pattern or an outline, and every chord/key region has a text label; the check asserts that no guide rectangle is solid-fill without outline and that the text labels match the regions.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the scale (Priority: P1)

Rows whose pitch class belongs to the current key's scale are marked behind the notes (dotted pattern); the tonic rows
are additionally outlined. Where the key changes (at a bar), the marked rows change from that bar on. A text label at
each key region's start names the key ("D dorian").

**Why this priority**: Core of the feature; variable harmony.

**Independent Test**: For songs with random key changes, every marked row segment equals the scale of the key in
force for that time span, and no other rows are marked.

**Acceptance Scenarios**:

1. **Given** C major, **Then** rows of C D E F G A B are marked and C rows outlined; C#, D#, F#, G#, A# rows are not.
2. **Given** a change to A minor at bar 3, **Then** from bar 3 on the marked rows are those of A natural minor and A rows are outlined, and a label "A minor" starts there.

---

### User Story 2 - See the chord tones (Priority: P1)

For each chord in the progression, the rows of its pitch classes are marked with a diagonal pattern for the chord's
time span, the chord root additionally with a thick outline, and the chord symbol is written at the chord's start.

**Why this priority**: Core of the feature; current chord tones over variable harmony.

**Independent Test**: For random progressions, chord-tone segments equal each chord's pitch classes over its span;
between chords nothing is marked.

---

### User Story 3 - Switch guides off (Priority: P1)

The musician can switch the scale guide and the chord guide off and on independently (keys and API). With both off
the roll draws exactly what it drew before this feature.

**Why this priority**: Acceptance criterion "disable option".

**Independent Test**: With guides off the draw output is identical to the output without the feature; with guides on
the note rectangles are identical to guides off (only background marks differ).

---

### User Story 4 - Accessible description (Priority: P2)

The roll's accessible description states the key and chord at the view's left edge (or the note cursor), e.g. "Guides:
key C major; chord Dm7 (D F A C)."

### Edge Cases

- Unknown scale name: no scale guide for that region and the description says "unknown scale".
- A chord without pitch classes: only its root is marked (if known); a chord of zero length is ignored.
- Overlapping chords: the later-starting chord replaces the earlier one from its start.
- Guides outside the visible area are not drawn (bounded drawing work).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Scale guides MUST mark, for each key region (initial key, then each key change from its bar), the rows of the scale's pitch classes over that region's visible time span, with a dotted pattern, and outline tonic rows.
- **FR-002**: Chord guides MUST mark, for each chord, the rows of its pitch classes over its time span with a diagonal pattern, outline root rows, and write the chord symbol at its start.
- **FR-003**: Key labels MUST name each key region at its start.
- **FR-004**: Scale and chord guides MUST be switchable independently (keys K scale, J chord, and an API; the roll starts with both off); with both off the draw output MUST equal the pre-feature output.
- **FR-005**: Guides MUST never change notes, selection or the song; note drawing MUST be identical with guides on and off.
- **FR-006**: Markings MUST be distinguishable without colour (pattern, outline, text).
- **FR-007**: The accessible description MUST state the guide state and the key and chord at the reference position.

### Non-functional Requirements

- **NFR-001**: Guide computation and drawing commands MUST be Qt-free core logic in the draw list.
- **NFR-002**: Drawing work MUST be bounded by the visible area (at most one segment per visible region and row).
- **NFR-003**: No network, no persistence of guide settings beyond view state.

### Non-goals

- Snapping notes to the scale, fold-to-scale row hiding, chord detection from notes, Roman-numeral analysis display.

### Error states

- Unknown scale name: scale guide skipped for that region, stated in the description (no failure).

### Data ownership

- Key, key changes and chords are read from the song only; guide settings are view state.

### Key Entities

- **Guide segment**: time span, kind (scale or chord), marked pitch classes, emphasised pitch class (tonic or root), label.
- **Guide settings**: scale on/off, chord on/off.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For at least 1,000 random songs (key changes and progressions), 100% of marked row segments equal the reference scale/chord pitch classes over the right spans.
- **SC-002**: With guides off, 100% of draw outputs equal the outputs without guides; with guides on, 100% of note rectangles are unchanged.
- **SC-003**: Every guide mark carries a non-colour cue (pattern, outline or text); 0 marks are colour-only.

## Assumptions

- Conventions per sources in range S610..S619 (two for this feature).
- Keys K (scale) and J (chord) are unused in the roll today.
