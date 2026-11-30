# Feature Specification: MG-152 Harmony language

**Feature Branch**: `worktree-agent-adefbcd3f17585aff` (spec directory `152-mg-152-harmony-language`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-152 Harmony language: Express roman numerals, absolute chords, voicings, cadence goals, modulations and locked segments. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Transposed/mixed meter fixtures preserve intent and lock boundaries. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers (no rights, credentials, spend or network involved).

- Q: How are the bar numbers of MODULATE, CADENCE and LOCK counted? → A: Harmony-relative bars, 1-based, over the expanded progression (repeat groups unrolled); when the harmony repeats inside a longer section, its locks, cadences and modulations repeat with it. Bars outside 1..expanded length are refused (`mgl.harm.bar_range`).
- Q: How are sharp-prefixed and secondary roman numerals written in text? → A: As single words: `#iv`, `bVII`, `V7/V`, `viio7`. The lexer starts a word at `#` when the next character is I, V, i or v, and continues a word across `/` when the next character is I, V, i or v (previously both were lexical errors, so no valid document changes meaning). JSON uses the same strings.
- Q: What is the JSON shape of the new harmony items? → A: Optional fields on the harmony object: `voicing` (enum close|open|drop2|drop3|spread), `cadences` [{`type` enum authentic|half|plagal|deceptive, `bar`? int}], `modulations` [{`key` {tonic, mode}, `bar` int}], `locks` [{`from` int, `to` int}]. All omitted when empty; existing canonical JSON is unchanged.
- Q: When does writing a harmony into a composition count as changing a locked chord? → A: When any existing locked chord event is not reproduced exactly (same start, duration, symbol, root, pitch classes, bass) by an incoming event. Then the whole write is refused with `mgl.harm.locked` and nothing changes; otherwise the composition's chord list is replaced and locked events keep their flag.
- Q: How are "transposed/mixed meter fixtures preserve intent and lock boundaries" demonstrated? → A: Fixture plans under `tests/fixtures/mgl/harmony/` (4/4; mixed 4/4–7/8–3/4; pickup with 6/8) with hand-computed oracle spans (start/end ticks, chord symbol, locked). Each fixture is resolved and compared with its oracle, then transposed by every interval −11..+11 and compared span by span (positions, roman text, quality, lock flags equal; roots shifted by the interval), and locked spans are checked against timeline bar boundaries.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write a progression as roman numerals or absolute chords (Priority: P1)

A composer writes a harmony plan either key-relative (`i | VI | iv V7 | i`) or with absolute chord
symbols (`Dm | Bb | Gm A7 | Dm`), or mixes both. MidiGenesis resolves every chord to an exact chord
(root, quality, bass) in the key in force, and places it on the plan's timeline bar by bar.

**Why this priority**: Without resolvable chords nothing else in the harmony language has meaning.

**Independent Test**: Resolve a key-relative and an absolute version of the same progression and compare chord by chord: same roots, qualities and start/end positions.

**Acceptance Scenarios**:

1. **Given** `KEY D_MINOR` and `HARMONY { i | VI | iv V7 | i }`, **When** resolved, **Then** the chords are Dm, Bb, Gm, A7, Dm and the third bar is split into two equal halves.
2. **Given** a roman numeral but no key, **When** validated, **Then** the plan is refused with a diagnostic naming the chord and suggesting a KEY statement.
3. **Given** an unknown roman numeral suffix (`V13x`), **Then** the plan is refused with a located diagnostic.

---

### User Story 2 - Lock segments and keep the lock boundaries exact (Priority: P1)

A composer locks a hand-written part of the progression (`LOCK BARS 1..2`). Resolved chords inside
the locked bars are marked locked; when the harmony is written into a composition, existing locked
chords are never overwritten (the write is refused as a whole with a typed error).

**Why this priority**: Lock invariants are a hard project rule and the acceptance criterion names lock boundaries.

**Independent Test**: Resolve plans with locks under mixed meters and check the locked span starts and ends exactly at the bar boundaries computed by the plan's timeline; attempt to overwrite a locked chord in a composition and check the composition is unchanged.

**Acceptance Scenarios**:

1. **Given** 4/4 then 7/8 from bar 3 and `LOCK BARS 2..3`, **Then** the locked span runs from the start of bar 2 to the end of bar 3 exactly, in ticks.
2. **Given** a composition whose chord at bar 1 is locked, **When** a different harmony is applied, **Then** it is refused with `mgl.harm.locked` and the composition is byte-identical afterwards.
3. **Given** `LOCK BARS 3..9` on a 4-bar harmony, **Then** the plan is refused (lock outside the harmony).

---

### User Story 3 - Transpose a plan without changing its intent (Priority: P1)

A composer transposes a plan to another key. Key-relative chords keep their roman numerals,
absolute chords move by the interval, cadence goals, voicing intent, modulation targets (moved by
the same interval) and lock boundaries are kept, and every chord position stays the same.

**Why this priority**: This is the feature's acceptance criterion ("transposed fixtures preserve intent").

**Independent Test**: Transpose the fixture plans by every interval from -11 to +11; resolve both; compare.

**Acceptance Scenarios**:

1. **Given** the D-minor fixture transposed +2, **Then** the key is E minor, `iv` still reads `iv` and resolves to Am, `Bb` becomes `C`, and all chord spans and locks are at identical ticks.
2. **Given** any transposition, **Then** every resolved root differs from the original by exactly the interval (mod 12) and every quality and lock flag is unchanged.

---

### User Story 4 - State cadence goals, voicings and modulations (Priority: P2)

A composer states where a cadence should land and of which kind (`CADENCE AUTHENTIC AT BAR 8`), how
chords should be voiced (`VOICING DROP2`), and where the key changes (`MODULATE A_MINOR AT BAR 5`).
Roman numerals after a modulation resolve in the new key; voicings produce concrete pitches; a cadence
goal that contradicts explicitly written roman numerals is refused.

**Why this priority**: These are the remaining expressive elements named in scope.

**Independent Test**: Resolve plans exercising each element and compare against a hand-computed oracle.

**Acceptance Scenarios**:

1. **Given** `MODULATE A_MINOR AT BAR 3` and `i` in bar 3, **Then** bar 3 resolves to Am while `i` in bar 1 resolves in the document key.
2. **Given** `CADENCE AUTHENTIC AT BAR 4` and bars 3..4 written `iv | i`, **Then** the plan is refused (`mgl.harm.cadence_mismatch`); with `V | i` it is accepted.
3. **Given** `VOICING DROP2` on a C major seventh chord, **Then** the voiced pitches are the close voicing with the second-highest voice an octave lower.

### Edge Cases

- A bar with several chords splits the bar's length equally; a split that is not a whole number of ticks is refused.
- A harmony shorter than the section it is assigned to repeats from its first bar; locks, cadences and modulations repeat with it.
- Harmonies not used by any section, and plans without sections: the first harmony is placed from bar 1 for its own length.
- Two modulations at the same bar, or a modulation/cadence/lock bar outside the harmony, are refused.
- Overlapping or duplicated lock ranges are merged (not an error).
- Secondary dominants (`V7/V`) and borrowed chords (`bVII`) resolve via the existing theory library rules.
- A pickup bar (bar 0) carries no harmony; harmony starts at bar 1.
- Lock, cadence and modulation bar numbers are harmony-relative over the expanded progression; out-of-range bars are refused with `mgl.harm.bar_range`.
- `#iv`, `bVII`, `V7/V` and `viio7` are single words in text; `# comment` remains a lexical error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A harmony bar MUST accept roman numerals (key-relative, including accidentals, secondary targets and quality suffixes known to the theory library) alongside absolute chord symbols, in both the text and JSON forms.
- **FR-002**: A harmony MUST accept optional items: one VOICING (close, open, drop2, drop3, spread), CADENCE goals (authentic, half, plagal, deceptive; optionally at a harmony bar), MODULATE key changes at a harmony bar, and LOCK bar ranges.
- **FR-003**: The system MUST resolve a validated plan into an ordered list of chord spans with exact start/end positions on the plan timeline, resolved chord (root, quality, bass, pitch classes), source text, key in force, lock flag and voiced pitches.
- **FR-004**: Roman numerals MUST resolve in the key in force at that bar (document key, or the latest modulation at or before it); a roman numeral with no key in force MUST be refused.
- **FR-005**: Invalid harmony items MUST be refused with stable `mgl.harm.*` (semantic) or existing `mgl.parse.*`/`mgl.schema.*` codes, a JSON path and, for text, a source location.
- **FR-006**: A cadence goal MUST be checked when the two chords ending at the goal bar are both roman numerals; a contradiction is an error. Otherwise the goal is carried as intent.
- **FR-007**: The system MUST transpose a plan by a semitone interval: document key, modulation keys and absolute chords move; roman numerals, voicings, cadences, locks and all positions do not.
- **FR-008**: The system MUST convert resolved spans into canonical score chord events (with lock flags) and write them into a composition only if no existing locked chord would change; otherwise refuse with `mgl.harm.locked` and leave the composition untouched.
- **FR-009**: Existing MGL fixtures, canonical JSON and diagnostics MUST remain unchanged; additions are optional fields within MGL version 1.
- **FR-010**: All harmony behaviour MUST be available without the GUI toolkit (core-only build) and perform no I/O.

### Key Entities

- **Harmony plan**: name, bars (chords or repeat groups), voicing, cadence goals, modulations, lock ranges.
- **Chord span**: start/end tick, MGL bar, source text (roman or absolute), resolved chord, key, locked flag, voiced pitches.
- **Harmony realization**: ordered chord spans for the whole plan timeline.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every fixture plan and every transposition -11..+11, 100% of resolved spans keep their positions, roman text, quality and lock flag, and roots differ by exactly the interval.
- **SC-002**: For every mixed-meter fixture, 100% of locked spans begin and end on the bar boundaries computed by the plan timeline.
- **SC-003**: 100% of harmony negative cases report the expected diagnostic code at the expected path.
- **SC-004**: Writing a harmony over a composition with a locked chord changes nothing (whole-composition equality) in 100% of attempts.
- **SC-005**: All historical tests and fixtures remain green in Debug, Release and core-only builds.

## Assumptions

- Chord vocabulary, roman numeral rules, cadence classification and key handling come from the existing theory library; this feature does not add new chord qualities.
- Voicing pitches are a deterministic default realization centred on middle C; generators (MG-157 onwards) may revoice unlocked chords.
- Non-goals: generating progressions, harmonic analysis of audio or MIDI, jazz extensions beyond the theory library, per-chord inversion syntax beyond slash chords, compiling to notes (MG-157).
