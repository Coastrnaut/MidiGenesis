# Feature Specification: Theory definitions research input for MG-725 (RP-183)

**Feature Directory**: `specs/rp-183-theory-definitions-input`
**Created**: 2026-12-05
**Status**: Draft
**Input**: Research lead request (2026-12-05). Engineering feature MG-725 (Round 6 id R6-176) heads Round 6's longest
dependency chain: it writes a frozen theory definitions spec, then a generator of constructed labelled fixtures.
MG-728 (reference checkers), MG-736 (key module), MG-742 (located voice-leading checkers) and MG-753 (cadence checkers)
build on it. This research feature gives MG-725's engineering agent literature-sourced input so it can go straight to
its own spec. It is input, not implementation: engineering owns the spec, the freeze and every file under
`docs/lab/engineering/`.

## Clarifications

### Session 2026-12-05

Autonomous run: each question resolved with the recommended default (reversible research-lead decision).

- Q: Which source is cited for rules Huron 2001 does not cover (leading tone, chordal seventh, cadences)? → A: Open
  textbooks read in full: Open Music Theory v1 (Shaffer, Hughes, Moseley; CC BY-SA 4.0) and Hutchinson, Music Theory
  for the 21st-Century Classroom (GFDL), with section locators; Huron 2001 stays the basis for the voice-leading rules
  and the note says plainly that Huron excludes tendency tones and cadences.
- Q: What is done with profile values found only in open implementations and not in an open copy of the paper? → A:
  They are listed with the implementation and file they come from, their agreement across implementations, and a
  GAP flag "not verified against the original table"; engineering verifies before freezing. Nothing is filled from
  memory.
- Q: Where are sources registered? → A: In a sources table in the README, because `docs/lab/paper/sources.json` is
  built by `build_sources.py` from the paper's claim files (`lit/C##.json`) and adding non-claim sources would change
  the paper register and its checks.
- Q: Which notation do worked examples use? → A: 4/4, bars and beats counted from 1, beats in quarter notes, pitches as
  scientific pitch names with MIDI numbers (C4 = 60), voices named S, A, T, B (or U, L for two voices).
- Q: Is the fixture-case proposal a JSON file or markdown? → A: Markdown tables in `fixture-cases.md` (a proposal for a
  human engineer); engineering's seeded generator stays the source of truth for counts and seeds.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Engineering writes the frozen definitions spec from one note (Priority: P1)

The MG-725 engineering agent opens one research note and finds, for every rule MG-725 names, an operational definition
precise enough to implement, the source with a locator, the known disagreements between sources with a recommended
choice, and at least one hand-worked example with its expected finding.

**Why this priority**: the definitions spec is frozen before any fixture or checker exists; a gap or ambiguity in it
propagates to four downstream features and cannot be fixed later without a new feature.

**Independent Test**: for each of the 10 rule entries named in FR-001, the note has a definition, a source locator, a
disagreements paragraph with a recommendation marked "recommendation, engineering decides", and at least one worked
example giving notes (bar, beat, voice, pitch) and the expected finding or the expected absence of one.

**Acceptance Scenarios**:

1. **Given** the note, **When** the engineer looks up parallel fifths, **Then** the entry states which voice pairs are
   compared, which onsets count, how rests and ties are treated, how compound intervals reduce, and what counts as
   parallel versus contrary motion.
2. **Given** the note, **When** the engineer looks up any rule, **Then** each source claim names the source and a
   locator (section, page or heading) and says whether it was read in full or only its metadata was checked.
3. **Given** two sources that define a rule differently, **When** the engineer reads the entry, **Then** both readings
   are stated and one is recommended, marked "recommendation, engineering decides".

### User Story 2 - Engineering plants hard negatives with the right labels (Priority: P1)

The engineer building the fixture generator finds each of the seven hard negatives MG-725 names (contrary fifths,
fifths across a rest, fifth to twelfth by contrary motion, static doubled octaves, inner-voice leading tone descending
by the inner-voice exception, crossing for one onset only, spacing exactly an octave) worked out with notes and a
label.

**Why this priority**: hard negatives are where checkers and definitions most often disagree; MG-725's acceptance
requires at least 200 per rule in the test split.

**Independent Test**: each of the seven hard negatives appears with a note list and an explicit label (which rule, and
whether it is a finding or not), and with the definitional choice that makes it a negative.

**Acceptance Scenarios**:

1. **Given** the note, **When** the engineer looks up "crossing for one onset only", **Then** the entry states the
   label under the recommended definition and under the alternative definition.

### User Story 3 - Engineering builds key fixtures and the key module from verified values (Priority: P2)

The engineer finds the published profile values for Krumhansl-Kessler 1982, Temperley 1999 and Albrecht-Shanahan 2013
with the open source each value was taken from, the matching procedure (correlation or distance), tie and ambiguity
handling, relative and parallel confusions, what each profile was derived from, and proposed construction parameters
for key passages in the six key classes MG-725 lists.

**Why this priority**: MG-736 must reproduce published profile values; a wrong or unverifiable value would fail its
acceptance silently.

**Independent Test**: every profile value in the note names an open source; every value that could not be checked
against an open copy of the original paper is marked as a gap.

**Acceptance Scenarios**:

1. **Given** the note, **When** the engineer reads the Albrecht-Shanahan entry, **Then** it states which values were
   verified, from where, and what remains unverified.

### User Story 4 - Engineering adopts or adapts a located-finding shape (Priority: P3)

The engineer finds a proposed located-finding JSON shape covering track, bar, beat, voices, rule id, severity and
evidence pitches, marked as a proposal.

**Independent Test**: the note contains one JSON example per rule family that parses as JSON.

### Edge Cases

- A rule the cited sources do not define precisely (for example, what "phrase end" means in a constructed passage)
  gets an explicit convention, marked as a convention.
- A source cannot be read (paywall, bot check): only its metadata is verified and the gap is stated; no value is
  taken from memory.
- Two open implementations label different profiles with the same name (for example "temperley"): the note says so.
- Ties and sustained notes: a tied continuation is not a new onset.
- Voice crossing at a unison: crossing requires strict inversion of order.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The definitions note MUST cover these 10 entries: parallel fifths; parallel octaves and unisons; hidden
  (direct) fifths and octaves in the outer voices; voice crossing; spacing wider than an octave between adjacent upper
  voices; range against the instrument profile; unresolved leading tone; unresolved chordal seventh; cadence type at
  phrase ends (perfect authentic, imperfect authentic, half, plagal, deceptive); key finding.
- **FR-002**: Each rule entry MUST give an operational definition that states the voices compared, the onsets
  sampled, the treatment of rests and ties, compound-interval reduction, and the motion classes (parallel, similar,
  contrary, oblique) where they matter.
- **FR-003**: Each entry MUST cite at least one source with a locator and its access status (read in full from an open
  copy, or metadata only).
- **FR-004**: Each entry MUST list known definitional disagreements between sources and give a recommended choice
  marked "recommendation, engineering decides".
- **FR-005**: Each rule entry MUST have at least one hand-worked example: a note list with bar, beat, voice and pitch,
  and the expected finding or its absence.
- **FR-006**: The note MUST work out the seven hard negatives named by MG-725, each with a label.
- **FR-007**: The key-finding entry MUST give the profile values with the open source of each, the matching procedure,
  tie and ambiguity handling, relative and parallel confusions, and what each profile was derived from; values not
  verifiable from an open source MUST be marked as a gap and never filled from memory.
- **FR-008**: The note MUST include a located-finding JSON shape marked as a proposal.
- **FR-009**: A fixture-cases document MUST propose constructed cases per rule (positives and hard negatives), per key
  class (the six classes of MG-725: clear diatonic, melody only, bass and chords only, modal Dorian and Mixolydian,
  relative-pair ambiguous, chromatic and pentatonic controls) and contradiction cases (chord map in a different key
  than the notes), each with construction parameters and an expected label. No passage may be derived from an existing
  piece: every passage is fully determined by the parameters stated in its case (scale-degree pattern, rhythm
  template, voicing rule, transposition, seed), so a reviewer can rebuild it without any source music.
- **FR-010**: A README MUST state status, how engineering should use the folder, limitations, and a sources table
  (the register decision of the Clarifications).
- **FR-011**: The feature MUST NOT change product files, tests, build files, `specs/mg-*`, anything under
  `docs/lab/engineering/` or `docs/lab/round6/`, the paper ledger or the manuscript, and MUST NOT create MG ids or
  repository tooling scripts.
- **FR-012**: Quotes from sources MUST be 15 words or fewer; no music is copied.
- **FR-013**: Sources MUST be primary literature or open access; paywalls and bot checks are never bypassed (a refused
  host is recorded and another open source used); OpenAlex calls stay under 60, with the key sent only as a bearer
  header and never printed, logged or committed.

### Key Entities

- **Rule entry**: id, definition, source(s) with locator and access status, disagreements, recommendation, worked
  examples, hard negatives.
- **Profile record**: profile name, 24 values (12 major, 12 minor), open source of the values, derivation, verification
  status.
- **Fixture case**: case id, rule or key class, texture, construction parameters, planted location, expected label.
- **Located finding (proposal)**: rule id, track, bar, beat, voices, severity, evidence pitches, definition version.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 10 of 10 entries of FR-001 have a definition, a cited source with locator, a disagreements paragraph and
  at least one worked example.
- **SC-002**: 7 of 7 named hard negatives are worked out with a label.
- **SC-003**: 100% of profile values carry an open source; every unverifiable value is marked as a gap (0 values
  stated without a source).
- **SC-004**: Fixture cases cover all 9 rules (FR-001 entries 1-9) with at least one positive and one hard negative
  each, and all 6 key classes with construction parameters, plus contradiction cases.
- **SC-005**: Every JSON example in the note parses.
- **SC-006**: 0 files changed outside `docs/lab/eng-support/theory-definitions/` and
  `specs/rp-183-theory-definitions-input/`.

## Assumptions

- MG-725's scope in `docs/lab/engineering/rounds/round6/round6-plan.md` (main) and the R6-176 prompt are the
  authoritative statement of what engineering needs; MG-728, MG-736, MG-742 and MG-753 are the downstream readers.
- Huron 2001 does not cover tendency-tone resolution or cadences; those entries use open textbooks (Open Music Theory,
  CC BY-SA 4.0; Hutchinson, Music Theory for the 21st-Century Classroom, GFDL) as the cited basis, flagged as such.
- The research paper source register (`docs/lab/paper/sources.json`) is built from claim files and is not a general
  register; sources go into the README table instead.
- Offline after the source checks; no provider spend; fewer than 60 OpenAlex calls.
