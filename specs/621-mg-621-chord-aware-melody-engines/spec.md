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

**Amendment 2026-12-03 (owner-directed)**: after research.md D8, the owner wrote "i think we should redesign as
required to make it work". The phrase_sentence redesign under `chord_snap = 1` (User Story 6, FR-014..FR-018, SC-006)
adopts the research proposal docs/lab/mg621-sentence/README.md (variant C-sec with hybrid shifts) and its acceptance
numbers. Work happens on the slot branch `feat/mg-621-sentence-redesign`.

**Amendment 2026-12-03, second (owner-directed): snap on for authored leads**: the lead asked the owner "Turn
chord_snap on for AI- and template-written leads, keeping the engine default off?" and the owner answered "Yes, do
item 1". The research recommendation behind it: no global default flip (the gains are metrics only and were never
heard; there is no per-genre band; the byte-identical default guarantee stays), instead set the parameter where a lead
line is authored by AI or a template. User Story 7, FR-019..FR-024 and SC-007 add this. Work happens on the slot branch
`feat/mg-621-snap-for-authored-leads`, based on the sentence redesign branch.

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

### Session 2026-12-03 (owner amendment, second: snap on for authored leads)

Resolved autonomously with documented, reversible defaults (owner rule: work autonomously).

- Q: In the AI song flow, is the parameter written into the stored proposal or into the plan the song is generated
  from? → A: Into the generation plan (the reviewed plan turned back into MGL before roles generate). The stored
  proposal keeps the model's text verbatim (provenance, refusal and repair records stay exactly what the model wrote);
  the generated song's plan shows the added `PARAM chord_snap = 1` line.
- Q: Which tracks count as a lead? → A: Tracks whose ROLE is `lead` or `melody` (case-insensitive), the same test the
  plan kit uses; a track without ROLE is not treated as a lead. MGL validation knows no `melody` role today, so in
  practice the rule applies to `ROLE LEAD`; `melody` is accepted only so the test matches the plan kit's.
- Q: How does the one-step AI plan (JSON plan to compose request) carry the setting? → A: The compose request gets
  per-role engine parameter values; the plan conversion asks for `chord_snap = 1` on the lead role and the composer
  applies a value only when the role's engine declares that parameter. Every caller of the conversion (CLI
  `generate --prompt`, the Simple shell, the main window's AI compose, the comparative benchmark's round-1 arm) follows
  the product path. A compose request built without an AI plan stays unchanged.
- Q: When an IN block switches the lead to a different engine, where is the value written? → A: At track level when
  the track engine and every IN-block engine declare the parameter; otherwise in each IN block whose engine (its own
  or the inherited track engine) declares it. Explicit values at either level are kept; a track-level value stops any
  addition, while an explicit IN-block value only keeps that block's value (the track value still covers the other
  sections, and a block value wins over the track value; convergence T053).
- Q: Is the person told about the addition? → A: The shared function returns one line per addition (track, section or
  "all sections"); the generated plan text shows the parameter. No new screen or prompt text.

### Session 2026-12-03 (owner amendment: sentence redesign)

Resolved autonomously with documented defaults (owner rule: work autonomously).

- Q: What is the "section" inside which the first sentence fixes the basic idea? → A: One engine call, which the MGL
  compiler makes per track and section; a direct caller of the realiser without a shared theme gets the reuse inside
  that one plan (a compound period's two sentences still share it).
- Q: Does the first sentence's own basic idea also take a shift? → A: Yes, every statement (including the first) is
  placed by the FR-016 rule; for the fitted first statement this is normally a zero shift.
- Q: How are the guard values measured? → A: Recurrence and chord tones with the MG-621 measuring script
  (.autonomy/evidence/MG-621/measure_snap.py) on the four lab songs, seeds 1-3; consecutive bar copies, per-song and
  per-run minima and the relative guard with a companion guard script under the same evidence folder that applies the
  research definition (a bar copies the bar before when its pitches, onsets within the bar and durations are equal).
- Q: The core check required snapped output to keep every note's timing; does that still hold for phrase_sentence? →
  A: No. Later sentences reuse the first sentence's rhythm and the third fragment replaces the approach line, so the
  redesigned engines keep only the register and phrase layout; the timing check stays for every other engine.
- Q: Which phrase_* structures take the redesign? → A: Those built from the sentence (plans with a continuation unit):
  `phrase_sentence` and `phrase_compound_period`. The other six keep the D8 behaviour.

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

---

### User Story 6 - A sentence lead that agrees with the chords and still recurs (Priority: P1, owner amendment 2026-12-03)

A plan author uses `phrase_sentence` (or `phrase_compound_period`, built from the same sentence) as a lead with
`PARAM chord_snap = 1`. Inside each section the first sentence fixes the basic idea, fitted to its chords; every later
sentence of that section states the same idea again, and each continuation is built from fragments of it. Each
statement is moved as a whole (an exact or a scale-step shift) to put its strong beats on chord tones, so the lead fits
the harmony and its idea keeps recurring, without looping one bar.

**Why this priority**: The owner directed the redesign ("i think we should redesign as required to make it work")
after phrase_sentence missed the recurrence target with the statement snap (research.md D8). Research proposal:
docs/lab/mg621-sentence/README.md (variant C-sec, hybrid shifts).

**Independent Test**: Compile the four lab songs with `phrase_sentence`, `chord_snap = 1`, defaults and seeds 1-3;
measure strong-beat chord tones, motif recurrence and consecutive bar copies; repeat with `unit_bars = 4` and with
`chord_snap = 0`.

**Acceptance Scenarios**:

1. **Given** the lab songs with `phrase_sentence` and `chord_snap = 1` at defaults, **When** compiled with seeds 1-3,
   **Then** the mean strong-beat chord-tone share is at least 0.85 and every song's mean (over seeds) is at least 0.82;
   the mean motif recurrence is at least 0.75, every run is at least 0.70, and the mean is at least the snap-off mean
   minus 0.02; no bar is copied by its next two bars.
2. **Given** the same with `unit_bars = 4`, **When** compiled, **Then** chord tones are at least 0.85 and recurrence at
   least 0.7 (means).
3. **Given** a section of two or more sentences, **When** generated with `chord_snap = 1`, **Then** each later
   sentence's basic idea and repetition restate the first sentence's basic idea, and the continuation fragments restate
   its opening, each with the same semitone pattern (exact shift) or the same scale-step pattern (scale-step shift);
   two consecutive fragments never have the same pitches.
4. **Given** `chord_snap = 0`, **When** any plan is compiled, **Then** the output is byte-identical to before.

### User Story 7 - AI- and template-written leads agree with the chords (Priority: P1, owner amendment 2026-12-03, second)

A person asks the studio for a song. Whoever writes the lead line for them (Claude or Qwen planning in MGL, the
built-in planner when the studio falls back offline, or the older one-step AI plan and its algorithmic fallback)
picks a motif or phrase engine for the lead. The studio turns the chord snap on for that lead, so the person's AI song
gets a lead that agrees with the harmony, while a plan the person wrote by hand plays exactly as before.

**Why this priority**: The owner chose this over a global default change ("Yes, do item 1"); the measured chord fit of
those engines only improves when the parameter is set, and models and templates never set it today.

**Independent Test**: Give the authored-plan paths a plan whose LEAD uses a chord-aware engine and check the plan or
request they produce; compile a hand-written plan without the parameter and compare its text and notes with before.

**Acceptance Scenarios**:

1. **Given** an AI-proposed plan whose LEAD (or MELODY) track uses a motif or phrase engine without `chord_snap`,
   **When** the studio prepares the plan it generates from, **Then** that track carries `PARAM chord_snap = 1`.
2. **Given** the same plan with `PARAM chord_snap = 0` on the lead, **When** prepared, **Then** the value stays 0.
3. **Given** a lead using an engine without the parameter (for example `search_cadence_target` or a contour engine),
   or a non-lead track using a motif engine, **When** prepared, **Then** no parameter is added.
4. **Given** a one-step AI plan (model or algorithmic fallback) whose lead engine is a motif or phrase engine, **When**
   the song is composed, **Then** the lead runs with the snap on and the other tracks keep their onsets, durations and
   pitch classes (the composer's clash resolution may move a note of a lower-priority track by an octave where it meets
   the changed lead).
5. **Given** a hand-written MGL plan without `chord_snap`, **When** formatted, validated or compiled, **Then** its text
   and notes are byte-identical to before.

### Edge Cases

- No chord at a strong-beat position (plan without harmony): the note is left unchanged.
- A chord with chromatic tones (bVI, bVII): the snap may choose a chromatic chord tone; it is still a chord tone.
- Several chord tones within a fourth: the Clarifications rule decides (deterministic).
- A section shorter than one sentence: the first (truncated) sentence still fixes the basic idea; statements are cut
  at the section end and only notes inside the section count when a shift is chosen.
- `unit_bars = 1`: the cadential unit has no body, so there is no third fragment; `unit_bars` 3 or 4: the third
  fragment fills half a unit and the rest of the cadential body keeps the stepwise approach line.
- No shift keeps a statement inside the register and different from the previous fragment: the statement keeps its
  unshifted pitches.
- Locked notes (generated material is never locked; snap only touches freshly generated notes).
- `density_mode = 1` with polyphonic engine output: notes sharing an onset are extended together to the next distinct
  kept onset.
- `DENSITY 0` keeps no notes: no strong-beat warning (the author asked for silence); `DENSITY >= 1`: mode has no effect.
- 3/4 `phrase_bars = 3` over 1 or 2 bars: a single phrase; still compiles.
- `span` larger than the scale pitches in the register: the whole register is used.
- (US7) A lead whose track engine is chord-aware but one IN block switches to an engine without the parameter: the
  parameter is written in the IN blocks that keep a chord-aware engine (a track-level value would be invalid for the
  other engine); sections without an IN block then play unsnapped (documented limit).
- (US7) A lead whose track engine lacks the parameter but an IN block switches to a chord-aware engine: the parameter
  is written in that IN block only.
- (US7) A lead with a THEME and no engine (the built-in planner's hook lead): nothing is added.
- (US7) A lead whose engines all take the parameter and one IN block sets `chord_snap` explicitly: the track gets
  `chord_snap = 1` for its other sections and the block keeps its own value (a block value wins over the track value).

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
  velocities stay unchanged, and the strong-beat chord-tone share is at least 0.85 rather than complete. Amendment 2026-12-03: `phrase_sentence` and
  `phrase_compound_period` follow FR-014..FR-017 instead, which also changes onsets and durations of later sentences
  (they restate the first sentence's basic idea).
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

- **FR-014** (owner amendment 2026-12-03): With `chord_snap = 1`, `phrase_sentence` and `phrase_compound_period` MUST
  fix the basic idea once per engine call (one track section): the first sentence's basic idea after the per-material
  fit of FR-002; every basic-idea and repetition statement of that call MUST restate it.
- **FR-015**: Under the same condition, the continuation MUST consist of fragments of that basic idea (its first half):
  two in the continuation unit and a third in place of the cadential approach line (the approach line keeps any rest
  of the cadential body longer than half a unit); the cadence note rule is unchanged.
- **FR-016**: Each statement MUST take one whole-statement shift: an exact transposition of -12..12 semitones that keeps
  every note in the scale (0 always allowed) or a scale-step shift of -3..3 that keeps each note's chromatic offset,
  every note inside the register; the shift with the most strong-beat chord tones (notes inside the section only) wins,
  exact over scale-step on equal counts, then the smaller shift, then downwards.
- **FR-017**: A fragment MUST NOT take the same pitches as the fragment before it (the next best shift is used).
  "Before it" means the previous fragment of the same sentence (the second continuation fragment against the first,
  the cadential fragment against the second); the first fragment of a sentence has no predecessor. "The same pitches"
  means the same pitch sequence note for note after the fragment is cut at its end, so fragments with different note
  counts never count as the same. When every allowed shift would repeat the predecessor, the fragment keeps its
  unshifted pitches (as built; a literal repeat is then possible).
- **FR-018**: The other phrase_* structures and every other engine keep their MG-621 D8 behaviour; with `chord_snap = 0`
  every output is byte-identical (FR-003). Random draws stay aligned: every sentence still draws its three materials.

- **FR-019** (owner amendment 2026-12-03, second): A lead track (ROLE `lead` or `melody`) in a plan authored by AI or
  a template MUST carry `chord_snap = 1` for each engine it uses that declares the `chord_snap` parameter, unless the
  plan already gives a `chord_snap` value for that track or section.
- **FR-020**: The rule MUST be applied by one shared, deterministic core function over a plan, which reports what it
  added; applying it twice MUST add nothing the second time.
- **FR-021**: The paths that MUST apply it: the plan the AI song flow generates from (model plans and the announced
  offline plan alike), the built-in lead-composer planner, and the one-step AI plan turned into a compose request (model
  plan and algorithmic fallback), where the lead runs with `chord_snap = 1` when its engine declares it.
- **FR-022**: An explicit `chord_snap` value (0 or 1) written by a person or a model MUST never be changed.
- **FR-023**: The engine default MUST stay 0. Plans and requests that do not pass through an FR-021 path (hand-written
  MGL, MCP tools, the CLI `compile`, the catalogue, genre songs composed without an AI plan) MUST stay byte-identical.
- **FR-024**: Tracks that are not leads and engines without the parameter MUST NOT receive it; the result MUST still
  validate as MGL.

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
- Reusing the basic idea across sections of the same type (research variant C): a later follow-up behind its own
  opt-in parameter, not part of the amendment.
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
- **Strong beat**: the first beat of a bar, plus beat 3 in 4/4 and beat 4 in 6/x, counted only for notes that start
  exactly on that beat. The snap (FR-002, FR-016) and the DENSITY note (FR-006) use this one definition. The acceptance
  measurement (`docs/lab/songs/fit.py`, SC-001, SC-006) counts beat 1 and beat 3 in 4/4 but not beat 4 in 6/x; the four
  lab songs are in 3/4 and 4/4, where both definitions select the same beats.
- **Density mode**: gaps (0) or sustain (1) for a thinned track cell.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With `chord_snap = 1`, each of the five chord-blind lead engines reaches a mean strong-beat chord-tone
  share of at least 0.85 over the four lab songs (seeds 1-3) and a mean motif recurrence of at least 0.7, at the
  acceptance parameters of Clarifications (defaults; `motif_sequence_up` `length = 3`; `phrase_sentence`
  `unit_bars = 4`); the default-parameter rows of those two engines are reported, not hidden. Lead follow-up: the
  target is all five at defaults; motif_sequence_up meets it with the statement snap, phrase_sentence did not with
  the D8 statement snap (research.md D8); the owner-directed redesign (US6, FR-014..FR-018, SC-006) replaces its
  target and meets it (0.941 / 0.868 at defaults, research.md D9).
- **SC-006** (owner amendment 2026-12-03, research proposal docs/lab/mg621-sentence/README.md): `phrase_sentence` with
  `chord_snap = 1` at defaults on the four lab songs (seeds 1-3): strong-beat chord tones mean >= 0.85 and every song
  >= 0.82; motif recurrence mean >= 0.75 and every run >= 0.70; snap-on recurrence mean >= snap-off mean - 0.02; at
  most 1 consecutive bar copy in every run; with `unit_bars = 4` >= 0.85 / >= 0.7; snap off byte-identical (snap-off
  rows 0.499 / 0.702 and catalogue fixtures unchanged); the four other chord-blind engines keep their measured values.
- **SC-007** (owner amendment 2026-12-03, second): 100% of chord-aware lead engines in authored plans and one-step AI
  requests on the tested paths get the snap; 0 explicit values changed; 0 non-lead tracks or non-chord-aware engines
  changed; 0 changes in hand-written plan text, catalogue fixture fingerprints or existing fixture hashes outside the
  changed AI paths.
- **SC-002**: 0 catalogue fixture fingerprints and 0 existing fixture hashes change with the new options off.
- **SC-003**: The lab folk song compiles with `search_cadence_target` and `phrase_bars = 3` for seeds 1-3 (0 failures,
  against 27 of 27 before).
- **SC-004**: 100% of fractional values for integer parameters in the lab probe set are refused with a message.
- **SC-005**: Contour leads in a wide register move by step in at least half of their moves with `span = 7`
  (`contour_arch`) or `span = 4` (`contour_wave`, whose contour turns twice per phrase), against under 0.05 by default.

## Assumptions

- (US7) "Template" means a path in the product that writes a lead engine for the person without them typing it: the
  built-in planner and the one-step AI plan's algorithmic planner. The start screen's prompt templates (MG-449) only
  fill brief text and the arrangement templates (MG-442) write no engines, so they need no change. The songwriter
  guide and model reference are not changed: the studio adds the parameter itself, so models need not write it and the
  MG-628 prompt hashes stay pinned. Specialist roles that swap a lead engine through a transaction are out of scope
  (the transaction operation carries no parameters); recorded as a follow-up.
- (US7) MG-641 (journey oracles) is not on this branch's base; if its oracles exercise the changed paths they are
  regenerated by the lead after merging.

- The lab songs are the four `docs/lab/songs/*_E.mgl` plans with only the lead engine, parameters, DENSITY and
  REGISTER changed, as in the research sweep; strong-beat chord tones are measured with docs/lab/songs/fit.py.
- MG-620 (predecessor) may not be recorded yet; this feature touches disjoint files apart from MGL parameter
  validation (shared with MG-615/MG-619, kept to parameter plumbing) - recorded as a divergence note for the lead.
- Research sources S1190-S1199 are available if a new citation is needed; the snap follows the existing contour
  engines' own documented strong-beat snap and the cited metrical hierarchy, so no new source is required by default.
