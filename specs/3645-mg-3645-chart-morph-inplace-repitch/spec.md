# Feature Specification: In-place re-pitch mode for voice-leading and search ops in chart-morph

**Feature Branch**: `feat/mg-3643-seq-recurrence` (slot group branch)

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3645: chart-morph refuses the vl_* and search_* catalogue ops on existing notes; add an in-place mode that changes pitches only (onsets, durations, velocities and note count identical, result in key), with parameter-contract rows and replay tests; explain the ot_register_partition and comp_block no-ops on a clavinet part."

## Context

On build 4cf5b6f99, `midigenesis chart-morph` with `strategy` set to any of the 13 voice-leading and search ops
(`vl_assignment_motion`, `vl_common_tone`, `vl_contrary_outer`, `vl_register_aware`, `vl_shortest_path`,
`vl_spacing_targets`, `search_bidirectional_phrase`, `search_cadence_target`, `search_dp_smooth`,
`search_exact_endpoint`, `search_forward_check`, `search_interval_budget`, `search_rhythm_conditioned`) refuses every
section with `[chart.morph.strategy] Use an enabled existing-part performance strategy and a nonnegative seed`: these
ops have no existing-part adapter and are usable only as policy match filters. Music cannot re-voice or re-pitch an
existing part in place. Music's head-to-head (decision 175) found velocity and duration morphs worth at most +0.0005
CHART; pitch and voicing are the lever, so the lead extended the scope (2026-12-17) to the `expect_*` ops and to the
`motif_*` ops that have no existing-part adapter yet (29 ops in all, listed in FR-001). About 40 titles sit just under the target and in-place voicing is their best lever (owner
decision 173). Music also found that `ot_register_partition` and `comp_block` change nothing on a clavinet part.

## Clarifications

### Session 2026-12-17

Autonomous run (no questions asked; each answer is the recommended default, a reversible lead-side decision).

- Q: What register does the op work in? → A: The lowest to highest pitch of the section's edited notes; when that
  spans less than 12 semitones it is widened to 12, half below and half above (the extra semitone above), clamped to
  0..127.
- Q: Which key counts as "in key" when the chart declares none? → A: The key the chart compiles to (the same key every
  other chart-morph edit uses); the morph report already states whether the key was declared.
- Q: Do `indices`, locked notes and `input_policy` combine with the in-place mode? → A: Yes, through the existing
  rules: the input policy is applied first, locked and unselected notes keep their pitch, `strength` still requires an
  input policy and pitch changes are never blended.
- Q: How does the catalogue classify these ops afterwards? → A: As existing-part profiles (they now have an adapter);
  the metadata snapshot is regenerated and their policy selector use is unchanged.
- Q: How is the no-op cause recorded? → A: In the contract table as rows marked for the clavinet input, and in this
  feature's research notes, with the measured fields changed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Re-voice an existing part in place (Priority: P1)

Music runs chart-morph on one lane and section of a chart with `strategy` `vl_register_aware` (or any of the 29 ops)
and a seed. The section's existing notes keep their onsets, velocities and count and their durations (except recorded overlap trims); only their pitches change,
following the op's voicing or line, and every changed pitch is in the chart's key.

**Why this priority**: it removes the refusal that blocks Music's best lever (AC-1, AC-2).

**Independent Test**: on a synthetic chart with a CLAV or ORGAN lane, run chart-morph with each op and compare the
morphed notes with the originals field by field.

**Acceptance Scenarios**:

1. **Given** a synthetic funk chart with a CLAV lane of short stabs and an ORGAN lane of held chords, **When**
   chart-morph runs `vl_register_aware` or `vl_spacing_targets` on a section of either lane, **Then** it succeeds, the
   note count, onsets, durations and velocities are identical, at least one pitch changes, and every pitch is in key.
2. **Given** the same chart, **When** chart-morph runs each of the other 11 ops, **Then** each either succeeds under the
   same field rule or refuses with an error that names the op and the reason.
3. **Given** a section the op cannot re-pitch (for example the op produces no material in the section), **When**
   chart-morph runs, **Then** it refuses with code `edit.repitch` and a message naming the op and the reason; the chart
   is unchanged.

---

### User Story 2 - Contracts and replay (Priority: P2)

A maintainer finds the in-place mode of each of the 29 ops in the parameter-contract table and a replay test that
gives the same pitches for the same input and seed.

**Why this priority**: catalogue governance (AC-3).

**Independent Test**: the parameter-contract check passes with fresh committed files that carry in-place rows; the
replay test runs each op twice per seed on a synthetic lane and compares pinned fingerprints.

**Acceptance Scenarios**:

1. **Given** the committed contract table, **When** the parameter check runs, **Then** each of the 29 ops has an
   in-place row with fingerprints on a synthetic chord lane and a synthetic line lane and an effect verdict, and the
   table is fresh.
2. **Given** a seed, **When** the in-place mode runs twice on the same synthetic lane, **Then** both outputs are
   identical and equal the pinned fingerprint.

---

### User Story 3 - Explain the reported no-ops (Priority: P2)

Music learns why `ot_register_partition` and `comp_block` changed nothing on a clavinet part, and the contracts say so.

**Why this priority**: AC-4; stops Music spending runs on edits that cannot move the score.

**Independent Test**: reproduce both on a synthetic clavinet lane shaped like the report (short single-note stabs on
sixteenth positions) and record the cause; a defect is fixed, an intended no-op is marked in the contracts.

**Acceptance Scenarios**:

1. **Given** a synthetic clavinet lane of short single-note stabs, **When** each op runs in chart-morph, **Then** the
   observed change (fields changed, count) is recorded with its cause in the contract table and the feature notes.
2. **Given** a cause that is a defect, **When** the fix lands, **Then** a regression test shows the change.

### Edge Cases

- Simultaneous notes (chords): voices are matched by pitch rank within each onset, so a chord stays a chord with the
  same number of voices.
- Two notes of the same pitch overlapping after re-pitching: trimmed or moved as in FR-004, never refused.
- No op material sounding at or before a note: the nearest later material is used; none in the whole section: refusal.
- Drum lanes (channel 10): refused, as for other pitched edits (`chart.morph.role`).
- Locked notes and notes outside `indices` keep their pitch, as for every existing-part edit.
- A lane whose notes span less than an octave: the op works in the lane's register widened to 12 semitones (half below,
  half above, the extra semitone above), clamped to 0..127.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: chart-morph MUST accept these 29 ops as in-place re-pitch strategies (seed 0..2147483647) instead of
  refusing them: the 6 `vl_*` and 7 `search_*` ops of the Context; `expect_controlled_surprise`,
  `expect_implication_realization`, `expect_leap_compensation`, `expect_phrase_arch`, `expect_repetition_avoidance`;
  `motif_fragmentation`, `motif_interpolation`, `motif_interval_contraction`, `motif_interval_expansion`,
  `motif_inversion_answer`, `motif_pitch_rotation`, `motif_recombination`, `motif_repetition`,
  `motif_retrograde_answer`, `motif_sequence_down`, `motif_sequence_up`. The `motif_*` ops that already have an
  existing-part adapter (augmentation cycle, metric displacement, metric reinterpretation, progressive rhythm,
  rational augmentation and diminution, rhythm rotation) keep it unchanged.
- **FR-002**: The in-place mode MUST change pitches only: note count, order, onsets and velocities of every edited note
  MUST equal the input; durations MUST equal the input except recorded overlap trims (FR-004).
- **FR-003**: The op's own material for the section MUST guide the new pitches: the op runs on the section (the
  chart's tempo map, key and chords (when the chart has no chord in the section: one diatonic triad per bar,
  rooted on the scale pitch class nearest the bar's lowest note), the lane's register widened to at least one octave, the given seed and
  parameters); each existing note takes a pitch from the op's notes sounding at its onset (else the last earlier
  onset, else the first later onset), matched by pitch rank within simultaneous notes (note r of k, counted from 0, takes guide note
  round(r*(m-1)/(k-1)) of m); a single note takes the op
  pitch nearest its own pitch (ties lower).
- **FR-004**: Every re-pitched note MUST be in the chart's key: a guide pitch outside the scale moves to the nearest
  scale pitch (ties lower). Same-pitch overlaps (the chart writer refuses them) are resolved deterministically without
  refusing the section: two notes at the same onset on the same pitch move the later one (input order) to the nearest
  free scale pitch in the register (above first); an earlier note still sounding when a later note on its pitch starts
  is trimmed to end at that onset. Each trim is reported in the chart-morph answer (`repitch_trims`: index, duration
  before and after). A re-pitched note that would overlap a locked note on its pitch outside the section keeps its
  original pitch and duration. The note count never changes; if a same-onset collision has no free scale pitch the
  section is refused with `edit.repitch` naming the onset (reported, never a silent deletion).
- **FR-005**: A refusal (empty guide, the op refusing the section, or a same-onset group with no free scale pitch)
  MUST use code `edit.repitch` and name the op and the reason (for example "vl_register_aware
  produced no notes in the section").
- **FR-006**: The op parameters MUST be validated as for every existing-part edit (unknown name, range and integer
  checks), so the parameter check reports agreement for the in-place mode.
- **FR-007**: The parameter-contract table MUST hold one in-place row per op (29) with fingerprints on two synthetic lanes
  (a four-voice chord lane and a single-note line lane) and an effect verdict; the table is regenerated by its tool.
- **FR-008**: A replay test MUST run each op in place twice for seeds 1..3 on both synthetic lanes and match pinned
  fingerprints; a chart-morph test MUST cover AC-2 on a synthetic funk chart with CLAV and ORGAN lanes.
- **FR-009**: The causes of the `ot_register_partition` and `comp_block` no-ops on a clavinet lane MUST be reproduced
  on a synthetic lane and recorded (fixed, or marked as no-op for that input in the contract table with the cause).
- **FR-010**: Existing ops' outputs MUST stay byte-identical; the policy match filters that use these ops keep their
  behaviour.
- **FR-011**: Deterministic, Qt-free core, stable ordering only.
- **FR-012**: The in-place mode MUST combine with `indices`, locked notes and `input_policy` through the existing
  chart-morph rules (policy first; locked and unselected notes keep their pitch; pitch changes never blended).
- **FR-013**: The catalogue metadata MUST classify the 29 ops as existing-part profiles (regenerated snapshot); their use
  as policy match filters is unchanged.

### Key Entities

- **Guide**: the notes the op generates for the section (never written to the chart).
- **Onset group**: existing notes sharing one onset, ordered by pitch.
- **In-place contract row**: op id with an in-place marker, fingerprints on the two synthetic lanes, effect verdict.

- **FR-014** (lead, 2026-12-17): When any chart-morph request (any op, in-place or not, a policy or explicit changes)
  leaves every note unchanged and omits none, the answer MUST carry `no_op` with `op`, `code`, `reason` and
  `message` ("no_op: <op> <code>"). Codes: `no_matching_notes` (the lane has no notes in the section, or a policy
  matched none), `already_at_target` (the in-place guide equals the current pitches, or every explicit change equals
  the current value), `no_matching_notes_or_already_at_target` (another editor returned the notes unchanged),
  `parameter_at_identity` (the editor's changes round to nothing at the given strength).
- **FR-015** (lead, 2026-12-17, Music run 163): policy-only mode. A request with `input_policy` and no strategy, or
  with `strength` 0, MUST apply only the input policy to the selected notes (all when no `indices`) and return the
  usual preview with `source_sha256` for approval; `strength` accepts [0, 1] with an input policy.
- **FR-016** (lead, prototype 6; Codex R7-13; Music R7 part b §3): `morph.params` (an object of op parameter
  names and numbers) MUST reach the op (in place and every other existing-part editor). Each name is checked against
  the op's catalogue contract: an unknown name is refused `chart.morph.params_unknown`, a value outside the range or a
  fraction of an integer parameter `chart.morph.params_range`, a non-number `chart.morph.params`; `params` without a
  strategy is refused like `seed`. The default value reproduces the no-parameter answer byte for byte. The
  `--catalog` listing carries each op's parameter contract (name, min, max, default, integer). Acceptance: Music's
  T1-T4 on the synthetic fixture sections (catalog.mg3645_params).
- **FR-017** (lead, eng-r7-p3): a re-pitch undone because it would overlap a locked note MUST be reported in
  `repitch_reverted` (index, from, to, reason `locked_overlap`).
- **FR-018** (lead; Music R7 part b §4): the parameter-contract effect verdict MUST also sample interior values
  (quarter points, and each whole value of a range of at most 8), so an effect only between the bounds (rg_hemiola
  `variant` at 1) is recorded as "changes output at an interior value".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: chart-morph no longer refuses any of the 29 ops as unsupported: on the synthetic chart each run is
  accepted or refused with `edit.repitch` naming the op and the reason (FR-005), and `vl_register_aware` and
  `vl_spacing_targets` are always accepted; for each accepted run 100% of notes keep
  onset and velocity, durations change only by reported trims, and the note count is unchanged.
- **SC-002**: `vl_register_aware` and `vl_spacing_targets` change at least one pitch on both the CLAV and the ORGAN
  fixture section, with 100% of pitches in key.
- **SC-003**: 29 in-place contract rows, fresh; replay matches pinned fingerprints for 3 seeds on 2 lanes per op.
- **SC-004**: Both reported no-ops have a recorded cause and a resolution (fix with a regression test, or a marked
  contract row).
- **SC-005**: No existing op's fixture fingerprint or contract row changes.

## Assumptions

- "In key" is the chart's key scale, as for the other catalogue edits.
- Music's repros are private; only synthetic fixtures are committed. Their shape (short CLAV stabs at sixteenth
  positions, ORGAN chords) informs the synthetic fixtures.
- `strength` blending stays tied to input policies (unchanged); pitch changes are indivisible.
- The ledger binding and recording are the lead's.
