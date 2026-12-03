# Feature Specification: MG-623 Song-level metrics

**Feature Branch**: `feat/mg-623-song-metrics` (spec directory `623-mg-623-song-level-metrics`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-623 Song-level metrics: Add chorus hook recurrence and distinctiveness, style- and section-aware melody-chord fit, section contrast with real confidence on long pieces and an energy curve against the plan's ENERGY values (research EP-4). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Each metric has fixtures with known answers and matches docs/lab/songs/fit.py within 0.02 on the lab songs; section contrast confidence is above 0 on a 160-bar song; metrics are in the catalogue with sources, each labelled a descriptor or guard, not a quality score. Preserve existing functionality and approved Round 4 decisions."

## Background

The research lead (docs/lab/engineering-plan.md EP-4, docs/lab/ai-songwriting-agenda.md F6, docs/lab/songs/TRIAL.md)
found that the product's metrics are weakest at song level, where an AI songwriter needs them most:

- **No hook measure.** Nothing says whether the chorus melody returns in every chorus or whether it differs from the
  verse. The hook literature registered for Round 5 (S1114 Hooked, S1115 Van Balen et al., S1116 Margulis) supports
  recurrence and distinctiveness as measurable descriptors, not as quality.
- **Melody-chord fit only exists as a lab prototype.** `docs/lab/songs/fit.py` measures, per pitched track, chord-tone
  share of note time, chord tones on strong beats (beats 1 and 3 in 4/4, beat 1 otherwise), in-scale share of note time
  and the range. The product's `harmony.chord_tone_ratio` pools every track on every beat and cannot tell the melody's
  fit or which section is weak. Verses depart from the harmony more than choruses in rock (S1120, S1121), so the fit
  must be readable per section and must accept planned tensions in jazz-like styles.
- **Section contrast has confidence 0 on a 160-bar piece.** The probe (`generate --prompt "lofi hip hop" --seed 1`,
  160 bars) analysed from its MIDI file has no declared sections, so `arrangement.section_contrast` is unknown with
  confidence 0 even though 160 bars give plenty of material.
- **The energy curve is never compared with the plan.** MGL sections carry ENERGY values; the baseline
  `longform.energy_arc_fit` correlates them with note density only.

Predecessor note (divergence): the plan names MG-622 as the conservative predecessor (merged). This branch builds on
MG-617 (whole-song melody line, `melodySource`/`melodyNotes`), which is not yet recorded; the scopes are disjoint
(MG-617 changes which notes form the melody line, MG-623 adds a new metric family that reads that line).

## Clarifications

### Session 2026-12-03

Autonomous run (lead rule): documented reversible defaults, not owner approvals. No owner blocker identified (no
spend, no provider, no release, no rights question).

- Q: How is the match with `fit.py` demonstrated on every build rather than once by hand? → A: A CTest oracle compiles the eight lab MGL files read-only with the Release CLI (seed 1) into the build tree, runs `fit.py` (read-only, `python -I`) and `midigenesis analyze` on each project, and asserts every per-track value within 0.02 and identical ranges; for songs with one melody track it also asserts the song-level fit metrics within 0.02 of that track's `fit.py` values; multi-track song-level deltas against `fit.py`'s note-weighted mean (the TRIAL.md aggregation) are logged, not asserted, because `fit.py` does not report a pooled value.
- Q: Is "guard" a new metric kind or only a label in the text? → A: A new registry kind `guard` beside `descriptor` and `conformance`; the MCP kind filter accepts it, the agent-findings caveat explains it, and generated tool-catalogue/interop fixtures that list the kind enum are regenerated from output.
- Q: What does hook recurrence report when a song has only one chorus? → A: Unknown ("fewer than two chorus sections"); hook distinctiveness still works with one chorus.
- Q: Does the `analyze` CLI output change shape? → A: Additive only: new keys `songMetrics` (the eight values with confidence, unknown flag, explanation) and `melodyChordFit` (per pitched track); all existing keys and values unchanged.
- Q: Do the new metrics change composite scores, default evolution objectives or gates? → A: No; they are registered metrics usable by id wherever tools accept any registered metric, but no weight profile, default objective or gate rule references them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The melody's fit with the chords is measured as the lab measures it (Priority: P1)

An AI songwriter (in-app Claude/Qwen role, Claude Code over MCP or CLI) compiles an MGL plan and reads how well the
melody sits on the chords: share of melody note time on chord tones, chord tones on strong beats, share inside the
key's scale, and the weakest section. The numbers agree with the research lab's `fit.py` on the lab songs so the lab's
findings (AI-written themes reach ~1.0 on strong beats, engine leads 0.44-0.77) carry over to the product.

**Why this priority**: The fit is the guard the research found most actionable (TRIAL.md, params/REPORT.md) and the
acceptance names an external reference for it.

**Independent Test**: Compile the eight lab songs (`docs/lab/songs/*.mgl`, seed 1), run `fit.py` on each project and
the product's per-track fit on the same project; every per-track value differs by at most 0.02 and the song-level
melody metric equals the pooled melody tracks.

**Acceptance Scenarios**:

1. **Given** a fixture melody whose notes are all chord tones, **When** metrics are computed, **Then** chord-tone time and strong-beat chord tones are 1.0.
2. **Given** a 4/4 fixture with known strong-beat hits (e.g. 3 of 4 strong-beat notes are chord tones), **When** computed, **Then** the strong-beat value is 0.75; in 3/4 only beat 1 counts.
3. **Given** a song whose verse melody misses the chords and whose chorus fits, **When** computed, **Then** the weakest-section metric names the verse section and reports its value.
4. **Given** a composition declaring planned tensions (metadata `analysis.tensions`, e.g. ninths), **When** computed, **Then** those tensions count as chord tones for the fit metrics (style-aware); without the declaration the result equals `fit.py`.
5. **Given** no chord map, or no melody notes, **When** computed, **Then** the fit metrics are unknown with the reason, never 0.

---

### User Story 2 - Section contrast is reported with real confidence on long pieces (Priority: P1)

A person or agent analyses a long piece, including an imported or exported MIDI file without declared sections, and
gets a section contrast with a confidence that reflects how much material was measured.

**Why this priority**: The research's F6 finding; song-level metrics must not go dark on full-length songs.

**Independent Test**: Analyse the 160-bar probe MIDI (no sections) and a 160-bar fixture; song section contrast has
confidence above 0 (1.0 on 160 bars) and says it used fixed 8-bar blocks.

**Acceptance Scenarios**:

1. **Given** a composition with declared sections, **When** computed, **Then** contrast is measured between consecutive declared sections and the explanation says "declared sections".
2. **Given** a composition without sections (or a single section) of at least 16 bars, **When** computed, **Then** contrast is measured between consecutive 8-bar blocks and the explanation says so.
3. **Given** a 160-bar piece, **When** computed, **Then** confidence is above 0.
4. **Given** two sections with known densities, mean pitches and active-track counts, **When** computed, **Then** the value equals the hand-computed formula.
5. **Given** fewer than two measurable segments, **When** computed, **Then** the metric is unknown with the reason.

---

### User Story 3 - The chorus hook is measured: does it recur, and does it stand out? (Priority: P2)

An AI songwriter checks that the chorus hook returns in every chorus and differs from the verse melody.

**Why this priority**: Hooks are central to song briefs ("catchy chorus") but these are descriptors, not quality
judgements; they inform revision rather than gate it.

**Independent Test**: Fixtures with two identical choruses (recurrence 1.0), with a transposed repeat (1.0,
transposition-invariant), with a different second chorus (known lower value), and with a verse equal to the hook
(distinctiveness 0).

**Acceptance Scenarios**:

1. **Given** two choruses with the same melody, **When** computed, **Then** hook recurrence is 1.0.
2. **Given** a chorus repeated a fourth higher, **When** computed, **Then** recurrence is still 1.0.
3. **Given** a verse whose melody contains the hook, **When** computed, **Then** distinctiveness is 0; with a verse sharing no interval positions it is 1.0.
4. **Given** no section of type chorus, or only one chorus for recurrence, **When** computed, **Then** the metric is unknown with the reason.

---

### User Story 4 - The measured energy curve is compared with the plan's ENERGY values (Priority: P2)

An AI songwriter wrote ENERGY values per section; the energy curve metric says how closely the measured energy
(density, loudness and active parts) follows them and which section departs most.

**Why this priority**: Plans state energy; nothing compared the outcome with it beyond note density.

**Independent Test**: A fixture whose measured energy rises exactly as planned reads 1.0; an inverted one reads a
known low value; a flat plan reads unknown.

**Acceptance Scenarios**:

1. **Given** sections whose measured energy is a monotone image of the plan with equal spacing, **When** computed, **Then** the fit is 1.0.
2. **Given** a plan with all ENERGY values equal, **When** computed, **Then** the metric is unknown ("planned energy is flat").
3. **Given** fewer than three sections, **When** computed, **Then** unknown.
4. **Given** a known departure, **When** computed, **Then** the explanation names the section with the largest gap.

---

### User Story 5 - Every new metric is catalogued, sourced and labelled (Priority: P1)

A reviewer or agent reads the metric catalogue (docs, `metrics.catalog` MCP tool) and sees each new metric with its
formula, sources, fixtures and a label: descriptor or guard, with the statement that it is not a quality score.

**Independent Test**: The generated catalogue lists the eight new metrics, each with a non-empty source naming
register IDs, kind `descriptor` or `guard`, and fixtures; the catalogue check passes.

**Acceptance Scenarios**:

1. **Given** the registry, **When** exported, **Then** every `song.*` metric has kind `descriptor` or `guard` and source text naming S1114/S1115/S1116/S1120/S1121 as applicable.
2. **Given** the MCP catalogue tool filtered by kind `guard`, **When** called, **Then** it returns exactly the guard metrics.

### Edge Cases

- Melody notes outside any chord span: count in the denominator of chord-tone time but never as chord tones (as `fit.py`).
- Overlapping chord events: the last chord (by start) containing the onset is used (as `fit.py`).
- Meter changes and other meters: strong beats are judged in each note's own bar meter: the bar start always, plus the half bar (two quarter notes after the bar start) when the numerator is 4 (fit.py's rule); every other meter (3/4, 6/8, 5/4, 12/8 ...) counts the bar start only. For single-meter songs this equals `fit.py`.
- MIDI files without sections: fit metrics (except the per-section minimum) and section contrast work; hook metrics, the per-section fit minimum and energy curve fit are unknown with the reason.
- A melody track with notes but no strong-beat notes: the strong-beat value is unknown for that track; pooled values use counted notes only.
- Very long pieces (> 256 bars): the song metrics are linear in notes and segments; no pairwise bar matrix is used.
- Sections that overlap or leave gaps: segments follow declared sections in start order; empty segments are skipped.
- Drums/percussion tracks never count as melody or pitched material.
- A song with exactly one chorus: hook recurrence unknown, hook distinctiveness measured.
- Compositions with a THEME but no Lead track: the MG-617 melody source rules decide the melody tracks and the explanation names them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST add a `song` metric family of eight metrics appended after all existing families: `song.hook_recurrence`, `song.hook_distinctiveness`, `song.melody_chord_tone_time`, `song.melody_strong_beat_chord_tones`, `song.melody_in_scale_time`, `song.melody_fit_section_min`, `song.section_contrast`, `song.energy_curve_fit`.
- **FR-002**: Melody-chord fit MUST be computed over the notes of the melody tracks chosen by the MG-617 melody source, using `fit.py`'s rules: chord at the note's onset (last chord by start containing it), chord-tone time = duration on chord tones / total duration, strong beats = bar start, plus half bar in 4/4, in-scale time = duration in the key scale / total duration.
- **FR-003**: The system MUST provide a per-track melody-chord fit report for every pitched non-drum track (name, role, notes, chord-tone time, strong-beat chord tones or none, in-scale time, range) equal to `fit.py` output fields, available in core and in the `analyze` CLI output.
- **FR-004**: Fit MUST be style-aware: planned tensions declared in composition metadata `analysis.tensions` (the MG-260 setting) count as chord tones; without them results equal `fit.py`. Fit MUST be section-aware: `song.melody_fit_section_min` reports the lowest strong-beat chord-tone share over sections with at least four strong-beat melody notes and names that section.
- **FR-005**: `song.section_contrast` MUST use declared sections when at least two exist, otherwise consecutive 8-bar blocks; per segment it measures note density per bar, mean pitched pitch and active track count, and reports the mean normalized difference between consecutive segments. Confidence MUST derive from measured bars and segment pairs, so a 160-bar piece has confidence 1.0.
- **FR-006**: Hook metrics MUST find chorus sections by section type `chorus`; the hook is the interval sequence of the first eight melody-line notes of the first chorus; recurrence is the mean, over later choruses, of the best transposition-invariant positional match of the hook in that chorus; distinctiveness is 1 minus the best match anywhere in non-chorus melody.
- **FR-007**: `song.energy_curve_fit` MUST compare the planned section ENERGY values with the measured section energy (mean of note density relative to the densest section, mean velocity / 127 and share of tracks playing) after min-max normalizing both curves: fit = 1 - mean absolute difference; the explanation names the section with the largest gap.
- **FR-008**: Every new metric MUST be unknown (never 0) when its inputs are insufficient, with the reason in the explanation.
- **FR-009**: Each metric MUST be registered with formula, units, direction, advisory range, scope, confidence rule, unknown conditions, overlap, fixtures and a source naming the research register IDs; kind MUST be `descriptor` (hook recurrence, hook distinctiveness, section contrast) or the new kind `guard` (the four fit metrics and energy curve fit). The catalogue MUST state that a guard flags a likely problem and is not a quality score.
- **FR-010**: The generated catalogue documents (docs/metrics) and any generated interop/tool-catalogue fixtures that list metric kinds MUST be regenerated from actual output.
- **FR-011**: The 39 frozen baseline metrics, all existing family values, composite weight profiles and gate results MUST be unchanged.
- **FR-012**: The `analyze` CLI MUST add the song metrics (`songMetrics`) and the per-track fit report (`melodyChordFit`) as additive JSON blocks; existing keys are unchanged.
- **FR-013**: The MCP metric catalogue kind filter MUST accept `guard`; agent-findings caveats MUST explain the guard kind.
- **FR-014**: A CTest oracle MUST compare the product's per-track fit with `fit.py` on the eight lab songs on every Release test run (see Clarifications).

### Non-functional Requirements

- **NFR-001**: All computation lives in the Qt-free, network-free core; deterministic for the same composition.
- **NFR-002**: Song metrics on a 160-bar, 7-track, ~7000-note piece compute in well under one second in Release.
- **NFR-003**: No provider calls, no files written, no project state mutated: metrics are read-only over a composition.

### Non-goals

- No quality score, no new composite weights, no change to gate pass/fail.
- No audio or perception claims; no listening results.
- No editing of `docs/lab/` (research owns it); `fit.py` is run read-only as the reference.
- No calibration of advisory ranges on a corpus (ranges are documented defaults).
- No UI change: no new widgets or shortcuts, so keyboard access is unaffected; metrics appear wherever registered metrics already appear.
- No workspace mutation: metrics read a composition, so lock, revision, durability and human-control invariants are unaffected; no personal data is read or stored.
- The frozen baseline `arrangement.section_contrast` (declared-section density CV) and `longform.energy_arc_fit` (energy/density correlation) stay as they are; `song.section_contrast` adds register and texture and a no-section fallback, and `song.energy_curve_fit` compares normalized shapes and names the worst section.

### Key Entities

- **Song metric value**: id, raw, units, normalized value 0..1, confidence 0..1, unknown flag, explanation (existing MetricValue).
- **Track chord fit**: track name, role, note count, chord-tone time, strong-beat chord tones (optional), in-scale time, low and high pitch.
- **Segment**: a declared section or an 8-bar block, with start bar, bars, label and measured features.
- **Metric kind**: descriptor, conformance or guard.

### Data ownership

Metrics are derived values computed on demand from the composition owned by the Song Workspace Service; nothing is
persisted by this feature except generated documentation and test evidence.

### Error states

Unknown metric with reason (no chords, no melody, too few notes, fewer than two segments, fewer than two choruses,
no non-chorus melody, flat plan, fewer than three sections). Unreadable project in `analyze` keeps the existing error
codes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On all eight lab songs (seed 1), every per-track fit value (chord-tone time, strong-beat chord tones, in-scale time) is within 0.02 of `fit.py`, and the range is identical.
- **SC-002**: Section contrast confidence is above 0 on a 160-bar song without declared sections (the probe) and on a 160-bar fixture.
- **SC-003**: Every new metric has at least two fixtures with hand-computed known answers, including one unknown case.
- **SC-004**: 8 of 8 new metrics appear in the generated catalogue with a source and a kind of descriptor or guard; the catalogue check passes.
- **SC-005**: Existing metric, analysis and MCP regression tests pass with the baseline snapshot unchanged.

## Assumptions

- 8-bar blocks are the fallback segment length (common phrase length in popular forms); pieces shorter than 16 bars without sections give unknown contrast.
- Hook length eight notes (seven intervals) is a documented default, short enough for a chorus opening and long enough to be specific.
- Advisory ranges are documentation defaults, not calibrated.
- The comparison with `fit.py` uses the Release CLI to compile the lab MGL files with seed 1; the lab's MGL files are read, never edited.
- MCP tools that list or compute all registered metrics pick the new family up automatically; the MCP kind filter gains `guard`.
