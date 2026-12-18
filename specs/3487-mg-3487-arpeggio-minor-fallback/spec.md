# Feature Specification: Arpeggio without a chord follows the key's mode

**Feature Branch**: `feat/mg-3453-3487-small`

**Created**: 2026-12-18

**Status**: Draft (stopped at specify: lead guard rail, see "Guard rail finding")

**Input**: User description: "MG-3487: the arpeggio's fallback when no chord sounds uses a major third, also in a minor
key (follow-up of MG-1108). AC-1: in a minor key with no chord the arpeggio uses the minor third; in a major key the
output is byte-identical. AC-2: changed goldens are listed with old value, new value and reason."

## Guard rail finding (2026-12-18, slot-4)

The lead's guard rail: stop at specify if the change would move any number or output that Music's lane uses. **It
would.**

- The arpeggio is the catalogue strategy family `arp_<pattern>` (src/generators/catalog.cpp:383-385). Its no-chord
  fallback is in generateArpeggio (src/generators/rhythm_arrangement.cpp:487).
- An output change to a catalogue strategy is versioned in this project: MG-653 bumped the drum strategies to
  version 2, and MG-1108 bumped the swell strategy. The arp strategies would therefore go to version 2.
- The catalogue digest is the SHA-256 of every strategy's id and version (catalogueSha256,
  src/generators/catalog_metadata.cpp:193), so any version bump changes it.
- `chart-write` and `chart-replace` record that digest (`catalogue_sha256`) and the strategy version in every
  `generated` declaration (src/mgl/chart_writer.cpp:287, 324, 733; MG-3692).
- So after this change, Music's generated declarations would carry a new catalogue digest, and arp outputs generated
  in a minor key without a chord would differ.
- Without a version bump, the digest would stay but the same version would give different notes. That breaks the
  versioning rule (strategy version = output contract).

The feature stays at specify until the lead or owner decides.

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (agent; no questions asked).

- Q: Which third is used in a minor key? → A: The key's mode decides. The minor modes (aeolian and its relatives that
  have a minor third over the tonic) take tonic+3. The major modes keep tonic+4. The fifth stays tonic+7.
- Q: What counts as "no chord"? → A: No chord event sounds at the step's tick (the same test the code uses today).
- Q: Is the strategy version bumped? → A: Yes, every `arp_<pattern>` strategy goes to the next version, following
  MG-653 and MG-1108. This is what triggers the guard rail.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A minor-key arpeggio without chords sounds minor (Priority: P1)

A person, or a role, generates an arpeggio part for a song in a minor key where some bars carry no chord. The
arpeggio outlines the key's own triad, not a major triad on the tonic.

**Why this priority**: a major third over a minor tonic clashes with the key and is heard at once.

**Independent Test**: generate an arpeggio in A minor with no chords and read its pitch classes.

**Acceptance Scenarios**:

1. **Given** a song in A minor with no chord events, **When** an arpeggio is generated, **Then** its notes use only the
   pitch classes A, C and E.
2. **Given** a song in C major with no chord events, **When** an arpeggio is generated, **Then** its notes are
   byte-identical to the output before the change.
3. **Given** a minor-key song whose bars all carry chords, **When** an arpeggio is generated, **Then** the output is
   unchanged (the chord decides, as before).

### Edge Cases

- A song mixing chorded and chordless bars in a minor key: only the chordless steps change.
- Modes other than major and natural minor: the third over the tonic in the key's scale decides.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When no chord sounds at an arpeggio step, the arpeggio uses the tonic, the key's own third over the
  tonic (minor third in a minor mode, major third in a major mode) and the fifth.
- **FR-002**: Output in major-mode keys, and every step with a sounding chord, stays byte-identical.
- **FR-003**: Every changed golden or fixture is listed with its old value, new value and reason.
- **FR-004**: The arpeggio strategies' version is bumped, as for every output change of a catalogue strategy.

### Key Entities

- **Arpeggio strategy**: catalogue strategy `arp_<pattern>`, with a version recorded wherever its output is declared.

## Success Criteria *(mandatory)*

- **SC-001**: In an A-minor test with no chords, 100% of arpeggio notes are A, C or E.
- **SC-002**: In a C-major test with no chords, the output hash equals the pre-change hash.
- **SC-003**: The list of changed goldens is complete: every hash difference in the targeted tests is on it.

## Assumptions

- The key's mode is available wherever the arpeggio runs (the generation context carries the key).
- Music's lane uses catalogue strategies through `generated` declarations (MG-3692) and chord-aware splices (MG-3646);
  this is why the guard rail applies.
