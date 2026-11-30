# Feature Specification: MG-206 Harmony specialist

**Feature Branch**: `worktree-agent-a21d7b05ceeb0dad6` (spec directory `206-mg-206-harmony-specialist`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-206 Harmony specialist: Plan progressions, modulations, voicing and harmonic rhythm. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Valid voicings and user locks. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic; provider optional and exercised only with the scripted mock).

- Q: Which notes form the voicing of a chord on a track? â†’ A: The track's notes that sound at the chord's start tick (start <= t < end) plus notes starting within the first eighth of a beat after it, deduplicated by pitch. A track sounding fewer than two notes there (a melodic or arpeggiated texture) is recorded as "skipped (texture)" and is not counted as checked.
- Q: How are progression candidates built and spelled? â†’ A: Each candidate runs one catalog harmonic-progression strategy's harmonic map (hp_* ids in catalog order, rotated by the seed) over the harmony's expanded bars times chords per bar, with the registry's default parameters and its substream named by the strategy id. Spans are taken in order, chords-per-bar at a time, and spelled as chord symbols from root and pitch classes (matched against the theory chord qualities; unmatched spans use the triad on the root). Locked/kept bars keep their original chords; identical candidates are dropped. At most 2 x candidates strategies are tried.
- Q: How are candidates ranked? â†’ A: score = 0.6 x valid-voicing share + 0.2 x (1 - mean voice movement per chord change / 12, clamped to 0..1) + 0.2 x tonic ending, rounded to 4 decimals; fully valid candidates first, then score descending, then id. With no checkable voicings the share counts as 1 and the candidate notes "no block voicings to check".
- Q: Which bars and sections does a proposal regenerate? â†’ A: For each changed harmony bar, every score bar where it sounds; each plan section containing such a bar is regenerated (regenerate_phrase by section, seed = request seed) on every unlocked harmony-role track that plays there with an engine, unless the section is locked. An optional request engine (catalog category voice_leading, progression or texture) is set first with adjust_track.
- Q: How is a modulation placed? â†’ A: With MGL MODULATE at the requested 1-based harmony bar. The pivot chord (from the modulation planner) replaces the bar before the boundary, and the boundary bar and the next bar become V and I of the new key, each only when unlocked and not in a repeat group; skipped bars are listed in the rationale. A boundary of 1 or beyond the expanded harmony is refused (`orch.harmony.bad_request`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Harmony review linked to bars and tracks (Priority: P1)

A producer asks the harmony specialist to look at the current composition. The specialist reports, for every chord
of the score, its bar, section and chord symbol, how fast the harmony moves in each section (harmonic rhythm), the
key changes, which chords are locked, and whether each harmony track (pad, piano, chords, strings) voices the chord
validly at that point. A voicing is valid when it sounds at least three notes (or every chord tone of a smaller
chord), uses only chord tones, contains the root, keeps adjacent upper voices within an octave and stays inside the
track's register. Every problem names the bar, chord and track.

**Why this priority**: The review is how the producer and the other roles learn whether the harmony is playable and
coherent before anything is changed.

**Independent Test**: on an original fixture whose harmony track is voiced by a voice-leading engine, every chord is
reported once with the bar computed independently from its start tick, every voicing check names a chord and track,
and a planted out-of-chord voicing in a hand-built score is reported as invalid with the offending pitch class.

**Acceptance Scenarios**:

1. **Given** a snapshot, **When** the specialist reviews it, **Then** each chord appears with bar, section and lock flag and each voicing check names bar, chord, track, pitches and validity.
2. **Given** a section whose chord changes faster than two per bar or slower than one per four bars, **Then** a harmonic-rhythm finding names the section and its rate.

---

### User Story 2 - Progression and harmonic-rhythm candidates that respect locks (Priority: P1)

The producer asks for new progressions for a plan harmony, optionally with two chords per bar. The specialist
offers up to eight distinct candidates built from the catalog's harmonic-progression strategies. Bars that hold a
locked chord, lie in a locked section or inside an MGL harmony lock range keep their chords exactly; only the other
bars change. Each candidate is tried on a private copy of the project (never on the shared state) together with a
regeneration of the harmony tracks over the affected sections, and the resulting voicings are checked: the candidate
reports how many voicings were checked and how many are valid, and candidates with any invalid voicing are ranked
below fully valid ones.

**Why this priority**: This is the feature's acceptance: "valid voicings and user locks".

**Independent Test**: with chord index 1 (bar 2) locked by the user, every candidate keeps harmony bar 2 identical, every candidate
differs from the current progression in at least one unlocked bar, and with a voice-leading harmony track every
returned candidate has 100% valid voicings. With two chords per bar each changed bar holds two chords.

**Acceptance Scenarios**:

1. **Given** user-locked chords, **Then** no candidate changes their harmony bars.
2. **Given** the same seed, **Then** the candidates are identical; candidates are distinct from each other.
3. **Given** a harmony with every bar locked, **Then** the request is refused with `orch.harmony.all_locked`.

---

### User Story 3 - Proposals through the composition state (Priority: P1)

A chosen candidate becomes an MG-202 transaction proposal authored by `harmony_specialist`: chord revisions for the
changed bars followed by regeneration of the unlocked harmony tracks over the affected unlocked sections. Nothing
changes until the user approves. After approval, every locked chord, locked note and locked track is identical, and
the harmony tracks' voicings are valid. A locked harmony track is not regenerated (the proposal leaves it out and
says so).

**Acceptance Scenarios**:

1. **Given** a proposal, **Then** staging leaves the current snapshot unchanged until approval.
2. **Given** approval, **Then** the lock invariant holds and the voicing checks on the new snapshot are all valid.
3. **Given** a locked harmony track, **Then** the proposal regenerates no notes of it and staging succeeds without changing it.

---

### User Story 4 - Modulation and voicing-style plans (Priority: P2)

The producer asks for a modulation to a target key at a bar, optionally with a voicing style (close, open, drop2,
drop3, spread). The specialist plans a pivot (or direct) approach with the existing modulation planner, places the
pivot chord before the boundary and a dominant-to-tonic arrival in the new key, skipping locked bars, and returns an
MG-202 plan revision proposal. A modulation whose arrival bars are all locked, or a bar outside the harmony, is
refused with an explanation.

**Acceptance Scenarios**:

1. **Given** G major and a request for D major at harmony bar 3, **Then** the approved plan holds the modulation and the review reports the key change at that bar.
2. **Given** an arrival bar that is locked, **Then** that bar keeps its chord and the proposal says so.

---

### User Story 5 - Optional provider commentary (Priority: P3)

With an enabled provider the specialist may add a short commentary over its symbolic findings only (one bounded,
minimized call). Invalid answers fall back to the offline result with a recorded reason; mock providers are labelled
as protocol tests, never as real models. Findings and candidates are identical with and without a provider.

### Edge Cases

- Unknown harmony name, candidates outside 1..8, chords per bar outside 1..2, unknown voicing style, unknown or non-harmony engine â†’ `orch.harmony.bad_request`.
- A plan without harmony â†’ `orch.harmony.no_harmony`.
- Bars inside MGL repeat groups cannot be revised individually: they are kept and reported.
- Score chords that do not come from a plan harmony are reviewed but never revised.
- A candidate whose dry run fails (for example an MGL refusal) is dropped with its reason; the number of strategies tried is bounded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review MUST list every score chord with 1-based bar, section, chord symbol and lock flag, per-section harmonic rhythm (changes per bar), key changes, and a voicing check for each chord on each non-muted harmony-role track that sounds at the chord's start.
- **FR-002**: The voicing validity rule MUST be: at least min(3, chord tones) distinct sounding pitches, all pitch classes chord tones, root present, adjacent upper-voice gaps of at most 12 semitones, all pitches within the track's plan register when one is set. Invalid checks MUST name the failed rule.
- **FR-003**: Progression candidates MUST come from the catalog's harmonic-progression strategies through the generator registry, be deterministic per seed, distinct, at most 8, and end the harmony on its tonic when the last bar is free.
- **FR-004**: Harmony bars with a locked chord occurrence, in a locked section, inside an MGL harmony lock range or inside a repeat group MUST keep their chords exactly in every candidate.
- **FR-005**: Harmonic rhythm MUST be selectable as one or two chords per changed bar.
- **FR-006**: Every candidate MUST be evaluated by a dry run on a private project copy (chord revisions + harmony-track regeneration) and report voicings checked/valid; ranking MUST put fully valid candidates first.
- **FR-007**: Candidates MUST become MG-202 transaction proposals authored by `harmony_specialist` (revise_chord + regenerate_phrase, plus an optional engine change for a voice-leading engine); locked harmony tracks and locked sections are never regenerated.
- **FR-008**: Modulation proposals MUST be MG-202 plan revisions adding the modulation, pivot and arrival chords on unlocked bars and an optional voicing style.
- **FR-009**: Provider use MUST follow the MG-203 policy (optional, one bounded minimized call, validated answer, offline fallback, honest provenance).
- **FR-010**: All loops MUST be bounded (strategies tried, findings, candidates).

### Key Entities

- **Harmony review**: chord list, voicing checks, harmonic-rhythm rates, findings, summary, provenance.
- **Harmony request**: harmony name, candidate count, chords per bar, optional voice-leading engine, seed.
- **Harmony candidate**: id, strategy, bars (chord symbols per harmony bar), changed and kept bars, voicings checked/valid, movement, score, rationale.
- **Modulation request**: target key, harmony bar, optional voicing style.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of review entries in the tests are linked to a bar that matches the chord's start tick and to a chord symbol in the score.
- **SC-002**: 0 locked chords, notes, tracks or sections change in any candidate dry run or approved proposal in the tests.
- **SC-003**: 100% of voicings of approved proposals on the voice-leading fixture are valid under FR-002.
- **SC-004**: Existing Debug, Release and core-only suites keep passing.

## Assumptions

- Harmony-role tracks are those with role pad, piano, chords or strings; other roles are not voicing-checked.
- Progressions come from existing catalog maps; no progression from a specific work is used.
- Sources from the register: S014 and S002 (voice-leading distance and perceptual voice-leading rules), S016 (key and harmony inference), S008 (pivot regions in tonal pitch space, used only as a rationale for pivot chords). Rules and thresholds are original.
