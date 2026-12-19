# Feature Specification: harmony overlay (analysed chords apart, provenance marks, spelling explanation, passage states)

**Feature Branch**: `feat/w1-g014-evaluation`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1472 "evaluation: harmony, musician: present" (source CAP-0149). AC-1 the analysed harmony is shown as an
overlay apart from the chord track; the chord track stays the source until the musician chooses an analysed chord. AC-3
when spelling rules disagree, the view names the rules that conflict and the spelling chosen. AC-4 each chord label is
marked authored or inferred. AC-5 the tooltip shows the registry's metric card word for word (evidence status, reference,
scope; no new counts, no validity claim beyond the card). AC-2 was dropped in review (already met by MG-753). Carried
from MG-1470 (CAP-0147) AC-1: passages with no chord data and unanalysed passages are told apart, their states labelled,
with the bar to jump to after analysis.

## Clarifications

### Session 2026-12-18

Autonomous run (CLAUDE.md: reversible choices take the recommended option and are recorded as lead decisions).

- Q: Which bars are analysed? → A: A range the caller gives (first bar, bar count); the whole song by default. Bars
  outside it are "unanalysed".
- Q: When does a bar have "no chord data"? → A: When no note of a pitched part sounds in it (drum parts and channel 10
  left out).
- Q: Which key is used for analysis and spelling? → A: The key in force at that bar (the song key, replaced by each key
  change from its bar on).
- Q: What does a chosen analysed chord look like in the chord track? → A: The analysed chord spanning that bar, marked as
  guessed, so it keeps the "inferred" mark; the authored chords that started in that bar are removed, others stay.
- Q: Which rule wins when the spellings conflict? → A: The scale-degree spelling (the root's letter follows the roman
  numeral's degree), unless it would need a double sharp or flat; then the key-signature spelling. The explanation reads
  `key signature: <a>; scale degree: <b>; chosen <c> (<rule>)`, with "rules agree" when they do.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See analysed chords beside my chord track, and choose them one at a time (Priority: P1)

The musician sees, per bar, the chords they wrote (the chord track) and, apart from them, the chords the analysis reads
from the notes. Nothing in the chord track changes until the musician chooses the analysed chord of a bar; then only
that bar's chord changes.

**Independent Test**: `backlog.cap_0149.ac01_show_analysis_harmony_overlay_apart_`.

**Acceptance Scenarios**:

1. **Given** a song whose chord track says C for bars 1-4 while the notes of bar 2 spell A minor, **When** the overlay
   is made, **Then** bar 2 shows the authored C and, apart, the analysed Am, and the chord track is unchanged.
2. **Given** that overlay, **When** the musician chooses the analysed chord of bar 2, **Then** the chord track's bar 2
   becomes Am and bars 1, 3 and 4 are unchanged.
3. **Given** a bar index outside the analysed bars, **When** the musician chooses it, **Then** the choice is refused with
   a named error and nothing changes.

### User Story 2 - Know which labels I wrote and which were inferred (Priority: P1)

**Independent Test**: `backlog.cap_0149.ac04_mark_authored_inferred_harmony_annot`.

1. **Given** an authored chord and an analysed chord, **When** labels are shown, **Then** the authored one carries the
   mark "authored" and the analysed one "inferred".
2. **Given** a chord-track chord that was itself guessed from an imported file or chosen from the analysis, **When** it
   is shown, **Then** it carries "inferred", never "authored".

### User Story 3 - Understand a spelling choice (Priority: P2)

**Independent Test**: `backlog.cap_0149.ac03_explain_enharmonic_spelling_choice`.

1. **Given** the chord bVI in C major (A-flat by its scale degree, G-sharp by the key signature's sharp preference),
   **When** its spelling is explained, **Then** the explanation names both rules with their spellings and the spelling
   chosen (A-flat, by scale degree).
2. **Given** a chord where the rules agree (IV in C major: F), **When** it is explained, **Then** no conflict is named.

### User Story 4 - Read the metric card as the tooltip (Priority: P2)

1. **Given** the overlay's chord-tone measure (harmony.chord_tone_ratio), **When** its tooltip is shown, **Then** it is
   the registry's card text word for word, including the checked scope sentence, with nothing added.

### User Story 5 - Tell passages without chord data from passages not analysed (carried MG-1470 AC-1) (Priority: P2)

**Independent Test**: `backlog.cap_0147.ac01_separate_no_chord_data_unanalysed_pa`.

1. **Given** an analysis of bars 1-4 of an 8-bar song where bar 3 has no pitched notes, **When** the passages are
   listed, **Then** bars 1-2 and 4 read "analysed", bar 3 reads "no chord data", bars 5-8 read "unanalysed", each passage
   with its first bar to jump to.

### Edge Cases

- A song with no authored chords: the authored column is empty and every analysed chord is "inferred".
- A bar with nothing sounding inside the analysed range: no analysed chord is offered there (state "no chord data"),
  rather than repeating the previous bar's chord.
- Choosing the analysed chord of a "no chord data" bar is refused.
- A chord with no roman numeral: only the key-signature rule applies, so no conflict is named.
- A scale-degree spelling that would need a double accidental: the key-signature spelling is chosen and both are named.
- Drum parts never contribute to the analysis.
- If the registry had no card for harmony.chord_tone_ratio, the tooltip would be empty, never invented text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The overlay MUST list, per bar of the song, the authored chords starting in that bar and, separately, the
  analysed chord of that bar (when analysed and something sounds), without changing the song.
- **FR-002**: Choosing an analysed chord MUST replace only the chord-track chords starting in that bar with the
  analysed chord (marked inferred) and leave every other bar unchanged; a bar without an analysed chord is refused with
  a named error.
- **FR-003**: Every label MUST carry a provenance mark: "authored" for chord-track chords not marked as guessed,
  "inferred" for analysed chords and for guessed chord-track chords.
- **FR-004**: A spelling explanation MUST give the key-signature spelling and the scale-degree spelling of a chord's
  root, say whether they conflict, name the conflicting rules and the chosen spelling with the rule that chose it.
- **FR-005**: The tooltip text MUST be the metric registry's card text for harmony.chord_tone_ratio, unchanged.
- **FR-006**: The passage list MUST split the song into runs of bars in one state ("analysed", "no chord data",
  "unanalysed"), each with its label, first bar (1-based, the bar to jump to) and bar count.
- **FR-007**: All of this MUST be read-only except FR-002's explicit choice, deterministic, and part of the Qt-free core.

### Key Entities

- **Overlay bar**: bar, authored chords with marks, analysed chord (optional) with its mark, state.
- **Passage**: state, first bar, bar count.
- **Spelling explanation**: the two rule spellings, conflict flag, chosen spelling, chosen rule.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted song, 100% of authored chords are unchanged after the overlay is made, and exactly one bar
  changes after one choice.
- **SC-002**: 100% of labels carry exactly one of the two marks.
- **SC-003**: The bVI example names both rules and the chosen spelling; the IV example names no conflict.
- **SC-004**: The tooltip equals the registry card text character for character.
- **SC-005**: The planted 8-bar song yields exactly four passages with the states and first bars of US5.

## Assumptions

- The analysis is the project's existing one-triad-per-bar reading of the notes (pitched tracks, drums left out); this
  feature adds the presentation model, not a new analysis.
- Carried MG-1470 AC-2 (splitting tracks with three or more voices for counterpoint checks) is out of scope and reported
  to the lead.
- This feature provides the core view model and its text; drawing it in the studio is a later step.
