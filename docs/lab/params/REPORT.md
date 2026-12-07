# Lead-engine parameter sweep inside the four E songs (offline lab, 2026-12-02)

**These are symbolic-metric results, not listening results.** Nobody has listened to any output of this sweep.
"Strong-beat chord tones", "stepwise" and "interval entropy" say whether a line agrees with the chords and how it
moves, not whether it is a good melody. Use the recommendations below to pick what to try, then listen.

No product code was changed. Product fixes are written as proposals at the end.

## Method

- Songs: the four `docs/lab/songs/*_E.mgl` plans (folk 3/4 in G, lofi in F, pop in C, synthwave in A minor). In a
  copy of each plan only the lead track changes: `ENGINE`, `PARAM ...`, `DENSITY` and `REGISTER`.
- Engines: `antecedent_consequent`, `motif_interpolation`, `motif_interval_contraction`, `motif_sequence_up`,
  `phrase_sentence`, `search_cadence_target`, `chord_tone_weighted`; `contour_arch` (snaps strong beats to chord
  tones) as a reference only.
- Knobs: every integer value of each engine's declared parameters (read from `midigenesis catalog ID`), crossed with
  track `DENSITY` 1.0 / 0.75 / 0.5 and three `REGISTER` windows (the plan's two octaves; a one-octave "narrow" window
  a fourth above the plan floor; the two-octave window a fifth higher). Seeds 1-3.
  2,592 runs, then a 96-run follow-up (`refine.py`) on the one engine that came close.
- Measures per run: lead strong-beat chord tones and chord-tone time (`docs/lab/songs/fit.py`; strong beats are 1
  and 3 in 4/4, beat 1 in 3/4), `melody.stepwise_ratio`, `melody.interval_entropy`, `melody.motif_recurrence`,
  `melody.range_usage`, `arrangement.register_collisions` (`midigenesis analyze`), and compile errors.
- Target used here: strong-beat chord tones >= 0.85, stepwise 0.6-0.75, interval entropy >= 0.5, no errors.
- Reproduce: `python -I docs/lab/params/sweep.py` (about 15 min, 4 processes), `python -I docs/lab/params/refine.py`,
  `python -I docs/lab/params/tables.py > tables.md`. Outputs in `C:/GIT/MidiGenesis/out/params-2026-12-02`
  (`runs.jsonl`, `summary.json`, `probes.json`, `tables.md`, `refine/`; gitignored).

## Main finding: parameters cannot fix chord fit, because five of the seven engines never look at the chords

Reading the sources explains the sweep: `antecedent_consequent`, `motif_interpolation`,
`motif_interval_contraction`, `motif_sequence_up` and `phrase_sentence` build a motif in **scale degrees** and place
it from the tonic without consulting the chord under each note (`placeMotif`/`place` in `src/generators`). Their
strong-beat chord-tone share stays near chance for a diatonic line (0.40-0.60) whatever `length` or `unit_bars` is.
`chord_tone_weighted` weights chord tones 4:1 but on a steady eighth-note grid with a nearness bias, so it reaches
only ~0.77 and is very leapy (stepwise ~0.25). Only `search_cadence_target` filters strong beats to chord tones;
it reaches 0.85-0.97.

Defaults (DENSITY 1, plan register, mean of 4 songs x 3 seeds):

| engine (default params) | strong CT | CT time | stepwise | int. entropy | motif rec. | range | collisions |
|---|---|---|---|---|---|---|---|
| antecedent_consequent | 0.58 | 0.51 | 0.53 | 0.72 | 0.97 | 0.54 | 0.23 |
| motif_interpolation (length 5) | 0.57 | 0.49 | 0.76 | 0.56 | 0.93 | 0.53 | 0.21 |
| motif_interval_contraction (length 5) | 0.57 | 0.49 | 0.64 | 0.64 | 0.92 | 0.62 | 0.20 |
| motif_sequence_up (length 5) | 0.56 | 0.47 | 0.50 | 0.75 | 0.91 | 0.79 | 0.22 |
| phrase_sentence (unit_bars 2) | 0.50 | 0.47 | 0.65 | 0.64 | 0.70 | 0.84 | 0.21 |
| search_cadence_target (phrase_bars 2) | 0.87 | 0.60 | 0.92 | 0.49 | 0.80 | 0.88 | 0.21 |
| chord_tone_weighted (no params) | 0.77 | 0.79 | 0.24 | 0.86 | 0.06 | 1.00 | 0.20 |
| *reference: contour_arch (rest 0)* | *1.00* | *0.74* | *0.26* | *0.83* | *0.46* | *1.00* | *0.20* |

Only one configuration family met the whole target: `search_cadence_target` with `PARAM phrase_bars = 4` and
`DENSITY 0.55`-`0.6` (below). No setting of the five chord-blind engines got mean strong-beat chord tones above 0.60.

## Per engine

### search_cadence_target (`phrase_bars` 2..4): the only engine that meets the target, with thinning

- `phrase_bars` matters most for chord fit: 2 -> 0.85, 3 -> 0.91, 4 -> 0.97 strong-beat chord tones (all densities).
  Longer phrases mean fewer half cadences on the dominant degree, which (by source reading, not verified) is placed
  even when the bar's chord is not V; that is why the folk song scores only 0.62-0.82 with `phrase_bars = 2`.
- At DENSITY 1 the line is nearly all steps (0.91-0.94) and interval entropy falls below 0.5 (0.39-0.49): the
  "stepwise noodling" pattern. `DENSITY` is the knob that moves stepwise: 0.5 -> ~0.55, 0.75 -> ~0.85, 1.0 -> ~0.92.
- **Recommended: `ENGINE search_cadence_target; PARAM phrase_bars = 4; DENSITY 0.55`** - mean strong CT 0.95 (every
  song >= 0.92), stepwise 0.67 (folk 0.57, others 0.66-0.73), entropy 0.58, motif recurrence 0.63, range 0.82, no
  errors. `DENSITY 0.6` is the alternative (strong CT 0.92, stepwise 0.74, entropy 0.56; pop and synthwave drift to
  0.78-0.81 stepwise). With `phrase_bars = 2`, `DENSITY 0.65-0.7` meets the mean target too (strong CT 0.86-0.89)
  but the folk song stays at 0.75-0.82.
- Caveat: `DENSITY` drops evenly spaced notes without lengthening the others, so the thinned line has gaps where
  notes were. That may read as phrasing or as holes; only listening can say. Seeds matter little (strong CT
  identical per song for seeds 1-3 at the recommended setting; stepwise within +-0.08).
- **Errors: `phrase_bars = 3` fails deterministically in the 3/4 folk song** (all densities, registers and seeds;
  `search.infeasible ... beam search found no extension at slot 0` in section A1; 27 of 27 runs). 2 and 4 never failed.
- Register changes only range usage (narrow window 0.42 vs 0.80) and collisions; it does not move chord fit.

### antecedent_consequent (no parameters)

- Only track knobs to tune. DENSITY lowers chord fit and stepwise (1.0 -> 0.58 / 0.51; 0.5 -> 0.44 / 0.35).
  Very high motif recurrence (0.97) with entropy 0.72: a strongly repeated phrase pair. Best: defaults
  (DENSITY 1, plan register): strong CT 0.58, stepwise 0.53. Does not reach the target. No errors.

### motif_interpolation (`length` 4..6)

- `length` 6 gives slightly better fit (0.57 vs 0.52-0.53) and entropy (0.68 vs 0.64). DENSITY 1 keeps stepwise in
  band (0.72); thinning makes it leapy (0.22 at 0.5). Best: `PARAM length = 6`, DENSITY 1 -> strong CT 0.60,
  stepwise 0.67-0.76, entropy 0.57-0.59. Chord-fit target not reached. No errors.

### motif_interval_contraction (`length` 4..6)

- `length` 6 lowers fit (0.43 vs 0.51) and raises range; 4 maximises motif recurrence (0.90). Best: `length` 4 or 5,
  DENSITY 1 -> strong CT 0.57, stepwise 0.62-0.65, entropy 0.62-0.67 (stepwise and entropy in band, chord fit not).
  No errors.

### motif_sequence_up (`length` 3..8)

- `length` raises range (0.57 at 3 -> 0.74 at 8) and lowers motif recurrence (0.92 -> 0.71); stepwise stays low
  (0.35-0.41) at every length; fit peaks at 5 (0.52). Best: `length` 7-8, DENSITY 1 -> strong CT 0.48-0.49,
  stepwise 0.54-0.56. Too leapy and chord-blind for the target. No errors.

### phrase_sentence (`unit_bars` 1..4)

- `unit_bars` hardly moves fit (0.50-0.53); 4 raises motif recurrence (0.79 at DENSITY 1 vs 0.70 at 2). DENSITY
  below 1 destroys recurrence (0.21-0.25) because thinning breaks the exact repetition. Best: `PARAM unit_bars = 4`,
  DENSITY 1 -> strong CT 0.54, stepwise 0.61-0.65, entropy 0.66-0.69, range 0.82-0.86. Shape in band, chord fit not.
  No errors.

### chord_tone_weighted (no parameters)

- Best chord-tone *time* of the seven (0.79) but strong CT only 0.77, stepwise 0.24-0.35 and motif recurrence ~0.05:
  an unstructured, leapy line. The narrow register raises stepwise to 0.35. **Do not combine with `DENSITY 0.5`**: it
  keeps every second eighth, i.e. only off-beats, so no lead note falls on a strong beat at all. No errors.

## Parameters that cause errors or are silently changed

| case | result |
|---|---|
| `search_cadence_target` `phrase_bars = 3` in 3/4 (folk) | compile error `search.infeasible`, every seed and register |
| value outside the declared range (e.g. `length = 7` on `motif_interval_contraction`) | rejected by `mgl validate`/`compile` (`mgl.sem.param_range`) |
| unknown parameter (e.g. `PARAM bogus = 1`) | rejected (`mgl.sem.unknown_param`, lists the allowed names) |
| fractional value for an integer parameter (`length = 4.5`, `unit_bars = 1.5`, `phrase_bars = 2.5`) | **accepted**; the engine truncates it (`static_cast<int>`), so 4.5 silently behaves as 4 |
| `DENSITY 0.5` with an eighth-note engine (`chord_tone_weighted`) | no error, but no lead notes on strong beats |

## What this means for an AI writing a lead

1. If strong-beat chord agreement matters (it usually does for a singable tune), use `search_cadence_target` with
   `phrase_bars = 4` and `DENSITY 0.55`-`0.6`, or write the THEME itself (the AI-written themes in docs/lab/songs
   reach ~1.0). Avoid `phrase_bars = 3` in 3/4.
2. The motif and phrase engines give structure (motif recurrence 0.7-0.97) but not chord fit, and no parameter
   changes that. Use them over static harmony or as a draft to correct (see P1).
3. `DENSITY` is the strongest general knob for stepwise vs leapy motion; `REGISTER` mainly changes range usage and
   collisions; engine parameters mostly change motif recurrence and range.

## Proposals (not implemented; product changes need the normal feature workflow)

- P1 Chord-aware placement option for motif/phrase engines: after placing a degree, move strong-beat notes to the
  nearest chord tone (as `contour_*` already does), keeping contour. Expected to lift the five chord-blind engines
  toward 0.9 strong CT while keeping motif recurrence; needs a fixture-hash version bump.
- P2 `search_cadence_target`: choose the half-cadence pitch from the bar's chord (dominant only when the chord
  contains it), and fix the 3/4 `phrase_bars = 3` infeasibility (fall back or relax the step-in rule).
- P3 A `DENSITY` thinning mode that lengthens kept notes instead of leaving gaps, so density can tune stepwise
  motion without holes.
- P4 Reject or round fractional values for integer engine parameters at validation instead of truncating silently.
- P5 Warn when `DENSITY` would leave a lead with no notes on strong beats.

> 2026-12-05: `out/params-2026-12-02/` was deleted by owner decision (disk cleanup). The committed tables and numbers
> stand; `sweep.py` and `refine.py` regenerate the outputs (new runs keep every song under `out/experiments/`, RP-185).
