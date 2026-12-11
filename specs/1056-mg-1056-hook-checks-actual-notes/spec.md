# Feature Specification: Hook checks on actual notes (POP-01)

**Feature Branch**: `round8/mg-1054-1058-findings` (group G13; spec folder `specs/1056-mg-1056-hook-checks-actual-notes`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1056 (Round 8, handle G3 hooks, group G13, wave 3). Plan entry "MG-1056 — G3 hooks" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan `round8-master-plan.md` POP-01 "Spark" row and
R8F13-AC03 (advisory part). Predecessor MG-1054 (finding record and location format). The draft predecessor MG-1068
(recipes interface) has a later id: this feature does not depend on it, and the later recipe work calls these checks.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default (no blocking questions).

- Q: Which existing engines fill the three candidate slots? → A: Slot 1 `motif_repetition`, slot 2
  `motif_sequence_up`, slot 3 `phrase_contrasting_period`, all from the built-in generator registry with chord snap
  off; extra seeds for a rejected slot reuse that slot's engine.
- Q: How are slot seeds derived from the request seed? → A: seed(slot, attempt) = request seed + 1000 x slot +
  attempt (slot 0..2, attempt 0..3), so results are reproducible and slots never share a stream.
- Q: Is a candidate whose notes are all one pitch rejected? → A: No. It is valid if it passes the hard checks; its
  contour finding reports span 0 and 0 direction changes (an unfamiliar idea is reported, not rejected).
- Q: Where is the default declared range centred? → A: On the middle of the Lead role window (G3..A5, midpoint 69):
  low = 60, high = 78 (18 semitones).
- Q: Is the hook set exposed on the CLI or MCP in this feature? → A: No; library and JSON only. The recipe CLI and MCP
  tools (MG-1068) call it later.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Up to three short hooks from the existing engines (Priority: P1)

A person starting a pop song asks for a hook. The system offers up to three 2-4 bar candidate hooks made by the
existing melody and motif engines over the song's key and chords, each with the facts about its actual notes.

**Why this priority**: POP-01 is the first step of the pop vertical slice; every later step develops a chosen hook.

**Independent Test**: generate candidates with a fixed seed over a fixed 4-bar progression; check count (1..3), bar
length, determinism (same seed gives the same notes) and that each carries its check results.

**Acceptance Scenarios**:

1. **Given** C major, a 4-bar progression C-Am-F-G, a hook length of 2 bars and seed 7, **When** three hooks are
   requested, **Then** at most three distinct valid candidates are returned, each 2 bars long, each produced by a named
   existing engine (`motif_repetition`, `motif_sequence_up`, `phrase_contrasting_period`), and the same request gives
   identical notes.
2. **Given** a requested count of 0 or above 3, or a length outside 2..4 bars, **Then** the request is refused with a
   clear error and nothing is generated.

---

### User Story 2 - Each hook is checked on its actual notes (Priority: P1)

The person needs to know what each candidate actually does: its pitch span against the declared lead range, its
phrase length, rhythm, contour, repetition and how many strong-beat notes are chord tones. Non-chord tones are
reported, never silently moved or rejected.

**Independent Test**: hand-written hook fixtures with known values; compare each check's finding with the hand value.

**Acceptance Scenarios**:

1. **Given** a declared range 60..77 (17 semitones) and a hook with a note at 79, **When** checked, **Then** a hard
   `hook.bounds` finding locates that note and the candidate is marked invalid.
2. **Given** the default declared range, **Then** it is 60..78 (18 semitones, centred on the lead window, adjustable by
   the caller) and the result states that the range is declared, not a singability guarantee.
3. **Given** a hook with 4 strong-beat onsets of which 3 are chord tones, **When** checked, **Then** an advisory
   `hook.strong_beat_chord_tones` finding reports 3/4 and locates the non-chord-tone note; the candidate stays valid
   (intentional non-chord tones allowed).
4. **Given** a hook, **Then** advisory findings report: phrase length in bars and beats, number of onsets and distinct
   durations (rhythm), pitch span and number of direction changes (contour), and the share of repeated interval cells
   (repetition), all as measured values without a combined score.

---

### User Story 3 - Invalid or identical candidates are rejected, unfamiliar ones are not (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a candidate with no notes, fewer than 3 notes, notes outside its bars, or notes outside the declared
   range, **Then** it is rejected with the reason (hard finding).
2. **Given** a candidate whose onset-relative (start, duration, pitch) sequence equals an earlier candidate's, **Then**
   it is rejected as `hook.identical` naming the earlier candidate; a transposed copy is also identical.
3. **Given** a valid candidate with large leaps, unusual rhythm or many non-chord tones, **Then** it is not rejected;
   those facts are only reported (advisory).
4. **Given** the person keeps one hook or none, **Then** the result records the choice (index or none) and no score
   or ranking is computed.

### Edge Cases

- No chord map: the strong-beat chord-tone check reports `not_estimable`; other checks still run.
- Meter 6/8 or 3/4: strong beats follow the existing strong-beat rule of the engines.
- Fewer valid candidates than requested after rejection: the result says how many were rejected and why; the system
  retries at most a fixed number of extra seeds (3) and never loops without bound.
- Declared range narrower than 12 semitones or invalid (low > high, outside 0..127): refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis library MUST offer hook generation: count 1..3, length 2..4 bars, start bar, key, chord
  map, time map, seed and declared range; candidates come from a fixed ordered list of existing melody/motif engines
  (one engine per candidate slot, the slot's seed derived deterministically from the request seed).
- **FR-002**: The declared range defaults to 60..78 and MAY be set by the caller
  (span 12..36 semitones, inside 0..127); otherwise the request is refused (`hooks.range`). The default is the fixed
  range 60..78 (MIDI pitches, 18 semitones inside the Lead window G3..A5 = 55..81), per the clarification. Other refusals: count outside 1..3
  (`hooks.count`), bars outside 2..4 (`hooks.bars`), negative start bar (`hooks.start`; the start bar is 0-based, as in the generator context), keep index outside the
  produced candidates (`hooks.keep`).
- **FR-003**: Each candidate MUST be checked with MG-1054 findings: hard `hook.bounds` (one per note outside the
  range), hard `hook.length` (a note starting before or ending after the hook's bars, or no note), hard `hook.too_few`
  (fewer than 3 notes), hard `hook.identical`; advisory `hook.phrase`, `hook.rhythm`, `hook.contour`,
  `hook.repetition`, `hook.strong_beat_chord_tones`.
- **FR-003a (identity)**: Two candidates are identical when they have the same number of notes, the same onsets and
  durations relative to the hook start, and the same interval sequence between successive notes (so a transposed
  copy is identical); the later one is rejected naming the earlier one's index.
- **FR-003b (measures)**: phrase = last note end minus first onset in bars and beats; rhythm = number of onsets and
  number of distinct durations; contour = pitch span (max - min) and number of direction changes (sign changes of
  successive non-zero intervals); repetition = share of interval pairs (two successive intervals) that occur more
  than once, among all interval pairs (0 when there are fewer than 2 pairs); strong-beat chord tones = count of
  strong-beat onsets whose pitch class is in the sounding chord, out of all strong-beat onsets.
- **FR-004**: Strong-beat chord tones MUST use the engines' existing strong-beat rule and the chord sounding at each
  onset; non-chord tones are listed and located, never altered.
- **FR-005**: A candidate is valid exactly when it has no hard finding. Invalid and identical candidates are rejected
  with reasons; up to 3 extra attempts per slot (seeds per the clarification) are tried to fill the requested count; the result reports requested, produced and
  rejected counts.
- **FR-006**: No catchiness, quality or combined score is computed or reported; no text claims singability.
- **FR-007**: The keep decision (one candidate index or none) is recorded on the result without changing candidates.
- **FR-008**: Generation and checks are deterministic, offline and Qt-free; the results serialise to JSON
  (`midigenesis.hooks/1`) byte-identically across runs.

### Key Entities

- **Hook request**: count, bars, start bar, key, chords, time map, seed, declared range.
- **Hook candidate**: notes, engine id, seed, findings, valid flag, rejection reason.
- **Hook set**: requested/produced/rejected counts, candidates, kept index or none.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the hand fixtures every check value equals the hand value (bounds, length, onsets, distinct
  durations, span, direction changes, repeated-cell share, strong-beat chord-tone count) in 100% of cases.
- **SC-002**: Invalid fixtures (empty, 2 notes, out of bars, out of range, identical, transposed identical) are all
  rejected; the unusual-but-valid fixture is kept (0 false rejections).
- **SC-004 (evidence)**: SC-001..SC-003 are shown by the CTest `core.hook_checks`
  (tests/core_standalone/hook_checks_check.cpp, log line `hook_checks_check: OK`).
- **SC-003**: Two generations with the same request give byte-identical results; the generated set has at most 3
  candidates, each within its bars and range.

## Assumptions

- The engine list is the existing phrase and motif strategies of the generator registry with chord snap off, so the
  check, not the engine, reports chord tones.
- "Audition over comparable backing" is a studio flow outside this feature; this feature provides the checked
  candidates and records the keep decision.
- Repeated interval cells: consecutive pairs of successive pitch intervals; share = repeated cells / all cells.
