# Feature Specification: fixed THEME follows a modulation; lint

**Feature Branch**: `feat/mg-3756-3761-mgl-arrange`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3760 (owner decision 306, Music suggestion batch 4, MS-30; predecessor MG-3714). Music's
song-writing test drive of build-proto-f720663c14, finding S8 (WRITING-FINDINGS.md in MidiGenesis-tmp).

## Background

When a harmony modulates (`MODULATE F#_DORIAN AT BAR 1`), the chords, the bass and the keys move to the new key, but a
fixed THEME keeps its written pitches. In Music's funk test the hook kept G natural in F# dorian, and lint said nothing
about it.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Is following the default? → A: yes (ledger: "transposed to the new key (or kept with an explicit flag)"). A THEME
  cell's notes are moved by the interval from the plan KEY's tonic to the tonic of the key in force at each note, the
  smaller way round (at most 6 semitones; a tritone goes down).
- Q: What is the keep flag? → A: the track item `KEY_CHANGE KEEP` (KEY_CHANGE is not a reserved word). `KEY_CHANGE
  FOLLOW` states the default.
- Q: Does it touch ENGINE cells? → A: no; engines already follow the chords.
- Q: Which plans change? → A: only plans whose harmony puts a key other than the plan KEY in force where a THEME cell
  plays. Every other plan, and every plan without KEY, is byte-identical. No historical compile fixture has a THEME
  cell under a modulation (checked: the modulated fixtures play ENGINE tracks only).
- Q: When does lint warn? → A: rule `lint.theme.key_mismatch` (warning) for a THEME cell whose played pitches (after
  following or keeping) include pitch classes outside the scale of the key in force; one finding per track, section
  and theme, naming the theme, the section and the pitch classes. With the default, a same-mode modulation gives no
  finding.
- Q: FOLLOW HARMONY tracks? → A: the key move comes first, then the chord fitting, so both agree.
- Q: Does following apply to PHRASE cells too? → A: yes; every authored cell (THEME or PHRASE, track or section
  override) moves the same way, and `KEY_CHANGE KEEP` keeps all of them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The hook follows the key change (Priority: P1)

**Independent Test**: compile a planted plan in E dorian whose last chorus harmony modulates to F# dorian and whose
LEAD plays a fixed THEME in both choruses.

**Acceptance Scenarios**:

1. **Given** the planted plan, **When** it is compiled, **Then** the LEAD notes in the modulated chorus are the theme
   moved up 2 semitones, and every pitch class is in F# dorian.
2. **Given** the same plan, **When** compiled, **Then** the LEAD notes in the first chorus are the written theme.

### User Story 2 - The keep flag keeps the theme and lint names it (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the planted plan with `KEY_CHANGE KEEP` on LEAD, **When** compiled, **Then** the modulated chorus plays
   the written pitches.
2. **Given** the same plan, **When** `mgl validate --lint` runs, **Then** it gives `lint.theme.key_mismatch` naming the
   theme, the modulated section and pitch class G.
3. **Given** the plan without the flag, **When** linted, **Then** there is no `lint.theme.key_mismatch` finding.

### User Story 3 - Songs without modulation are unchanged (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the planted plan with the MODULATE removed, **When** compiled with and without `KEY_CHANGE KEEP`, **Then**
   both outputs are byte-identical to today's compile.

### Edge Cases

- A plan without KEY: no move, no lint finding (no key to compare).
- A modulation back to the plan key: notes there move 0 semitones.
- A move that would leave MIDI 0..127: the note is moved an octave the other way.
- A mode change (E dorian to E major): the tonic interval is 0, so the notes stay; lint names any clash.
- A key the theory library cannot read: no move there (the harmony stage already reports it).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: MGL MUST accept the track item `KEY_CHANGE FOLLOW|KEEP`; the plan JSON stores `"key_change":
  "follow"|"keep"`; format, schema, grammar export and coverage know it.
- **FR-002**: Without `KEY_CHANGE KEEP`, each THEME-cell note MUST be moved by the smaller interval from the plan
  KEY's tonic to the tonic in force at its onset, before FOLLOW HARMONY fitting.
- **FR-003**: With `KEY_CHANGE KEEP`, THEME-cell notes MUST stay as written.
- **FR-004**: Lint MUST give `lint.theme.key_mismatch` (warning) as in the clarifications; the lint's theme
  realisation MUST move notes the same way the compiler does.
- **FR-005**: Plans with no key other than the plan KEY in force under a THEME cell MUST compile byte-identically.

### Key Entities

- **Key change mode**: follow (default) or keep, per track.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted plan, 100 percent of the LEAD pitch classes in the modulated chorus are in F# dorian.
- **SC-002**: With the keep flag, lint gives exactly 1 `key_mismatch` finding that names G.
- **SC-003**: Every MGL compile pin test stays green unchanged.

## Assumptions

- Following moves by the tonic interval; it does not re-map modes.
- Planted fixtures only.
