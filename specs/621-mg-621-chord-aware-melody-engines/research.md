# Research: Chord-aware melody engines (MG-621)

Sources: docs/lab/params/REPORT.md (2,592-run lead sweep, proposals P1-P5), docs/lab/engineering-plan.md EP-22,
docs/lab/p1/RESULTS.md (pilot P1a: contour leads stepwise 0.23-0.44), docs/lab/songs/fit.py (strong-beat chord-tone
reference), the engine sources. No new external source was needed (S1190-S1199 left unused).

## D1 - How to make chord-blind engines chord-aware
- **Decision**: post-generation strong-beat snap to the nearest chord tone inside the register, opt-in per engine via
  `chord_snap`.
- **Rationale**: the same rule the `contour_*` engines already apply (their catalogue text says so); keeps motif rhythm
  and most intervals; draws no random numbers, so default output and the random stream are untouched.
- **Alternatives**: transposing each motif statement to the best-fitting degree (keeps recurrence better but changes
  every note and can still miss); a search over degrees per note (heavier, changes the engines' character).
- **Measured during implementation** (lab songs, seeds 1-3, .autonomy/evidence/MG-621/): plain nearest-tone snap gave
  strong CT 1.0 for all five, recurrence 0.96/0.92/0.90 for antecedent_consequent, motif_interpolation,
  motif_interval_contraction but 0.61 (motif_sequence_up) and 0.28 (phrase_sentence). A sticky diatonic shift of the
  span between strong beats was worse (0.58, 0.23). The final rule prefers chord tones that repeat an interval pattern
  already produced (0.62, 0.29 at defaults). With `length = 3` / `unit_bars = 4` the two engines keep 0.725 / 0.730.
  Reason: their repeated material drifts against the bar lines (motif length is not a bar), so any pitch change that
  follows the harmony alters different intervals in each repetition.

## D2 - Strong beats
- **Decision**: beat 1 of each bar, beat 3 in 4/4, beat 4 in 6/x - the existing `strongBeat` rule of the search
  engines; identical to fit.py for 4/4 and 3/4.
- **Alternatives**: every beat (stronger fit, more interval damage, lower recurrence).

## D3 - 3/4 `phrase_bars = 3` failure
- **Finding**: 16-bar sections give phrases 3+3+3+3+3+1. The last 1-bar phrase in 3/4 has only its cadence slot
  (beat 1 is the only strong beat), which must be approached by step from the previous phrase's half cadence on the
  dominant: a fourth or fifth away, so the beam search has no solution. In 4/4 the cadence sits on beat 3 and the
  bar still has free slots, which is why 4/4 never failed.
- **Decision**: fold such a trailing one-slot phrase into the previous phrase. Only infeasible cases change.
- **Alternatives**: drop the stepIn rule for that cadence (changes the cadence type silently); choose a different
  half-cadence pitch (research P2 part 1, larger behaviour change, deferred).

## D4 - DENSITY mode selection
- **Decision**: reserved track parameter `density_mode` (0 gaps, 1 sustain).
- **Rationale**: no grammar change (MG-615/MG-619 own MGL grammar edits this round); validated like other parameters.
- **Alternatives**: a `DENSITY 0.5 SUSTAIN` keyword (cleaner text but grammar, formatter, JSON AST and schema changes).

## D5 - Fractional integer parameters
- **Decision**: explicit `integer` flag on parameter declarations; refuse fractional values at plan validation and in
  the MCP run path with nearest-whole-value hints.
- **Rationale**: a heuristic (integral bounds) would misclassify real-valued 0..1 parameters; refusing inside
  `registry.run` would break the discovery lab, which samples continuous values and records them in committed reports.

## D6 - Contour stepwise motion
- **Finding**: the contour maps a two-bar phrase over every scale pitch in the register; with the LEAD default range
  (about five octaves) consecutive eighth notes move several degrees.
- **Decision**: opt-in `span` (scale degrees covered by the contour, centred in the register).
- **Alternatives**: a max-step clamp (lags the contour and fights the chord snap).

## D7 - Snap consistency per motif instance (lead follow-up, one attempt)
- **Question**: can motif_sequence_up and phrase_sentence keep motif recurrence >= 0.7 with `chord_snap = 1` at their
  defaults if each repeated cell is adjusted as a whole?
- **Attempt**: before the note snap, each bar (one motif instance) moved as a whole by the one chromatic shift (within
  a fifth) that keeps every note in the scale and the register and puts the most strong-beat notes on chord tones;
  a whole-cell shift keeps the cell's internal interval 4-grams.
- **Measured** (lab songs, 4 x seeds 1-3, strong-beat chord tones / motif recurrence, gram-aware note snap -> with cell
  shift): antecedent_consequent 1.0/0.956 -> 1.0/0.946; motif_interpolation 1.0/0.923 -> 1.0/0.912;
  motif_interval_contraction 1.0/0.904 -> 1.0/0.890; motif_sequence_up 1.0/0.615 -> 1.0/0.525; phrase_sentence
  1.0/0.286 -> 1.0/0.262; at length 3 / unit_bars 4: 0.725 -> 0.593 and 0.730 -> 0.711.
- **Reason it fails**: the engines' cells do not align with bars (a sequence step is shorter than a bar and the
  sentence's units span bars), so a per-bar shift breaks the interval at every bar line and moves differently shifted
  copies of the same cell apart; the shifts differ from bar to bar because the chords differ, so the copies stop
  matching. Recurrence fell for every engine.
- **Decision**: kept the gram-aware note snap (best measured). At defaults motif_sequence_up (0.615) and
  phrase_sentence (0.286) stay below 0.7; at `length = 3` and `unit_bars = 4` they reach 0.725 and 0.730. A real fix
  needs the snap inside the engines (snap the source motif against each target chord before it is repeated), which is
  a per-engine change left as a follow-up proposal.

## D8 - Statement snap inside the engines (lead follow-up: all five at defaults)
- **Change**: the snap moved into the two engines' repetition logic (contracts/engine-parameters.md, "Statement snap").
  Classic motif_* engines: each motif statement takes an extra diatonic shift (k in -3..3) chosen for strong-beat chord
  tones, preferring an interval pattern already stated; no note snap afterwards. phrase_* engines: per material one
  shift plus per-note changes shared by all its statements (the basic idea and its repetition stay identical in
  intervals), then the note snap for the free notes only (approach lines, cadences).
- **Measured** (lab songs, 4 x seeds 1-3, defaults, snap on: strong-beat chord tones / motif recurrence):
  antecedent_consequent 1.000/0.956; motif_interpolation 1.000/0.923; motif_interval_contraction 1.000/0.904;
  motif_sequence_up 0.881/0.707 (was 1.000/0.615); phrase_sentence 0.884/0.481 (was 1.000/0.286). With
  `length = 3`: 0.958/0.713; with `unit_bars = 4`: 0.985/0.651 (was 0.730). Snap off unchanged (0.563/0.907,
  0.499/0.702); catalogue fixtures byte-identical.
- **Intermediate variants for phrase_sentence** (same songs): per-material shift only + free-note snap 0.760/0.545
  (fails CT); shift + per-note changes without the free-note snap 0.795/0.491 (fails CT); shift + per-note changes +
  free-note snap 0.884/0.471; with the step-keeping tie-break 0.884/0.481 (kept).
- **Result**: motif_sequence_up meets the acceptance at defaults (>= 0.85 and >= 0.7). phrase_sentence does not: 0.481.
- **Reason**: the sentence draws new random material for every 8-bar sentence, so most of its unsnapped recurrence
  (0.702) comes from chance repeats of small scale steps (the material moves by one or two degrees) across the song,
  not from repeated cells; only the basic idea and its exact repetition (a quarter of the notes) repeat by design.
  Putting about 85% of the strong beats on chord tones replaces many steps with thirds and fourths, widening the
  interval vocabulary, so those chance repeats disappear; keeping the basic idea and repetition identical (done) is not
  enough. Reaching 0.7 would need the sentence to reuse material across sentences or to repeat its continuation
  pattern, which changes the engine's musical design (proposal, not done here).
