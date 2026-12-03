# Feature Specification: Harmony-aware themes

**Feature Branch**: `feat/mg-620-harmony-aware-themes` (spec dir `specs/620-mg-620-harmony-aware-themes`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-620 Harmony-aware themes: Warn when a THEME's length does not divide the harmony loop
of the sections it plays in, and add an optional FOLLOW HARMONY realization that snaps strong-beat theme notes to the
nearest chord tone or transposes the theme per chord (research EP-2). Acceptance: The validator warns on a mismatched
theme; FOLLOW HARMONY raises strong-beat chord fit to at least 0.9 on a pinned copy of the pre-repair corpus pop hook
(49% before); songs without it compile byte-identically."

## Context and evidence

- Research EP-2 (`docs/lab/engineering-plan.md`): THEMEs loop verbatim and ignore the chords; the corpus pop hook
  lands on chord tones on 49% of strong beats (`docs/lab/songs/TRIAL.md`). The song-craft register row for MG-620
  (`docs/round5/research/song-craft-register.md`) cites S1120: verse melodies often depart from the harmony, so any
  fit-raising realization stays optional.
- MGL already accepts `FOLLOW HARMONY [name]` on a track (MG-147); the compiler records it and reports
  `mgl.compile.unrealized` ("FOLLOW is not realized"). Engines already follow the plan harmony.
- MG-619 plan lint (`lint.theme.loop_length`, `lint.theme.strong_beat_chord`) checks themes before compile but only
  for whole-bar themes; MG-615 tags tiled theme notes with their motif id; MG-616 pinned the unchanged pre-repair pop
  song in `tests/fixtures/round5/pre-repair/` for this feature.
- Predecessor MG-619 is merged; MG-617 (whole-melody metrics, `IN <SECTION> { THEME }`) runs in parallel and edits
  the parser elsewhere (divergence note in plan.md).

## Clarifications

### Session 2026-12-03

Resolved autonomously (owner rule: routine reversible decisions use documented defaults; no owner blocker).

- Q: Does the loop-length warning still appear when the theme track already follows the harmony? → A: Yes; the phrase
  still restarts over different chords. Its hint suggests FOLLOW HARMONY only when the track does not follow yet.
- Q: Is anything persisted or sent when a theme follows the harmony? → A: No. The realization is a pure compile step;
  the mode lives only in the plan text (and its JSON form); workspace, revision and lock semantics are those of any
  compile (locked base notes and tracks are kept exactly).
- Q: Which chords does the realization read when harmonies modulate or the base composition has locked chords? → A:
  The score chord track after the harmony stage (the chords that actually sound, locked base chords included); the
  transposition reference is the plan's start key.
- Q: When is the loop-length warning not applicable? → A: When the section's harmony (its HARMONY or `main`) is not
  declared, the theme is empty or rest-only, or the cell is muted or engine-driven; one warning per (theme, harmony).
- Q: Does this feature change any corpus song or its lint counts silently? → A: No corpus plan is edited. If the
  aligned loop rule changes the MG-616 lint counts, the test is updated with the reason in the same commit.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Warned about a theme that drifts against the harmony loop (Priority: P1)

A person or an agent validating an MGL plan (`midigenesis mgl validate`, the studio's validation, MCP `mgl.validate`)
is told when a THEME played by a theme track does not fit the harmony loop of a section it plays in (neither length
is a whole multiple of the other), so the melody would start each cycle over a different chord. The warning names
the theme, the harmony, both lengths, the track and a fix.

**Why this priority**: it is the cheapest fix for the 49% case and needs no new musical behaviour.

**Independent Test**: validate the pinned pre-repair pop song and a fixture with a fitting theme; compare warnings.

**Acceptance Scenarios**:

1. **Given** the pre-repair pop song (1.5-bar HOOK over the 4-bar `chorus` loop), **When** validated, **Then** one
   warning names HOOK, `chorus`, 3/2 whole notes and 4 whole notes, track HOOK_LINE, and the plan stays valid.
2. **Given** a 2-bar theme over a 4-bar loop, or an 8-bar theme over a 4-bar loop, **When** validated, **Then** no
   such warning.
3. **Given** the same theme on a track with an ENGINE (theme ignored) or a muted cell, **When** validated, **Then**
   no such warning.

---

### User Story 2 - A hook that follows the chords on strong beats (Priority: P1)

The plan author adds `FOLLOW HARMONY` to a theme track. On compile, every theme note that starts on a strong beat
(beat 1, and beat 3 in 4/4) and is not a tone of the chord sounding there moves to the nearest chord tone; other
notes, rhythm and the motif tag stay as written.

**Why this priority**: it is the EP-2 acceptance (strong-beat chord fit at least 0.9 on the pinned pop hook).

**Independent Test**: compile the pinned pop song with `FOLLOW HARMONY` added to HOOK_LINE and measure strong-beat
chord fit of HOOK_LINE with the lab definition (`docs/lab/songs/fit.py`).

**Acceptance Scenarios**:

1. **Given** the pinned pre-repair pop song, **When** compiled unchanged, **Then** HOOK_LINE strong-beat chord fit is
   the recorded baseline (about 0.49) and the MIDI matches the pinned hash.
2. **Given** the same song with `FOLLOW HARMONY` on HOOK_LINE, **When** compiled, **Then** HOOK_LINE strong-beat chord
   fit is at least 0.9 and only strong-beat pitches differ from the unfollowed compile.
3. **Given** a strong-beat note exactly between two chord tones, **When** snapped, **Then** the result is
   deterministic (documented tie rule).

---

### User Story 3 - A theme transposed with each chord (Priority: P2)

The author writes `FOLLOW HARMONY <name> TRANSPOSE` to move the whole theme with the chords: each theme note is moved
diatonically by the scale steps from the key's tonic to the root of the chord sounding at the note's start, using the
smallest such move.

**Why this priority**: the second EP-2 option; it keeps the theme's shape (a sequence) instead of bending single notes.

**Independent Test**: compile a fixture theme written over the tonic chord through I-IV-V-vi; every transposed
strong-beat note is a chord tone of its diatonic triad.

**Acceptance Scenarios**:

1. **Given** a theme of tonic-triad tones over `I | IV | V | vi`, **When** compiled with TRANSPOSE, **Then** each
   bar's notes are the bar-1 notes moved by the chord root's scale steps and every strong beat is a chord tone.
2. **Given** a chord whose root is not in the key scale, **When** transposed, **Then** notes move by the chromatic
   interval (smallest move) instead.

---

### User Story 4 - Existing songs unchanged (Priority: P1)

Every plan that does not put `FOLLOW HARMONY` on a theme track compiles to the same bytes as before; the canonical
text and JSON forms round-trip the new mode word.

**Independent Test**: the existing corpus MIDI pins and compile fixtures still match; format round trip tests.

**Acceptance Scenarios**:

1. **Given** any corpus song or compile fixture without `FOLLOW HARMONY` on a theme track, **When** compiled,
   **Then** its MIDI and score hashes equal the pinned hashes.
2. **Given** a plan with `FOLLOW HARMONY name SNAP` or `FOLLOW HARMONY name TRANSPOSE`, **When** formatted and
   converted to JSON and back, **Then** the canonical text and the JSON `mode` are unchanged; **Given** a plan with
   plain `FOLLOW HARMONY name`, **Then** its canonical text and JSON carry no mode, as before.

### Edge Cases

- `FOLLOW HARMONY` on an ENGINE track: unchanged (engines follow the harmony; the existing unrealized note stays).
- `FOLLOW TRACK` on a theme track: unchanged (not realized, noted).
- A mode word on an ENGINE track: accepted and noted as not realized, never an error.
- A strong-beat note over no chord, or a chord with no pitch classes: unchanged.
- "The chord sounding at the note start" is the score chord whose span [start, start + duration) contains the note
  start tick, so a note starting exactly on a chord change reads the new chord; if spans overlap, the last listed
  chord wins (as `docs/lab/songs/fit.py`); a note in a gap between chords is over no chord and stays unchanged.
- Snapping or transposing beyond MIDI 0..127: the move is folded by octaves back into 0..127.
- Locked base notes and locked tracks: the realization runs on newly generated cells only; locked material is kept
  exactly as today.
- Rest-only theme, theme not resolved, inexact rhythm: as today (no notes, or the existing errors).
- The harmony named by `FOLLOW HARMONY` differs from the section's harmony: realization follows the chords actually
  sounding (the score's chord track); the target is still validated as before.
- A harmony literally named SNAP or TRANSPOSE: `FOLLOW HARMONY SNAP` keeps meaning that harmony (mode words are only
  read after a harmony name), so older plans parse unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Validation MUST emit a warning `mgl.compile.theme_loop` for each (theme, harmony) pair where a
  non-muted theme track cell plays a theme whose total length and the harmony loop length (expanded harmony bars times
  the bar length) are not whole multiples of each other. The warning names theme, harmony, both lengths, the track and
  a fix hint; it never makes the plan invalid.
- **FR-002**: The lint rule `lint.theme.loop_length` MUST use the same fit predicate, so a theme that is not a whole
  number of bars is also checked; the corpus lint counts change only with recorded reasons. Both report at most one
  finding per (theme, harmony) pair. The lint measures both lengths in bars and the validator in whole notes (the
  same ratio, so the same verdict); as built, the lint does not skip rest-only themes, which the validator does.
- **FR-003**: `FOLLOW HARMONY [name [SNAP|TRANSPOSE]]` MUST parse, format canonically, convert to and from the JSON
  form (optional `mode`), and be covered in the schema and coverage matrix. Without a mode word the form is unchanged.
- **FR-004**: On a theme (engine-less) track with `FOLLOW HARMONY` and mode SNAP or no mode, the compiler MUST move
  each theme note starting on a strong beat whose pitch class is not in the chord sounding at its start to the nearest
  chord tone (ties: closer to the previous realized note of the cell, then lower).
- **FR-005**: With mode TRANSPOSE, the compiler MUST move each theme note by the diatonic steps from the key tonic to
  the root of the chord at the note start, choosing the step count with the smallest magnitude (ties: down); chord
  roots outside the scale move chromatically by the smallest interval; non-scale theme pitches move by the same
  semitone amount as the nearest scale tone below them.
- **FR-006**: The realization MUST keep note starts, durations, velocities and motif tags; the "FOLLOW is not
  realized" note MUST no longer be emitted for realized theme tracks and stays for all other cases.
- **FR-007**: Lint's `lint.theme.strong_beat_chord` MUST check the realized pitches for theme tracks that follow the
  harmony (so a snapped theme is not reported), using the same realization function as the compiler.
- **FR-008**: Plans without `FOLLOW HARMONY` on a theme track MUST compile byte-identically (MIDI and score) to the
  previous build.

### Non-functional requirements

- **NFR-001**: Core only (`mg_core`, no Qt, no network); deterministic; linear in the number of theme notes times
  chords per section.
- **NFR-002**: No persistence or workspace changes: the realization is a pure compile step on the plan.
- **NFR-003**: /W4 /WX clean on MSVC.
- **NFR-004**: No network and no provider involvement; the realization is opt-in per track (human control) and never
  added automatically to a plan.
- **NFR-005**: Accessibility: a text-language feature with no new UI; warnings reach the existing CLI, studio and MCP
  diagnostic surfaces unchanged. Privacy: messages carry only plan identifiers and numbers.

### Non-goals

- No change to engine output, to melody engines (MG-621) or to metrics (MG-623).
- No rewrite of the corpus songs (MG-616 keeps melodies; no corpus song gains FOLLOW HARMONY here).
- No `IN <SECTION> { THEME }` grammar (MG-617).

### Error states

- Unknown follow target: existing `mgl.sem.unknown_ref` error.
- Unknown mode word after the harmony name: parse error `mgl.parse.expected` with "SNAP or TRANSPOSE".

### Key Entities

- **Follow specification**: kind (harmony or track), target, optional realization mode (snap, transpose).
- **Theme loop fit**: theme length and loop length in whole notes; fits when one is a whole multiple of the other.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The pinned pre-repair pop song gets exactly one theme-loop warning on validation.
- **SC-002**: With `FOLLOW HARMONY` added, HOOK_LINE strong-beat chord fit is at least 0.9 (before: about 0.49),
  measured by the core test and cross-checked with the lab script.
- **SC-003**: All existing corpus MIDI pins and compile fixtures match unchanged (0 changed hashes).
- **SC-004**: Each new behaviour (warning, snap, transpose, tie rule, format round trip, lint alignment) has a
  positive and a negative test.

## Assumptions

- Strong beats follow the lab definition (`fit.py`, MG-619 lint): beat 1, plus beat 3 in 4/4.
- Chord tones are the pitch classes of the score chord sounding at the note start (as `fit.py` reads them).
- The transposition reference is the key's tonic chord (themes are written over the tonic).
- Mode words are contextual (not reserved keywords), so no existing identifier changes meaning.
