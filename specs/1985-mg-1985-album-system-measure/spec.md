# Feature Specification: Section-end cadences read in the key in force

**Feature Branch**: `feat/w1-g027-album` (spec folder `specs/1985-mg-1985-album-system-measure`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1985 (album, system: measure; source CAP-0418, source units R-IDEA-11626:res1, R-IDEA-30114; split by the
full review, part 1). AC-1: Half and perfect cadences are told apart across a key change. Test
`album.cadence_across_key_change` [fail: A half cadence in the new key is read as perfect in the old key.]

## Clarifications

### Session 2026-12-18

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04), recorded as a lead-reviewable
decision.

- Q: How long is the harmony window that is labelled when the final and penultimate harmonies are read? → A: One beat
  (the beat of the bar's time signature); the final is the section's last beat, the penultimate the nearest earlier beat
  inside the section whose harmony differs from the final's (FR-001).
- Q: Is the reading offered as a new command, or only as a measurement other album and boundary readings call? → A:
  Only as a core measurement with canonical JSON; MG-1420 shows it, no new command here (FR-006).
- Q: Which voice gives the bass (root position) and the top note? → A: The lowest and highest pitch of any pitched track
  sounding at the window's start (final: top at the final's start); percussion is never read (FR-003).

## User Scenarios & Testing *(mandatory)*

The users are the album measurements (the system) and the musician or reviewer reading their reports. Album songs
often modulate: a song in C major moves to F major for its bridge. The existing realised-notes cadence reading uses one
key for the whole song, so a bridge that ends on a half cadence in F (G major to C major, V of V to V) is read as an
authentic cadence in C. The section is then reported as closed when it is open.

### User Story 1 - A half cadence after a modulation is read as half (Priority: P1)

A song is declared in C major with a declared key change to F major at the start of its second section. The second
section ends with G major moving to C major. The section-end cadence reading reports a half cadence in F major for that
section, and the first section (ending G major to C major in C major) is reported as a perfect authentic cadence in
C major.

**Why this priority**: it is AC-1, the whole feature.

**Independent Test**: a constructed song with the key change above, read by the section-end cadence reading.

**Acceptance Scenarios**:

1. **Given** the constructed song, **When** its section ends are read, **Then** section 1 ends `PAC` in C major and
   section 2 ends `HC` in F major.
2. **Given** the same notes read with the whole-song key only (the planted failure), **When** section 2 is classified,
   **Then** it reads `PAC` in C major, and the test proves its check rejects that reading.
3. **Given** a third section back in C major ending F major to C major, **When** it is read, **Then** it is a plagal
   cadence (`PC`) in C major, not a half cadence in F.

### User Story 2 - Authentic cadences in the new key (Priority: P2)

A section in the new key that ends C (dominant seventh) to F major reads as an authentic cadence in F major.

**Independent Test**: the same constructed song family with a C7 to F ending in the F major section.

**Acceptance Scenarios**:

1. **Given** a section in F major ending C7 to F with F on top, **When** it is read, **Then** it is `PAC` in F major.

### Edge Cases

- No declared key and no key change: the key is the notes-only key estimate of the whole song (source `estimated`).
- A declared key change exactly at a section start governs that section; a change in the middle of a section governs
  from its bar on, and the section end is read in the key in force at its last beat.
- A section whose last two harmonies cannot be told apart (one harmony for the whole section, silence, or a chord that
  is not a triad or seventh chord the labeller knows) is `unknown` with a reason, never guessed.
- A section of zero bars is skipped. Percussion tracks are never read.
- Minor keys use the same rules with the minor tonic, subdominant and submediant.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST read, for every section of a song, the cadence that closes it: the harmony sounding over
  the section's last beat (final) and the nearest different harmony before it inside the section (penultimate), each
  labelled by root and chord quality from the notes of the pitched tracks.
- **FR-002**: Each section end MUST be read in the key in force at its last beat: the declared song key, replaced by
  each declared key change from its bar on; with no declared key, the notes-only estimate of the whole song. The report
  MUST name the key and its source (`declared`, `key_change`, `estimated`).
- **FR-003**: Classification in that key: authentic (final is the tonic triad, penultimate is the dominant or a
  leading-tone diminished chord) is `PAC` when both chords are in root position, the penultimate is the dominant (not the
  leading-tone chord) and the top note of the final is the tonic, else `IAC`; a final dominant triad in root position is `HC` whatever precedes it (including the secondary
  dominant, V of V); penultimate dominant to submediant is `DC`; subdominant to tonic is `PC`; any other pair is
  `none`.
- **FR-004**: A section end whose harmonies cannot be labelled MUST be `unknown` with a reason (`no_change`,
  `silent`, `unlabelled`); a section whose key in force is neither major nor minor (a mode) is `unknown` with reason
  `no_key`.
- **FR-005**: The reading MUST be deterministic, offline and part of the music core (no user interface library), and
  it MUST NOT change the existing frozen cadence checkers or their reports.
- **FR-006**: The report MUST be available as canonical JSON (schema `mg.section_cadence/1`) listing per section its
  label, bar range, key, key source, final and penultimate harmony and subtype.

### Key Entities

- **Section-end cadence**: section label, first and last bar, key and key source, penultimate and final harmony (root
  pitch class and quality), subtype (`PAC`, `IAC`, `HC`, `DC`, `PC`, `none`, `unknown`), reason when unknown.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the constructed modulating song, 100% of section ends read their expected subtype and key (3 of 3).
- **SC-002**: The planted whole-song-key reading is rejected by the test (it gives `PAC` where `HC` is expected).
- **SC-003**: Reading the same song twice gives byte-identical JSON.

## Assumptions

- "Perfect" in the acceptance text means the perfect authentic cadence (`PAC`); half cadence means `HC`.
- Key changes are the song's declared ones (the song model already stores them); detecting unmarked modulations is
  out of scope.
- The chord labeller of the frozen theory definitions (root and quality from note weights) is reused; only the key
  and the cadence rules are applied here.
- The test is named `album.cadence_across_key_change` as the acceptance states.
