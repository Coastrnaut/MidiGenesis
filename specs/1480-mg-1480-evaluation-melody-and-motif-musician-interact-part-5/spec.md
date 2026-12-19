# Feature Specification: Theme search across transforms and roles

**Feature Branch**: `feat/g015-evaluation`

**Created**: 2026-12-19

**Status**: Draft

**Input**: MG-1480 (ledger AC-5): "Searching for the musician's own theme finds transformed fragments (transposed, inverted,
rhythmically varied) and fragments in other roles." Test `core.theme_search.transforms_and_roles` [fail: only exact
matches in the theme's own track are found]. Split part 5 of CAP-0151 (artifact: theme search); actor: musician.

## Clarifications

### Session 2026-12-19

Autonomous run: each answer is a documented, reversible lead default.

- Q: How is the musician's theme given to the search? → A: As a list of notes (as in MG-680/687): the caller passes the selected notes; the search takes the highest note per onset.
- Q: Which role name does a hit carry? → A: The track's role as the score names it (lead, bass, pad, chords, strings, ...), the same text the score's role names use.
- Q: Are retrograde statements in scope? → A: No; only the inversion is added here (retrograde stays a later id), which matches the AC's list.
- Q: Which options does the search take? → A: The MG-680 development options, unchanged and applied to both the direct and the inverted search; they are echoed in the report.
- Q: Is the source excluded from the hit list? → A: No; it is listed once with `source: true` so the musician sees the reference place.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find every place my theme comes back (Priority: P1)

A musician selects their theme (a few notes of the lead) and asks where it recurs. The search lists every place in the
song where the theme or a fragment of it sounds: exactly, transposed, inverted (intervals mirrored), with a changed rhythm,
stretched or compressed, with added notes, and in any track and voice (bass, pads, strings), each with its track, the
track's role, the voice, the bar and beat, the kind of transform and how many theme notes match.

**Why this priority**: today the detectors find transposed, re-rhythmed and inner-voice restatements (MG-680, MG-687) but
not inverted ones, and they do not name the role of the track, so a musician cannot see the theme's life across the band.

**Independent Test**: plant a theme in a lead track and plant, elsewhere, a transposed statement in the lead, an inverted
statement in a string track, a re-rhythmed fragment in the bass, and an unrelated line; search and read the report.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** the theme is searched, **Then** the report contains a transposed hit in the lead, an
   inverted hit in the strings track (role named), and a rhythmically varied or fragment hit in the bass track (role bass).
2. **Given** the planted unrelated line, **When** searched, **Then** no hit is reported there.
3. **Given** the same song and theme, **When** searched twice, **Then** the reports are identical.
4. **Given** a theme of fewer than 3 or more than 64 notes, or a song with no pitched track, **When** searched, **Then** the
   search refuses with the existing MG-680 error codes.

---

### User Story 2 - Tell plain and inverted statements apart (Priority: P2)

Each hit says whether it was found as the theme itself (direct) or as its inversion, and gives the transform type of
MG-680 (exact, transposed, augmented, diminished, varied, re_rhythmed, fragmented, reharmonised); inverted hits use the type
`inverted` (or `inverted_<type>` for a developed inversion, e.g. `inverted_fragmented`).

**Acceptance Scenarios**:

1. **Given** a hit that matches both directly and inverted at the same place, **When** reported, **Then** only the direct
   reading is listed.

### Edge Cases

- A theme whose inversion equals a transposition of itself (a symmetric theme): the direct reading is kept, the inverted
  duplicate dropped.
- The theme's own position is reported once as the source.
- Drum and percussion tracks are never searched (no pitch), as in MG-687.
- Voice crossings: each voice line follows pitch rank (MG-687's known limit is kept).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The theme search MUST run the MG-687 all-voices search on the theme and on its inversion (each pitch mirrored
  around the theme's first pitch, same onsets and durations; if a mirrored pitch leaves 0..127 the whole inverted theme is
  moved by whole octaves into range), over every pitched track and voice.
- **FR-002**: Each hit MUST carry track index and name, the track's role name, the voice, bar, beat, start and end tick,
  semitones, matched and theme note counts, the transform family (`direct` or `inverted`) and the type: the MG-680 type for
  direct hits; `inverted` for an inverted exact or transposed hit; `inverted_<type>` for any other inverted type.
- **FR-003**: An inverted hit at the same track, voice and start tick as a direct hit MUST be dropped.
- **FR-004**: The inverted search MUST never mark a source; the source is the direct search's.
- **FR-005**: Hits MUST be ordered by start tick, then track index, then voice order, then family (direct first), then type.
- **FR-006**: The report MUST be a versioned JSON document (`midigenesis.theme_search_report.v1`) with the theme size, the
  options and the hits; the search is deterministic, offline and in the Qt-free core.
- **FR-007**: The MG-680 and MG-687 reports and thresholds MUST stay unchanged; no CHART rule or metric changes.

### Key Entities

- **Theme search hit**: one recurrence of the theme with track, role, voice, place, family and type.
- **Theme search report**: theme size and the ordered hits.

## Success Criteria *(mandatory)*

- **SC-001**: On the planted song, the search finds the transposed lead statement, the inverted strings statement and the
  varied bass fragment, each with the right role, and nothing in the unrelated line.
- **SC-002**: The MG-680 detector alone on the same song finds none of the strings or bass statements (the fail case).
- **SC-003**: Repeated searches give byte-identical reports.

## Assumptions

- Inversion is diatonic-agnostic (chromatic mirror); a tonal inversion that changes some interval by a semitone is found as
  `inverted_varied` only when the MG-680 varied rule accepts it.
- No CLI or MCP command is added here; the search is a core capability for the studio, CLI and MCP to call.
