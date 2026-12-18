# Feature Specification: Chord-aware generator output for splices

**Feature Branch**: `feat/mg-3644-atomic-bundles` (MG-3646 is built on the MG-3644 branch, its predecessor)

**Created**: 2026-12-17

**Status**: Draft

**Input**: MG-3646 (ledger acceptance AC-1..AC-4), Music P2 round 2, relayed by the lead on 2026-12-17.

## Background

Music splices generator output into a parent chart with `midigenesis chart-replace` (MG-3644). The output comes from
`midigenesis preview STRATEGY`, which always renders in the catalogue's fixed practice context: D minor, the chords
i-VI-III-VII, 128 BPM. Music moves that output into the song's key by hand. Its tool used "tonic minus 3" as the shift for
minor keys, which is one semitone off, so the moved notes fall out of the scale. Nothing ties the notes to the song's
chords at all. In round 2, all 20 splices on titles 113, 134, 163 and 051 failed Music's low-pitch-class check (lowpc)
and harmony check (harmcheck), and none beat its parent.

This feature lets the generators play in the song's key over the song's chords, and fits what they play to those chords.
The steps that add or remove notes under owner decision 171 become usable without a loss of harmony.

## Clarifications

### Session 2026-12-17

Autonomous run; each answer is a reversible lead decision.

- Q: Where in time does a `--fit-parent` preview start? → A: At tick 0 of the section (section-local ticks, as
  chart-replace scopes take them). `--start-bar` is refused with `--fit-parent`.
- Q: Does the fit change the register to match the parent lane? → A: No. The fit moves pitch classes only, by the
  smallest step (at most 6 semitones). Register stays with the caller and with accept.py's register guard.
- Q: What does `generate --fit-parent` use? → A: The parent's key (the request key is set to it) and the section's plan,
  cycled per bar over the whole song.
- Q: Which notes count as chord tones for a seventh or extended chord symbol? → A: Every pitch class of the chord as
  parsed (for example Am7 gives A C E G); a slash bass is a chord tone too.
- Q: What is the key when the chart declares none? → A: The key estimated from the whole parent song's notes by the
  existing key estimate; the report says "estimated".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Preview over a given key and chord plan (Priority: P1)

Music asks for a strategy's preview in A minor over the chords "i,iv,v,i". The notes come out in A minor (no transposing
by hand). Every note on a strong beat is a tone of the chord sounding there, and every other note is in the scale.

**Why this priority**: It removes the hand transposition that caused the minor-key error and makes every preview
harmonically usable.

**Independent Test**: Run a preview with `--key A:minor --chords i,iv,v,i` and check that the strong-beat notes are chord
tones and all other notes are scale tones.

**Acceptance Scenarios**:

1. **Given** a pitched strategy, **When** it is previewed with `--key A:minor --chords i,iv,v,i`, **Then** 100% of the
   strong-beat notes are tones of their bar's chord and 100% of the other notes are in A natural minor.
2. **Given** `--key A:harmonic_minor --chords i,iv,V,i`, **When** previewed, **Then** every note is in A harmonic minor,
   and the strong-beat notes of bar 3 are tones of E major.
3. **Given** `--key A:minor` with no `--chords`, **When** previewed, **Then** the chord plan is the key's own triads on
   degrees 1, 6, 3 and 7 (the shape of the practice context), cycled per bar.

---

### User Story 2 - Preview fitted to a parent section (Priority: P1)

Music names the parent chart and section it will splice into. The preview takes that section's key, chords, length,
tempo and metre, so the generated notes can go straight into a lane replace of that section.

**Why this priority**: This is the splice Music runs. It must pass the harmony checks that failed in round 2.

**Independent Test**: On a development chart, preview with `--fit-parent CHART --dialect funk --section 3 --lane CLAV`.
Splice the result into the chart with chart-replace. Check that the lowest note at each onset of the spliced lane is a
chord tone, and that the chord-tone share does not fall below the parent's. The same check on the unfitted preview fails.

**Acceptance Scenarios**:

1. **Given** a version-2 chart whose section declares CHORDS, **When** previewed with `--fit-parent`, **Then** the chord
   plan is the declared chords (reported as source "declared").
2. **Given** a version-1 chart with no CHORDS, **When** previewed with `--fit-parent`, **Then** one triad per bar is
   estimated from the section's other pitched lanes (reported as source "estimated").
3. **Given** the fitted output spliced with chart-replace, **When** the lowpc/harmcheck style check runs, **Then** it
   passes, while the unfitted preview of the same strategy and seed fails it.

---

### User Story 3 - Deterministic fit with a report of moved notes (Priority: P2)

Each run names the notes the fit moved, so Music and the acceptance tools can tell generator choices from fit moves.

**Independent Test**: Run the same command twice and compare outputs and reports byte for byte. Read the report.

**Acceptance Scenarios**:

1. **Given** the same strategy, seed and options, **When** run twice, **Then** the MIDI output and the fit report are
   byte-identical.
2. **Given** a run that moved notes, **When** the report is read, **Then** each moved note lists its index, start tick,
   old pitch, new pitch and rule ("chord" or "key").

---

### User Story 4 - Generate a song over a chord plan (Priority: P3)

`generate` takes the same `--chords` plan, or `--fit-parent`. The song's chord list becomes the plan, and every pitched
non-drum track is fitted to it after composition. The report gives the moved notes per track.

**Independent Test**: `generate --key A:minor --chords i,iv,v,i --bars 8 --out x.mid`; check every pitched track as in
Story 1.

**Acceptance Scenarios**:

1. **Given** `generate --key A:minor --chords i,iv,v,i`, **When** the song is written, **Then** its chord list is the plan,
   cycled per bar, and every pitched non-drum track meets the rule of Story 1.

---

### User Story 5 - Existing output unchanged (Priority: P1)

**Independent Test**: Preview and generate without the new options give the same bytes before and after the change.

**Acceptance Scenarios**:

1. **Given** any preview or generate command without `--chords`, `--fit-parent` or `--fit-report` (and, for preview,
   without `--key`), **When** run, **Then** the output and stdout are byte-identical to the build before this feature.

### Edge Cases

- Percussion strategies: never fitted; the fit line says "percussion, not fitted" and the moved count is 0.
- A move that would land on a pitch already starting at the same tick takes the next nearest allowed pitch.
- A note at the edge of the MIDI range moves the other way (pitches stay 0..127).
- A section with nothing pitched sounding in a bar: that bar repeats the previous bar's chord, or the tonic triad for the
  first bar.
- A section whose metre changes: tempo and metre come from the section's first bar (reported).
- Refusals, exit 5, nothing written: `--fit-parent` with `--key`
  or `--chords`; `--fit-parent` without `--dialect` or `--section`; a section out of range; an unknown or unreadable
  chord in the plan; an empty plan entry; `--lane` naming a lane the chart does not have; `--fit-report` without a
  fit option; for preview, `--chords` without `--key`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `preview` MUST accept `--key TONIC:SCALE` and run the strategy in that key (no transposition afterwards).
- **FR-002**: `preview` and `generate` MUST accept `--chords PLAN`: comma-separated roman numerals in the key or chord
  symbols, one per bar, cycled over the bars. Preview with `--chords` MUST have `--key`.
- **FR-003**: With `--key` and no `--chords`, preview's plan MUST be the key's diatonic triads on degrees 1, 6, 3, 7,
  cycled per bar.
- **FR-004**: `preview` and `generate` MUST accept `--fit-parent CHART --dialect D --section N [--lane CODE]`. The key is
  the chart's declared KEY, else estimated. The plan is the section's declared CHORDS, else one estimated triad per bar
  from the section's other pitched lanes (duration-weighted pitch classes, the best of the 36 major, minor and diminished
  triads, ties in-key first then lower root). For preview, bars default to the section's bars and tempo and metre are
  the section's.
- **FR-005**: The fit MUST move every strong-beat note (beat 1; beat 3 in 4/4; beat 4 in 6/x; exact onset) that is not a
  tone of its bar's chord to the nearest chord pitch, and every other note that is not in the key's scale to the nearest
  scale pitch. Ties go downward. A note never lands on a pitch that already starts at the same tick. Timing, duration
  and velocity are unchanged, and no note is added or removed.
- **FR-006**: The fit MUST be deterministic: the same inputs give byte-identical output and report.
- **FR-007**: A fitted run MUST print one line per track after the existing output,
  `fit track=<name> key=<tonic>:<scale> chords=<symbols> source=<given|diatonic|declared|estimated> strong=<n> moved=<m>`
  (a percussion track: `fit track=<name> percussion, not fitted`). The index of a moved note is its 0-based position in
  that track's output order. `--fit-report FILE.json` MUST write `mg.fit.report/1` with the key, the plan
  (bar, symbol, pitch classes, source) and every moved note (track, index, start, from, to, rule).
- **FR-008**: Percussion output MUST NOT be fitted.
- **FR-009**: For generate, the song's chord list MUST become the plan, cycled per bar over the whole song, before
  export.
- **FR-010**: Without the new options (`--chords`, `--fit-parent`, `--fit-report`, `--dialect`, `--section`, `--lane`,
  and, for preview, `--key`), output MUST be byte-identical to the build before this feature.
- **FR-011**: The refusals in Edge Cases MUST exit with code 5, name the problem after a `[cli.fit]` prefix (or
  `[fit.plan_empty]` / `[fit.plan_chord]` for a bad plan entry), and write no MIDI and no report. A plan holds 1..64
  entries; a longer plan is refused as `fit.plan_empty`'s sibling `fit.plan_long`.
- **FR-013**: `--start-bar` with `--fit-parent` MUST be refused (exit 5); the fitted preview starts at the section's
  first tick.
- **FR-012**: The fit and plan logic MUST live in the Qt-free core and use only stable sorting.

### Key Entities

- **Chord plan**: an ordered list of bar chords (bar, symbol, pitch classes, source).
- **Fit report** (`mg.fit.report/1`): key, plan, per-track strong-beat count and moved notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In fitted output, 100% of strong-beat pitched notes are chord tones and 100% of the other pitched notes are
  scale tones, in natural and harmonic minor and in major.
- **SC-002**: A fitted splice on the development chart passes the lowpc/harmcheck style check; the unfitted splice of
  the same strategy and seed fails it.
- **SC-003**: Two identical runs give identical bytes (MIDI and report) in 100% of test cases.
- **SC-004**: Preview and generate without the new options match the earlier build's bytes in 100% of test cases.

## Assumptions

- Music's lowpc and harmcheck live in Music's private tools. The test uses a stated equivalent: the lowest pitched note at
  each onset of the spliced lane is a chord tone, and the lane's chord-tone share at strong beats is at least the parent's.
- The fit runs after the strategy. Strategies that already read the chord timeline (for example with chord_snap) are
  helped by the right context too, but the fit guarantees the rule either way.
- Velocity widening, register and the other acceptance guards stay with accept.py. This feature changes pitch only.
- Development fixtures only (tests/fixtures/chart); no private chart enters the repository.
