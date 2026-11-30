# Feature Specification: MG-231 Rhythm grammar

**Feature Branch**: `worktree-agent-acb49a479a9201542` (spec directory `231-mg-231-rhythm-grammar`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-231 Rhythm grammar: Implement additive groupings, metric displacement, complementary rhythms, hocket, hemiola, cross-rhythm and alternating density. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Seven strategies with exact rational pulse and accent fixtures. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default, not an owner approval. No genuine blockers.

- Q: Which pitches do the layers use? → A: With mid = (low + high) / 2, layer 0 uses the chord tone at the onset (tonic triad without harmony) nearest mid - 7 inside [mid - 12, mid - 1]; layer 1 the chord tone nearest mid + 5 inside [mid, mid + 11]. The hocket line starts on the scale pitch nearest mid - 6 inside [mid - 12, mid - 1] and moves one scale step per pulse, turning at the window edges and otherwise changing direction with probability 0.25 (seeded).
- Q: How are layers and accents recovered from rendered notes when checking existing strategies? → A: By register and velocity only: notes below mid are layer 0, others layer 1; velocity >= 100 is strong, 80-99 medium, below 80 none. New strategies are also read through the rhythm interface and must agree with this reading.
- Q: How are the exact rational fixtures expressed? → A: As (bar index, numerator, denominator) onsets with an accent level per layer; the test checks onset_tick x denominator == numerator x bar_ticks + bar_start x denominator, so no rounding is involved; durations likewise.
- Q: What exactly does the seeded default variant choose? → A: Additive: one grouping per bar from all mixed compositions, redrawn (bounded, 16 tries) until at least two different groupings occur; displacement: an onset figure of 3..N/2 pulses including 0 and an odd k in [1, N - 1]; complementary: a pulse set redrawn (bounded) until the run conditions hold; hocket: run lengths 1-3 redrawn until two distinct lengths occur; hemiola: which unit type comes first; cross-rhythm: one admissible step; density: which bar type comes first and at most one omitted non-beat pulse per dense bar. Exhausted redraws fall back to variant 1 (never a rule-breaking result).
- Q: What is the minimum register and why? → A: 24 semitones, so that both register halves (layers) hold an octave of pitch material; narrower registers fail with `rhythm.infeasible`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Grouping and metre-play rhythms (Priority: P1)

A composer wants rhythms that play against the metre: bars grouped additively in twos and threes, a figure
displaced off the beat, a hemiola that regroups two bars into three equal notes, or a cross-rhythm whose
pulse keeps running across bar lines against the beat. Each rhythm must be exact (every onset an exact
fraction of a bar) and carry explicit accents so the grouping is audible.

**Why this priority**: Four of the seven strategies; they extend the existing single-pattern rhythm strategies.

**Independent Test**: For fixed variants, onsets and accent levels equal hand-written rational fixtures in 4/4, 3/4 and 6/8; for seeded variants, the grammar property of each strategy holds over several seeds and metres.

**Acceptance Scenarios**:

1. **Given** 4/4 and the additive grouping with the "threes first" variant, **When** it runs, **Then** each bar has onsets at 0, 3/8 and 6/8 of the bar with accents strong, medium, medium.
2. **Given** 3/4 and the hemiola with the "metric first" variant, **When** it runs, **Then** bars 1-2 have onsets on each beat (strong on downbeats) and bars 3-4 have three strong onsets at 0, 2/3 and 4/3 of a bar from bar 3.
3. **Given** the metric displacement with displacement 1 pulse, **When** it runs, **Then** the second half repeats the first half's bar figure shifted by one pulse within each bar, with its strong accent moved with it.
4. **Given** 4/4 and the cross-rhythm with step 3 pulses, **When** it runs, **Then** the upper layer has onsets every 3/8 of a bar from the start without restarting at bar lines, against a lower layer on every beat.

### User Story 2 - Interlocking and density rhythms (Priority: P1)

A composer wants two layers that interlock: complementary rhythms (one layer plays exactly where the other
rests), a hocket (one line split between two registers in runs of one to three notes) and alternating
density (sparse and dense bars alternating).

**Independent Test**: Complementary layers partition the pulse grid; hocket runs follow the variant's run lengths and the joined line moves by step; density alternates bar by bar with a count ratio of at least 3.

**Acceptance Scenarios**:

1. **Given** 4/4 and the complementary rhythm, variant 1, **When** it runs, **Then** the low layer sounds pulses {0, 2, 3, 6} and the high layer exactly {1, 4, 5, 7} of every bar's eight pulses.
2. **Given** the hocket, variant 1, **When** it runs, **Then** consecutive pulses alternate registers in runs of 1, 2, 3, 1, 2, 3, ... and the line, read with the upper register an octave down, moves by one scale step at every pulse.
3. **Given** the alternating density, variant 1, **When** it runs, **Then** odd bars have two onsets (0 and 1/2) and even bars an onset on every pulse.

### User Story 3 - Explicit failures (Priority: P2)

1. **Given** fewer than two bars or a register narrower than 24 semitones, **When** any strategy runs, **Then** it fails with `rhythm.infeasible`.
2. **Given** an unknown id in the rhythm interface, **Then** the error is `rhythm.unknown_strategy`; an out-of-range `variant` is rejected by the registry's parameter validation.

### Edge Cases

- 3/4 has six eighth pulses, which admit no mixed grouping of twos and threes: the additive grouping then uses twelve sixteenth pulses.
- 6/8: the beat is an eighth, the pulse a sixteenth (twelve per bar).
- Odd span in the hemiola: the last bar is metric.
- Cross-rhythm steps that divide the bar are excluded (the layer must drift across bar lines).
- Context chords are only read (never modified), including locked chords.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each strategy MUST expose its rhythm figure (events with start, duration, layer 0/1 and accent none/medium/strong) through a rhythm interface; rendered notes correspond one-to-one: layer 0 pitches lie below the register middle and layer 1 pitches at or above it; accent none/medium/strong renders as velocity 68/92/112.
- **FR-002**: Pulse = half a beat of the active metre (eighths in 4/4 and 3/4, sixteenths in 6/8); every onset and duration is a whole number of pulses except in the hemiola's three-in-two units, which are exact thirds of two bars.
- **FR-003 `rg_additive_grouping`**: per bar, onsets at the starts of groups of 2 or 3 pulses containing both sizes (12 pulses when the bar has 6), each note lasting its group; strong accent on the bar's first group, medium on the others. Variant 1: as many threes as possible first, then twos; variant 2: the same groups in reverse order; variant 0 (default): seeded grouping per bar with at least two different bar groupings.
- **FR-004 `rg_metric_displacement`**: a one-bar figure (variant 1/2: pulses {0, 2, N/2 + 1}; variant 0: seeded, 3 to N/2 onsets including 0) repeated in the first ceil(bars/2) bars and, in the remaining bars, rotated within the bar by an odd displacement k pulses (variant 1: k = 1; variant 2: k = 3; variant 0: seeded odd k); strong accent on the figure's first onset (moved with it), medium on the others.
- **FR-005 `rg_complementary`**: layer 0 sounds a pulse set A in every bar and layer 1 exactly its complement, one-pulse notes; variant 1: A = {0, 2, 3, N - 2}; variant 2: A = {0, 3, 4, N - 1}; variant 0: seeded A containing 0, with between 3N/8 and 5N/8 pulses, where both A and its complement contain two adjacent pulses. Strong accent on layer 0 at pulse 0, medium on layer 1's first pulse of each bar.
- **FR-006 `rg_hocket`**: one note per pulse; a diatonic line moving one scale step at every pulse is split into alternating runs between layer 0 (the line) and layer 1 (the line an octave higher), starting with layer 0; run lengths cycle 1, 2, 3 (variant 1), 3, 2, 1 (variant 2) or are seeded from 1-3 with at least two different lengths (variant 0). Strong accent on bar downbeats, medium on other run starts.
- **FR-007 `rg_hemiola`**: two-bar units alternate between metric (one onset per beat, strong on downbeats, none elsewhere) and hemiola (three equal strong notes across the two bars); variant 1 metric first, variant 2 hemiola first, variant 0 seeded; an odd last bar is metric.
- **FR-008 `rg_cross_rhythm`**: layer 0 on every beat (strong on downbeats, medium elsewhere); layer 1 one-pulse notes every s pulses from the span start, continuing across bar lines, where s is from {3, 5, 7} and does not divide the bar's pulse count (variant 1: smallest such s; variant 2: next; variant 0: seeded); layer 1 accents medium, strong where it coincides with a downbeat.
- **FR-009 `rg_alternating_density`**: bars alternate sparse (onsets at pulses 0 and N/2, each lasting half a bar; strong then medium) and dense (onsets on every pulse; variant 0 may omit one non-beat pulse; strong at 0, medium on beats, none elsewhere); variant 1 sparse first, 2 dense first, 0 seeded.
- **FR-010**: Typed errors `rhythm.infeasible` (bars < 2, register < 24 semitones) and `rhythm.unknown_strategy`; parameter `variant` in [0, 2], default 0.
- **FR-011**: Deterministic per seed; 118 baseline fingerprints and MG-222..230 catalog fixtures unchanged; catalog 183 -> 190; core Qt-free.

### Key Entities

- **Rhythm event**: start, duration, layer, accent.
- **Rhythm figure**: pulse length and the ordered events.

## Success Criteria *(mandatory)*

- **SC-001**: For each strategy, fixed variants 1 and 2 match hand-written rational onset and accent fixtures in 4/4, 3/4 and 6/8 (100%).
- **SC-002**: 7 strategies x 5 seeds x 4 contexts (default variant) satisfy their grammar property and FR-001/FR-002 (100%), with at least 2 distinct outputs per 5 seeds.
- **SC-003**: Each grammar property fails for each of the other six strategies and for the comparable existing `additive_meter_riff`, `motif_metric_displacement`, `hocket`, `polyrhythm_layers` and `motif_metric_reinterpretation` on at least one seed and context.
- **SC-004**: Typed failures (100%); catalog 183 -> 190 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- Provenance: additive rhythm, metric displacement (Krebs), hemiola, cross-rhythm, hocket and complementary layers as general music-theory concepts; syncopation/metre background from register sources S019 (Longuet-Higgins & Lee) and S021 (Toussaint). Patterns, thresholds and fixtures are original; no named commercial pattern, groove template or recording is copied.
- Pitch content is secondary: chord tones (or the tonic triad without harmony) in the layer's register half; the hocket uses a diatonic line.
- Non-goals: tempo or microtiming changes (MG-232), drum-kit mapping (MG-233), meters other than those of the context, tuplets other than the hemiola's thirds.
