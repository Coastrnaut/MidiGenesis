# Contract: engine parameters added by MG-621

## chord_snap (integer 0..1, default 0)
- 0: output identical to the engine before MG-621 (catalogue fingerprint unchanged).
- 1: after generation, every note with an onset on a strong beat whose pitch class is not in the chord sounding at the
  onset gets a pitch within a fourth in [register low, register high] with a chord pitch class: the candidate whose
  incoming four-interval pattern or outgoing interval already occurred earlier in the snapped line, then the nearest,
  then the one not farther from the previous note, then the lower one. Onsets, durations, velocities, motif ids and off-beat notes are unchanged. No
  chord at the onset, or no chord tone in the register: the note is unchanged.

## span (contour_* only, integer 0..14, default 0)
- 0: identical to before. N >= 2: the contour uses N + 1 consecutive scale pitches centred in the register (the whole
  register if it holds fewer). N = 1 behaves as 2.

## density_mode (track parameter, integer 0..1, default 0)
- Accepted in `TRACK ... { PARAM density_mode = 1 }` and `IN S { PARAM density_mode = 1 }` for tracks with an engine;
  never passed to the engine; not listed by the engine's catalogue entry.
- 1 with DENSITY d < 1: same kept notes as 0; each kept onset group lasts until the next kept onset, but not beyond the
  latest end among itself and the notes dropped before that onset, nor beyond the section end.

## Integer parameters
- Plan validation: `mgl.sem.param_integer` error, message `parameter 'NAME' = V must be a whole number`, hint
  `use A or B` (floor and ceil within range).
- MCP `generator.run` (and the convenience generator tools): error `registry.param_integer: ...` at `/params`.

## search_cadence_target 3/4 fix
- A section whose last phrase would be one bar with a single (cadence) slot after a half cadence joins it to the
  previous phrase. All previously successful inputs produce identical notes.

## Statement snap (lead follow-up, research.md D8)

- Classic motif_* engines (motif_repetition, motif_sequence_up/down, inversion, retrograde, augmentation): with
  `chord_snap = 1` each statement of the motif is placed through `chooseChordStatement` (extra diatonic shift
  k in -3..3: every note in the register when k = 0 is; most strong-beat chord tones; an interval pattern already
  stated; smallest |k|, downwards first). No note-level snap follows. No chords: the statement is unchanged.
- phrase_* engines: per material (basic/contrasting/new idea, the continuation fragment) one shift k and per-note
  semitone changes (|d| <= 5, in the register, shared by every statement of the material; most strong-beat chord tones,
  then the fewest steps turned into leaps, then the smallest |d|); the statement notes are frozen and the note-level
  snap handles the approach lines and cadences.
- Other snap engines (phrase pairs, motif transforms) keep the note-level snap.

## Opt-in switches (decided during implementation)

`chord_snap` and `span` carry `ParamSpec::optIn = true`: their default reproduces the earlier output, and parameter
samplers (the discovery lab) leave them out (no random draw, not recorded), so earlier lab cycles reproduce exactly.
The contour engines' `density` stays non-integer (fractional legacy values are read as before). The strong-beat
diagnostic `mgl.compile.density_strong_beats` has severity note.

## Sentence redesign (amendment 2026-12-03, FR-014..FR-018)

- `phrase_sentence`, `phrase_compound_period` with `chord_snap = 1`: the first sentence of an engine call fixes the
  fitted basic idea; every basic idea and repetition restates it; the continuation states its first half three times
  (two in the continuation unit, one replacing the approach line, which keeps any rest of a longer cadential body);
  each statement moves as a whole by the exact (-12..12, in scale) or scale-step (-3..3) shift with the most strong-beat
  chord tones (exact on ties, then the smaller shift, then down); a fragment never takes the previous fragment's
  pitches. Onsets and durations of later sentences follow the first sentence. Cadence rule and free-note snap unchanged.
- `chord_snap = 0`: unchanged output.
