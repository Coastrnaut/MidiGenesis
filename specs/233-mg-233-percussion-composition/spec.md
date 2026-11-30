# Feature Specification: MG-233 Percussion composition

**Feature Branch**: `worktree-agent-acb49a479a9201542` (spec directory `233-mg-233-percussion-composition`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-233 Percussion composition: Implement call-response drum phrases, orchestrated tom fills, brush-inspired accents, breakbeat variation, ostinato development and phrase-boundary fills. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six distinct strategies and correct GM note mapping. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default, not an owner approval. Not a blocker but recorded: the GM1 percussion table could not be verified from an official document (S086 limitation); the owner may obtain the GM1 document to confirm the 17 keys.

- Q: Which source is the "correct GM note mapping" checked against? → A: Against an independently written table in the test (instrument name -> key) that restates the widely published GM1 percussion keys, cross-checked with the repository's existing `gm::` constants for the shared keys (kick, snare, clap, hats, toms, crash, ride). No claim of verification against the official GM1 document is made.
- Q: How is the GM channel requirement shown? → A: The strategies have the Drums role first; a test places their output on a Drums-role track and the existing channel assignment must give channel index 9 (MIDI channel 10).
- Q: Which onsets count as "the second half of a bar" in odd step counts and in 3/4? → A: Steps at index >= N / 2 (integer division), N = steps per bar; in 3/4 (N = 12) that is steps 6-11.
- Q: How do the strategies vary with the seed? → A: Call figures (hit count and placement), tom count and selection, breakbeat edits, ostinato figure and fill instruments are seeded; brush accents vary their soft velocities (20-50) and accent velocities (96-110) by seed; at least two distinct outputs in five seeds are required for every strategy.
- Q: How are breakbeat "hit differences" counted? → A: As the size of the symmetric difference between a bar's set of (step, key) hits and the base bar's set, ignoring velocity; a moved kick counts 2, an added ghost or kick 1, an opened hi-hat 2.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Phrase-level drum writing (Priority: P1)

A producer wants drum parts that are composed at the phrase level rather than one repeated bar: a call on
kick and snare answered by toms, tom fills orchestrated from high to low, fills placed exactly at phrase
boundaries with a crash on the next phrase, a breakbeat that returns to its base bar while varying in between,
and an ostinato that stays fixed while other instruments enter around it. Every hit must use the right General
MIDI percussion key so the part plays the intended instrument on any GM device.

**Why this priority**: Five of the six strategies; the existing drum styles repeat one bar with a closing fill.

**Independent Test**: For each strategy, a structural property read from the notes (instruments by GM key, onsets
on the step grid) holds over seeds and metres, and every key belongs to the strategy's documented instrument set.

**Acceptance Scenarios**:

1. **Given** the call-response strategy, **When** it runs, **Then** in every two-bar unit the response bar repeats the call bar's onset steps on toms only, while the call uses only kick and snare (closed hi-hat time-keeping excluded).
2. **Given** the tom fill strategy, **When** it runs, **Then** the second half of every bar contains only toms, at least three different toms, never rising in pitch, and every bar after the first starts with a crash.
3. **Given** the phrase-boundary fills, **When** it runs over 8 bars, **Then** toms occur only in bars 4 and 8, those bars' second halves have a snare or tom hit on every step, and a crash sounds exactly on the downbeat of bar 5.
4. **Given** the breakbeat variation, **When** it runs, **Then** bars 1 and 5 equal the documented base bar, every other bar differs from it by 1 to 4 hits, and consecutive bars differ.
5. **Given** the ostinato development, **When** it runs, **Then** the wood-block/cowbell ostinato is identical in every bar, the first bar contains only the ostinato and the number of instruments never decreases, ending with at least two more than the first bar.

### User Story 2 - Brush-inspired texture (Priority: P2)

1. **Given** the brush-inspired accents, **When** it runs, **Then** a soft snare sounds on every step with rising velocity inside each beat (a sweep-like swell), accented snare hits (velocity >= 90) fall exactly on the odd beats, a ride marks every beat, and there is no kick or crash.

### User Story 3 - Explicit failures and GM mapping (Priority: P1)

1. **Given** fewer than two bars, or a register that does not contain GM keys 35-81, **When** any strategy runs, **Then** it fails with `percussion.infeasible`.
2. **Given** the kit map, **Then** each named instrument has the GM percussion key written independently in the tests (e.g. kick 36, snare 38, closed hi-hat 42, crash 49), and a drums track holding the output is assigned MIDI channel 10 (index 9).

### Edge Cases

- Steps: a quarter of a beat in 2/4, 3/4 and 4/4 (16 per 4/4 bar); half a beat in 6/8 (12 per bar).
- Odd spans: call-response ends with a call bar; the final bar of the span is always a phrase-boundary fill bar.
- Spans shorter than one phrase (2-3 bars) use two-bar phrases for the boundary fills.
- Context chords are not used and never modified.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 (kit map)**: The strategies MUST use only these GM percussion keys: kick 36, side stick 37, snare 38, low floor tom 41, closed hi-hat 42, high floor tom 43, pedal hi-hat 44, low tom 45, open hi-hat 46, low-mid tom 47, hi-mid tom 48, crash 49, high tom 50, ride 51, cowbell 56, high wood block 76, low wood block 77. Tom height order from high to low: 50, 48, 47, 45, 43, 41. The kit map is exposed so it can be compared with an independently written table.
- **FR-002**: Every hit is a note of duration half a step on the step grid (onset a multiple of the step from the span start), velocity 1-127; at most one hit per key per step; output is meant for a Drums-role track (channel 10).
- **FR-003 `pc_call_response`**: two-bar units; the call bar has 4-7 seeded hits on kick/snare including a kick on step 0; the response bar repeats the call's onset steps on toms (kick -> low floor tom 41, snare -> alternating high tom 50 / low-mid tom 47); closed hi-hat on every beat in both bars; an odd final bar is a call.
- **FR-004 `pc_tom_fill`**: first half of each bar: kick on beat 1, snare on the second beat of the half (or the half's last beat), closed hi-hat every two steps; second half: a tom on every step, seeded 3-6 toms in non-increasing height, evenly spread; crash (with kick) on the downbeat of every bar after the first.
- **FR-005 `pc_brush_accents`**: snare on every step; on odd beats the first step is an accent (velocity 96-110) and a pedal hi-hat sounds; all other snare steps are soft (20-50) and rise strictly within each beat; ride (velocity 60-70) on every beat; no kick, crash or toms.
- **FR-006 `pc_breakbeat_variation`**: base bar with N steps: kick at {0, floor(3N/8), floor(5N/8)}, snare at {N/4, 3N/4}, closed hi-hat on every even step; bars 4k are the base bar; other bars apply 1-2 seeded edits (move a non-downbeat kick by one step, add a ghost snare at velocity 30-40 on an odd step, open one hi-hat (42 -> 46), add a kick on an empty even step) and differ from the previous bar.
- **FR-007 `pc_ostinato_development`**: a seeded one-bar ostinato of 3-6 hits on {76, 77, 56} including step 0, repeated in every bar; stage = floor(4 b / bars) for bar b: stage >= 1 adds kick on step 0 and the half bar, >= 2 adds snare on N/4 and 3N/4, >= 3 adds closed hi-hat on even steps.
- **FR-008 `pc_phrase_boundary_fills`**: phrases of 4 bars (2 when bars < 4); non-final bars of a phrase: groove (kick at 0 and half bar, snare on N/4 and 3N/4, closed hi-hat on even steps); the last bar of each phrase and of the span: groove in the first half, then a hit on every step of the second half from {38, 50, 48, 47, 45, 43, 41} (seeded, at least two different) with rising velocity; crash and kick on the downbeat of each phrase start after the first.
- **FR-009**: Typed errors `percussion.infeasible` (bars < 2; register not containing 35..81) and `percussion.unknown_strategy` for the pattern interface.
- **FR-010**: Deterministic per seed; 118 baseline fingerprints and earlier round-2 catalog fixtures unchanged; catalog 196 -> 202; core Qt-free.

### Key Entities

- **Kit map**: instrument name -> GM percussion key.
- **Drum hit**: step onset, key, velocity.

## Success Criteria *(mandatory)*

- **SC-001**: For 6 strategies x 5 seeds x 4 contexts (4/4, 3/4, 6/8, and 4/4 without harmony), every key is in the strategy's documented instrument set and in 35..81, and every onset is on the step grid (100%).
- **SC-002**: Each strategy's structural property holds over the same matrix (100%) with at least 2 distinct outputs per 5 seeds, and fails for each of the other 5 strategies and for the existing `drums_breakbeat`, `drums_rock` and `euclid_drum_layers` on at least one seed and context.
- **SC-003**: Kit map equals the independently written table (17 entries); a drums track with the output is assigned channel index 9; typed failures (100%).
- **SC-004**: Catalog 196 -> 202 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- GM key numbers follow the widely published General MIDI Level 1 percussion map as already used by this repository (`gm::` constants). The official GM1 document was not obtained or verified in this work (register source S086 records that the percussion table was not verified from the MIDI Association page); this feature makes no claim of verification against the GM document.
- "Brush-inspired" means a soft continuous snare texture with swells; it uses the standard kit keys and does not claim a brush kit program (a GS/GM2 bank feature).
- Patterns are original and generated from the rules above; no named commercial groove, sample break or recording is used or imitated.
- Non-goals: GM2/GS drum kits, program changes, Latin percussion beyond cowbell and wood blocks, humanised timing (see MG-232).
