# Feature Specification: Graded construct planting classes in the one planted-fixture generator

**Feature Branch**: `feat/mg-705-730-metric-verification`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-717 (R6-145) Graded construct planting classes in the one planted-fixture generator (level set frozen by hash). Why: theme T25 (Metric construct validity); informs paper reasons C13-R1, C15-R3, C17-R2, C15-R2 (moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: sensitivity tests run on known groups and graded levels whose truth comes from construction by a frozen generator, not from a metric (C13-R1, C15-R3). Basis: Yang & Lerch 2020, doi:10.1007/s00521-018-3849-7; Campbell & Fiske 1959, doi:10.1037/h0046016; Cronbach & Meehl 1955, doi:10.1037/h0040957. Acceptance scenarios: each level is reproducible from (song, construct, level, seed); the planted quantity measured directly on the output equals its label (e.g. 40% planted gives 40% repeated bars); level 0 is byte-identical to the input; the committed manifest hash matches a regeneration; the generator source includes no metric header (checked). Failure that must be detectable: a level's directly counted quantity differs from its label, the level set changes after its hash was frozen without a deviation entry, or the generator reads a metric."

## Clarifications

### Session 2026-12-06

- Q: Which constructs? → A: Repetition, loop vs form, motif recurrence, pitch order, onset regularity, chord fit, register separation, dynamics, density; one planted quantity each.
- Q: Levels? → A: 6 graded levels per construct, 0 = untouched; 3 seeds per level.
- Q: Relation to R6-018 planted transforms? → A: Same library and label schema; R6-018's classes label detector targets (motif variants), these classes label metric constructs; the seeded-edit and seeded-fault features add their classes to the same library where they plant faults.
- Q: Who may change the level set later? → A: Nobody silently: a change needs a new manifest hash and a deviation entry in E43.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Graded levels with known truth (Priority: P1)

An experiment runner testing whether a metric is sensitive to a musical construct (for example repetition) needs songs
in which that construct is present to a known, graded degree. The planting library takes a main-set song, a construct,
a level and a seed, and returns the changed song with a label saying exactly what was planted and how much. The truth
comes from construction (what the generator did), never from a metric.

**Why this priority**: sensitivity and known-groups validity tests are meaningless if the "truth" is itself measured by
a metric (C13-R1, C15-R3).

**Independent Test**: `core.r6_construct_levels` plants every construct at every level with every seed on the 24
main-set songs and checks reproducibility, level 0 identity and the manifest.

**Acceptance Scenarios**:

1. **Given** a song, construct, level and seed, **When** the planting runs twice, **Then** both outputs and labels are
   byte-identical.
2. **Given** level 0 of any construct, **When** it is planted, **Then** the output is byte-identical to the input (same
   composition hash and same SMF bytes) and the label states 0 planted units.
3. **Given** the full level set (24 songs x 9 constructs x 6 levels x 3 seeds), **When** it is regenerated, **Then**
   its manifest equals the committed `tests/r6/metamorphic/levels/manifest.json` byte for byte.
4. **Given** an unknown construct name or a level outside 0..5, **When** planting is requested, **Then** it fails with
   `construct.unknown` or `construct.bad_level` and produces nothing.

---

### User Story 2 - Labels equal directly counted quantities (Priority: P1)

For each planted song, an independent count on the output (compared with the input) of the construct's planted unit
equals the number in the label: e.g. at level 2 (40%) of repetition, the number of bars changed into a copy of their preceding
(input) bar equals 40% of the eligible bars, rounded half up, and equals the label.

**Why this priority**: a label that does not match the notes would make every validity statistic wrong.

**Independent Test**: `core.r6_construct_levels_labels` recounts every label of the level set with counting code that
lives in the test (not in the generator).

**Acceptance Scenarios**:

1. **Given** any planted output, **When** the test recounts the planted units directly from input and output, **Then**
   the count equals the label's `planted` (and for pitch order, the label's `changed`).
2. **Given** a fraction construct at level L, **When** it is planted, **Then** `planted = round_half_up(L/5 x eligible)`.
3. **Given** a label whose count is altered by one (planted defect in the test), **When** it is recounted, **Then** the
   mismatch is reported.
4. **Given** MG-287's one-level pitch-shuffle degradation, **When** it is produced, **Then** it equals the pitch-order
   construct at level 5 (a preset of this library), byte for byte with its previous output.

---

### User Story 3 - The level set is frozen and the generator never reads a metric (Priority: P2)

**Why this priority**: the level set feeds the E43 entry; a silent change would void the experiment's freeze.

**Independent Test**: `governance.r6_construct_levels_frozen` checks the committed manifest's sha256 against the frozen
hash record and checks the generator sources' includes.

**Acceptance Scenarios**:

1. **Given** the committed manifest, **When** its sha256 differs from the frozen hash and no deviation entry names the
   new hash, **Then** the check fails.
2. **Given** a deviation entry (date, reason, old and new hash) naming the current hash, **When** the check runs,
   **Then** it passes and reports the deviation.
3. **Given** the generator sources, **When** any of them includes a metric, evaluation, detector or other analysis
   header (anything but the planting library's own header and core headers), **Then** the check fails naming the file.

### Edge Cases

- A construct with no eligible unit in a song (e.g. register separation in a one-track song) plants 0 units at every
  level; the label states `eligible: 0` and the output equals the input.
- Bars of different length (meter change) are never copied onto each other (they are not eligible pairs).
- Motif recurrence plants `min(level, eligible bars)` occurrences; the label states pre-existing occurrences separately.
- Pitch order may leave a selected note at its own pitch (a shuffle fixed point or an equal pitch); the label states
  both the selected positions and the notes whose pitch changed, and the recount checks both.
- Drum tracks (channel 10, drums or percussion role) are never changed by any construct.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The one planting library of MG-675 MUST offer nine construct planting classes, each with one planted unit:
  `repetition` (bars replaced by a copy of the preceding bar), `loop_form` (4-bar blocks after the first replaced by a
  copy of the first block, i.e. one section looped instead of a form), `motif_recurrence` (top-voice bars replaced by
  the bar-1 motif), `pitch_order` (pitched notes whose pitches are shuffled within their track), `onset_regularity`
  (pitched notes moved off their onset by a sixteenth of a beat), `chord_fit` (chord events moved a tritone away from
  their notes), `register_separation` (bass notes moved into the top voice's octave), `dynamics` (pitched-note velocities
  flattened to the song's mean velocity) and `density` (top-voice notes split in two).
- **FR-002**: Each class MUST have 6 levels (0..5). Fraction classes plant `round_half_up(L/5 x eligible)` units;
  `motif_recurrence` plants `min(L, eligible)` occurrences. Level 0 plants nothing and returns the input unchanged. A unit is eligible only if its edit changes the song
  (e.g. a bar already equal to its preceding bar is not eligible for repetition), so the directly counted changed
  units equal the label; pitch order, whose shuffle may leave a note's pitch in place, labels selected and changed
  notes separately.
- **FR-003**: A planting MUST be a pure function of (song, construct, level, seed): no clock, no global random state,
  integer arithmetic and the portable seeded random stream only.
- **FR-004**: Each planting MUST return a label in the one MG-675 label schema `midigenesis.r6.planted_labels.v1`,
  marked `class: construct` (MG-675's transform labels are the `transform` class), with song id, construct,
  level, seed, eligible, planted (and `changed` for pitch order, `existing` for motif recurrence), the planted units
  (bar, block, chord or note indices) and the input and output composition hashes.
- **FR-005**: Labels MUST come from construction only; the generator sources MUST include no metric, evaluation,
  detector or other analysis header. The recount used by the tests lives in the tests.
- **FR-006**: MG-287's `validity::degrade` MUST become a preset of `pitch_order` at level 5, producing the same output as
  before for every song and seed (no second generator).
- **FR-007**: The level set (24 R6-004 main-set songs x 9 constructs x 6 levels x 3 seeds, seeds 20261203, 20261204,
  20261205) MUST be summarised in `tests/r6/metamorphic/levels/manifest.json` (schema
  `midigenesis.r6.construct_levels.v1`: per song and construct the input hash, the planted counts per level and seed
  and one hash over the outputs) and its sha256 MUST be recorded in `tests/r6/metamorphic/levels/frozen.json`.
- **FR-008**: A change of the manifest after the freeze MUST be refused by the governance check unless `frozen.json`
  holds a deviation entry (date, reason, old hash, new hash, the E43 deviation reference) whose new hash is the
  current one; nobody changes the level set silently.
- **FR-009**: Errors: `construct.unknown`, `construct.bad_level`. No exit code or diagnostic is added elsewhere.
- **FR-010**: Offline only, zero outbound connections, 0 USD, Qt-free core; constructed variants of the repository's
  own MGL songs only (no copied music); manifest and labels hold no user paths (song ids only).

### Key Entities

- **Construct class**: name, planted unit, eligibility rule, level rule.
- **Planting request**: song id, construct, level (0..5), seed.
- **Construct label**: the planted units and counts (FR-004).
- **Level-set manifest**: per song and construct, input hash, counts and output hash; frozen by sha256.
- **Freeze record**: frozen hash plus deviation entries.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 3,888 plantings are reproducible (two runs identical) and every level-0 output is
  byte-identical to its input.
- **SC-002**: 100% of labels equal the independent recount; a planted label defect is detected.
- **SC-003**: The regenerated manifest equals the committed one byte for byte and its sha256 equals the frozen hash.
- **SC-004**: The generator sources include 0 metric or analysis headers other than the planting library's own.
- **SC-005**: MG-287's degradation output is unchanged on its synthetic calibration set (same pitches for every note).
- **SC-006**: `core.r6_construct_levels`, `core.r6_construct_levels_labels` and `governance.r6_construct_levels_frozen`
  pass.

## Assumptions

- The 24 R6-004 main-set songs are `tests/fixtures/r6/main/songs/main-01..24.mgl`; levels of the sealed holdout songs
  are generated later by the same library on the R6-230 evidence build (out of scope here; out/r6-holdout is not read).
- "Top voice" and "bass" follow MG-675's definitions (lead track, else highest mean pitch; lowest mean pitch).
- Later seeded-edit and seeded-fault features add their classes to this same library and label schema.
- The E43 entry that freezes this hash for its stratum is written by the experiment feature, not here.
- A `studio validity levels` command is out of scope for this feature (reachable through the library and the test
  program's `--write` mode); it is a reversible lead decision and can be added as a follow-up.
