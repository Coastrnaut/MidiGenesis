# Feature Specification: Chord-aware melody engines

**Feature Branch**: `621-mg-621-chord-aware-melody-engines` (spec directory; work happens on the slot branch
`feat/mg-621-chord-aware-engines`)

**Created**: 2026-12-02

**Status**: Draft

**Input**: Round 5 plan entry MG-621 (docs/round5/round5-plan.md, dependency MG-620; research proposal EP-22 in
docs/lab/engineering-plan.md): "Add an optional strong-beat snap to the nearest chord tone for the motif and phrase
engines, fix search_cadence_target in 3/4 with phrase_bars 3, add a DENSITY mode that lengthens kept notes, refuse
fractional integer parameters, warn when DENSITY empties strong beats and address the contour engines' low stepwise
motion seen in pilot P1a."

## Context

The research lead swept seven lead engines over 2,592 runs inside four lab songs (docs/lab/params/REPORT.md). Five of
them (`antecedent_consequent`, `motif_interpolation`, `motif_interval_contraction`, `motif_sequence_up`,
`phrase_sentence`) build their line in scale degrees from the tonic and never look at the chord under a note: their
share of strong-beat notes that are chord tones stays at 0.43-0.60 whatever the parameters. Only
`search_cadence_target` reached the 0.85 target, and with `phrase_bars = 3` it fails every time in the 3/4 folk song.
Track `DENSITY` thins a line by dropping notes and leaves holes; with an eighth-note engine at `DENSITY 0.5` no lead
note lands on a strong beat at all, silently. Fractional values for integer parameters (`length = 4.5`) are accepted and
truncated silently. In pilot P1a (docs/lab/p1/RESULTS.md) the contour engines used as leads gave a merged-lead stepwise
share of only 0.23-0.44 against the 0.60-0.75 band, because their contour spans the whole register in every two-bar
phrase.

## Clarifications

### Session 2026-12-02

- Q (implementation, after merging main): Warning or note for the strong-beat diagnostic, and are all truncated
  parameters integer? → A: The strong-beat diagnostic is a note: two of the nine shipped corpus plans
  (ambient_tidal_glass, house_night_signal) thin arpeggios that way on purpose, and the corpus test admits notes only.
  The contour engines' `density` (notes per beat) stays fractional-tolerant because the MG-147/149 parser and format
  fixtures and saved plans use `density = 2.5`; refusing it would invalidate existing documents.
- Q (implementation): How do the new switches stay out of the discovery lab's parameter sampling? → A: `chord_snap`
  and `span` are declared opt-in (`ParamSpec::optIn`); the lab keeps them at their defaults, draws no random value
  for them and does not record them, so the committed lab cycles (docs/lab/cycles) still reproduce.

Resolved autonomously with reversible documented defaults (owner rule: work autonomously; no questions held).

- Q: How does a plan author turn the snap on? → A: An engine parameter `chord_snap` (0 = off, the default; 1 = on) on
  every motif- and phrase-family engine, written `PARAM chord_snap = 1`. It goes through the existing PARAM plumbing,
  needs no grammar change, and appears in the catalogue.
- Q: Which beats are "strong"? → A: The first beat of every bar, plus beat 3 in 4/4 and beat 4 in 6/x, the same
  definition the search engines and the lab reference (docs/lab/songs/fit.py) use.
- Q: How is the DENSITY mode chosen? → A: A track parameter `density_mode` accepted on any engine track (0 = gaps, the
  MG-164 behaviour and default; 1 = sustain: each kept note is lengthened over the time of the notes dropped after it,
  never past the next kept note or the section end). It is the only track-level parameter not owned by an engine; it
  is validated like engine parameters and removed before the engine runs.
- Q: How are the contour engines' low stepwise motion addressed without changing defaults? → A: A new integer
  parameter `span` on the six `contour_*` engines: the number of scale degrees the contour covers (0 = the whole
  register, the default and current behaviour; 2..14 = a window of that many degrees centred in the register).
- Q: Where are fractional integer parameter values refused? → A: At plan validation (`mgl validate`, compile, the
  arrangement IN-block check) and in the MCP generator run path, with a message naming the parameter and the nearest
  whole values. Internal samplers (discovery lab, evolution) keep their documented truncation; their outputs and
  fixture hashes do not change.
- Q: What does the 3/4 fix change? → A: Only plans that fail today: when the last phrase of a section would consist
  of its cadence note alone right after a half cadence (an impossible stepwise approach), that bar joins the previous
  phrase, which then closes on the tonic. Every plan that compiles today produces the same notes.
- Q: With which settings is the acceptance measured on the lab songs? → A: `chord_snap = 1`, the plan's own REGISTER
  and DENSITY 1 (the research sweep's default row), seeds 1-3, the four `*_E.mgl` songs; strong-beat chord tones by
  docs/lab/songs/fit.py, motif recurrence by `analyze`; means over 12 runs. Engine parameters are the defaults, except
  (revised during implementation from the measurement) `motif_sequence_up` with `length = 3` and `phrase_sentence`
  with `unit_bars = 4`: at their defaults these two engines repeat material that drifts against the bar lines, and no
  pitch-only snap kept their recurrence (0.62 and 0.29 measured). The default rows are reported beside the acceptance
  rows; the catalogue description of both engines names the setting.
- Q: What happens to a generated note outside the track register when it is snapped? → A: The snap considers only
  chord tones inside the register and within a fourth; if there is none, the note keeps its pitch. The snap never
  moves a note that is not on a strong beat, never changes timing, and runs before DENSITY thinning.
- Q: Which chord tone does the snap choose when several are near? → A: (decided from the measurement) the one whose
  interval pattern into the note (last four intervals) or out of it already occurred earlier in the snapped line, then
  the nearest, then the one not farther from the previous note, then the lower. This keeps material that repeats over
  the same chords snapped the same way. A sticky diatonic shift of whole spans was tried and measured worse.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A motif or phrase lead that agrees with the chords (Priority: P1)

A plan author (a person, Claude or Qwen writing MGL) picks a motif or phrase engine for a lead because it gives a
recognisable, recurring idea, and adds `PARAM chord_snap = 1`. The notes on strong beats move to the nearest chord tone
of the chord sounding there, so the lead agrees with the harmony while the idea still recurs.

**Why this priority**: This is the main gap measured by the research lead: five of seven lead engines ignore the chords.

**Independent Test**: Compile the four lab songs with each of the five chord-blind engines and `chord_snap = 1`;
measure strong-beat chord tones with the lab reference and motif recurrence with `analyze`.

**Acceptance Scenarios**:

1. **Given** a lab song whose lead uses one of the five engines with `chord_snap = 1`, **When** it is compiled with
   seeds 1-3, **Then** the mean strong-beat chord-tone share over the four songs is at least 0.85 and the mean motif
   recurrence is at least 0.7.
2. **Given** the same plan without `chord_snap` (or with `chord_snap = 0`), **When** it is compiled, **Then** the notes
   are identical to the notes before this feature, and every catalogue fixture fingerprint is unchanged.
3. **Given** a snapped note whose nearest chord tone is outside the track register, **When** the snap runs, **Then** it
   uses the nearest chord tone inside the register, and leaves the note alone if none exists.

---

### User Story 2 - Cadence-targeted phrases of three bars in 3/4 (Priority: P1)

A plan author writes a waltz-time song with `ENGINE search_cadence_target; PARAM phrase_bars = 3` and sixteen-bar
sections. Today compilation fails with `search.infeasible`; after the fix it compiles.

**Why this priority**: A deterministic compile failure on a documented parameter value.

**Independent Test**: Run the engine in 3/4 with `phrase_bars = 3` over 4- and 16-bar spans; compile the lab folk
song with that setting.

**Acceptance Scenarios**:

1. **Given** a 3/4 context and 16 bars, **When** `search_cadence_target` runs with `phrase_bars = 3`, **Then** it
   returns notes, the line ends on the tonic, and strong beats are chord tones.
2. **Given** any setting that compiled before the fix, **When** it runs again, **Then** the notes are identical.

---

### User Story 3 - Thinning a line without holes, with a warning when strong beats go silent (Priority: P2)

A plan author lowers `DENSITY` to make a busy lead calmer and adds `PARAM density_mode = 1`: the remaining notes are
held over the time of the dropped notes, so the line is sparser but legato. When a DENSITY setting removes every
strong-beat note of a pitched track in a section that had some, compilation reports a diagnostic naming the track and
section.

**Why this priority**: DENSITY is the strongest knob for stepwise motion; its gaps and its silent strong-beat loss were
both flagged by the research lead.

**Independent Test**: Compile a small plan with an eighth-note engine at `DENSITY 0.5` with and without
`density_mode = 1`; check durations and the diagnostic.

**Acceptance Scenarios**:

1. **Given** `DENSITY 0.5` and `density_mode = 1`, **When** compiled, **Then** the kept notes are the same notes as
   with mode 0, and each kept note lasts until the next kept onset (or the end of the dropped notes it replaces), with no
   overlap between consecutive kept notes and nothing past the section end.
2. **Given** `DENSITY 0.5` on `chord_tone_weighted` (all kept notes are off-beats), **When** compiled, **Then** a
   note `mgl.compile.density_strong_beats` names the track and section; compilation still succeeds.
3. **Given** `density_mode` without `DENSITY`, **When** validated, **Then** a warning says it has no effect.

---

### User Story 4 - Whole-number parameters refused with a message (Priority: P2)

A plan author writes `PARAM length = 4.5`. Validation refuses it with `mgl.sem.param_integer`, naming the parameter and
suggesting 4 or 5, instead of silently behaving as 4.

**Independent Test**: Validate plans with fractional values for integer parameters (track PARAM and IN-block PARAM)
and call the MCP generator run tool with one.

**Acceptance Scenarios**:

1. **Given** `PARAM length = 4.5` on `motif_interval_contraction`, **When** validated, **Then** an error
   `mgl.sem.param_integer` with a hint "use 4 or 5" is reported.
2. **Given** `PARAM rest = 0.25` on a contour engine (a real-valued parameter), **When** validated, **Then** it is
   accepted as before.
3. **Given** the MCP generator run tool with `length` 4.5, **When** called, **Then** it fails with a parameter error
   and no notes.

---

### User Story 5 - Contour leads that move more by step (Priority: P3)

A plan author uses a contour engine as a lead and adds `PARAM span = 7`. The contour is drawn over one octave of scale
degrees in the middle of the register instead of the whole register, so consecutive notes move mostly by step.

**Independent Test**: Run `contour_arch` and `contour_wave` on the catalogue fixture with a wide register with and
without `span = 7`; compare stepwise ratio.

**Acceptance Scenarios**:

1. **Given** a contour engine over a 36..96 register, **When** run with `span = 7` (arch) or `span = 4` (wave), **Then** its stepwise ratio is at
   least 0.5 and higher than with the default.
2. **Given** `span` unset, **When** run, **Then** the output is identical to before.

### Edge Cases

- No chord at a strong-beat position (plan without harmony): the note is left unchanged.
- A chord with chromatic tones (bVI, bVII): the snap may choose a chromatic chord tone; it is still a chord tone.
- Several chord tones within a fourth: the Clarifications rule decides (deterministic).
- Locked notes (generated material is never locked; snap only touches freshly generated notes).
- `density_mode = 1` with polyphonic engine output: notes sharing an onset are extended together to the next distinct
  kept onset.
- `DENSITY 0` keeps no notes: no strong-beat warning (the author asked for silence); `DENSITY >= 1`: mode has no effect.
- 3/4 `phrase_bars = 3` over 1 or 2 bars: a single phrase; still compiles.
- `span` larger than the scale pitches in the register: the whole register is used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every motif-family engine (the `motif_*` engines of the classic and transform families) and every
  phrase-family engine (`call_response`, `antecedent_consequent`, `question_answer` and the `phrase_*` engines) MUST
  accept an integer parameter `chord_snap` in 0..1, default 0.
- **FR-002**: With `chord_snap = 1`, each generated note that starts exactly on a strong beat and is not a tone of the
  chord sounding there MUST move to a pitch within a fourth, inside the track register, whose pitch class belongs to
  that chord, chosen by the rule in Clarifications (repeated interval pattern first, then nearest). Other notes,
  durations, onsets and velocities MUST NOT change. Exception (statement snap, lead follow-up): the classic motif_*
  engines move each motif statement as a whole by an extra diatonic shift (at most three scale steps), and the phrase_*
  engines move every statement of one material by the same per-note changes plus the note snap for the free notes, so
  repeated cells keep their intervals; there off-beat notes of a statement may move with it, onsets, durations and
  velocities stay unchanged, and the strong-beat chord-tone share is at least 0.85 rather than complete.
- **FR-003**: With `chord_snap = 0` or absent, every engine's output MUST be byte-identical to the output before this
  feature (all catalogue fixture fingerprints and all existing fixture hashes unchanged).
- **FR-004**: `search_cadence_target` MUST succeed in 3/4 with `phrase_bars = 3` on spans whose last phrase would be a
  single cadence bar following a half cadence, by joining that bar to the previous phrase; outputs of every case that
  succeeded before MUST stay identical.
- **FR-005**: The track parameter `density_mode` (integer 0..1, default 0) MUST be accepted on any track or IN block
  with an engine; 1 MUST lengthen each kept note over the time of the dropped notes up to the next kept onset or the
  section end, with the same kept-note selection as mode 0.
- **FR-006**: Compilation MUST emit a diagnostic (severity note) `mgl.compile.density_strong_beats` for each pitched (non-percussion) cell
  whose engine output had at least one note on a strong beat and whose thinned output has none (DENSITY above 0).
- **FR-007**: Validation MUST warn `mgl.sem.density_mode_unused` when `density_mode = 1` is given on a track and neither
  the track nor any of its IN blocks sets DENSITY below 1.
- **FR-008**: Engine parameters MUST declare whether they take whole numbers; every parameter the engines truncate to
  an integer MUST be declared integer (except the contour engines' legacy `density`, see Clarifications), and the catalogue integration check MUST refuse integer parameters with
  non-integral bounds or default.
- **FR-009**: Plan validation (track PARAM and IN-block PARAM) MUST refuse a fractional value for an integer parameter
  with `mgl.sem.param_integer`, a message naming the parameter and value and a hint naming the nearest whole values.
- **FR-010**: The MCP generator run path MUST refuse a fractional value for an integer parameter with a parameter
  error and produce no notes.
- **FR-011**: The six `contour_*` engines MUST accept an integer parameter `span` in 0..14 (0 = whole register,
  default); with `span = N >= 2` the contour MUST be drawn over N + 1 consecutive scale pitches centred in the register
  (clamped to the register); the strong-beat chord-tone snap of these engines is unchanged.
- **FR-012**: The generated catalogue document (docs/catalog/strategies.md) MUST list the new parameters, and the MGL
  reference MUST describe `chord_snap`, `density_mode` and `span` (docs/lab/ stays research-owned).
- **FR-013**: Each fix (3/4 cadence, fractional refusal, density mode, strong-beat warning, snap, span) MUST have a
  regression test.

### Non-functional Requirements

- **NFR-001**: All changes in generation stay in the Qt-free, network-free core; the Qt-free core build and its tests
  pass.
- **NFR-002**: The snap and the sustain mode are linear in the number of notes and add no measurable compile time on the
  lab songs.
- **NFR-003**: Deterministic: same plan, seed and parameters give the same notes.

### Non-goals

- Changing any engine default, choosing the half-cadence pitch from the chord (research P2 part 1, left for later), a
  thinning mode that prefers strong-beat notes, a new MGL keyword, or any change to THEME tagging (MG-615) or plan lint
  (MG-619).
- Any listening claim: the measures are symbolic guards, not quality judgements.

### Error states

- `mgl.sem.param_integer` (error) for fractional integer values; `mgl.sem.param_range` unchanged for out-of-range.
- `mgl.compile.density_strong_beats` (note) and `mgl.sem.density_mode_unused` (warning).
- `registry.param_integer` from the MCP run path when an integer parameter is fractional.

### Data ownership

- The plan (MGL) owns the parameter values; the engines own the generated notes; nothing is persisted beyond the
  existing compiled project. No new files, no network, no provider calls.

### Key Entities

- **Parameter declaration**: name, bounds, default, description and whether it takes whole numbers.
- **Strong beat**: the first beat of a bar, plus beat 3 in 4/4 and beat 4 in 6/x.
- **Density mode**: gaps (0) or sustain (1) for a thinned track cell.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With `chord_snap = 1`, each of the five chord-blind lead engines reaches a mean strong-beat chord-tone
  share of at least 0.85 over the four lab songs (seeds 1-3) and a mean motif recurrence of at least 0.7, at the
  acceptance parameters of Clarifications (defaults; `motif_sequence_up` `length = 3`; `phrase_sentence`
  `unit_bars = 4`); the default-parameter rows of those two engines are reported, not hidden. Lead follow-up: the
  target is all five at defaults; motif_sequence_up meets it with the statement snap, phrase_sentence does not (see
  research.md D8 for the measured values and the reason).
- **SC-002**: 0 catalogue fixture fingerprints and 0 existing fixture hashes change with the new options off.
- **SC-003**: The lab folk song compiles with `search_cadence_target` and `phrase_bars = 3` for seeds 1-3 (0 failures,
  against 27 of 27 before).
- **SC-004**: 100% of fractional values for integer parameters in the lab probe set are refused with a message.
- **SC-005**: Contour leads in a wide register move by step in at least half of their moves with `span = 7`
  (`contour_arch`) or `span = 4` (`contour_wave`, whose contour turns twice per phrase), against under 0.05 by default.

## Assumptions

- The lab songs are the four `docs/lab/songs/*_E.mgl` plans with only the lead engine, parameters, DENSITY and
  REGISTER changed, as in the research sweep; strong-beat chord tones are measured with docs/lab/songs/fit.py.
- MG-620 (predecessor) may not be recorded yet; this feature touches disjoint files apart from MGL parameter
  validation (shared with MG-615/MG-619, kept to parameter plumbing) - recorded as a divergence note for the lead.
- Research sources S1190-S1199 are available if a new citation is needed; the snap follows the existing contour
  engines' own documented strong-beat snap and the cited metrical hierarchy, so no new source is required by default.
