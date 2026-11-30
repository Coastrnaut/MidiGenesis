# Research: MG-265 Texture descriptors

| Requested | Closest existing metric | Decision |
|---|---|---|
| polyphony mean | `arrangement.polyphony` (beat samples incl. silence, / 8) | `texture.polyphony_mean`: exact time-weighted distinct sounding pitches while something sounds |
| polyphony variance | none | `texture.polyphony_variance`: time-weighted population variance of the same count |
| empty beat rate | none (`rhythm.density_consistency` counts onsets per bar) | `texture.empty_beat_rate`: beats in which nothing sounds / beats |
| sustained overlap | none | `texture.sustained_overlap`: share of pitched onset times entering over a held note |
| register occupancy | `pitch.range_semitones` (whole-piece extent) | `texture.register_occupancy`: time-weighted distinct octave bands sounding together |
| active track count variance | `arrangement.density_balance`, `arrangement.instrumentation_coverage` | `texture.active_track_variance`: population variance over beats of tracks sounding |
| density arc | `arrangement.section_contrast` (order-free CV), `longform.energy_arc_fit` (vs planned energy) | `texture.density_arc`: Pearson(per-bar onsets per quarter, sin(pi(i+0.5)/B)) + exposed curve |

## Sources (register IDs)

- **S030 MusPy (Dong et al. 2020)** - metric documentation lists polyphony (mean pitches sounding over
  active time steps) and empty-beat rate. Decision: same concepts, own definitions in exact ticks (not a
  piano-roll resolution), unknown instead of NaN; MIT software, no code copied. Limitation: not perceptually
  validated.
- **S031 jSymbolic 2.2 (McKay et al. 2018)** - texture features (e.g. average number of independent voices,
  variability of voice count) used only as a coverage checklist; GPLv3, no code consulted.
- **S061 Huron 1989** - voice-counting errors rise above about three concurrent homogeneous voices (secondary
  report). Decision: recorded as a limitation; polyphony mean is a count of sounding pitches, never a
  perceived-voice count.

Primary-literature limitation: none of these validate any texture value as better; the family is purely
descriptive (spec US3) and style ranges are uncalibrated conventions (MG-273 calibrates).

## Decisions

- **Distinct pitches, active time** - unisons doubled across tracks are one pitch (piano-roll convention of
  S030); silence excluded so polyphony describes playing passages; silence is reported separately by the
  empty beat rate.
- **Sustained overlap at onsets** - counting onset times entering over a strictly earlier sounding note
  separates "pad under melody" from "block chords" (both polyphonic). Alternative "overlapped share of note
  time" rejected: it is nearly a monotone function of polyphony.
- **Octave band = pitch div 12** - simple, transposition by octaves is exact; B/C straddling limitation
  documented. Alternative (pitch range per segment) rejected: it is dominated by single outliers.
- **Beat walk** - beat = denominator note from the meter map (same as `TimeMap::ticksPerBeat`), cap 65,536
  beats (> 4.5 hours at 240 BPM).
- **Density arc** - a single arch template keeps the descriptor one number with sign; the per-bar curve is
  exposed (`textureDensityCurve`) for richer shapes (MG-266 handles form).
- **Normalization** - polyphony (raw-1)/7, register (raw-1)/4, variances /4, correlation (r+1)/2.

## Worked values (independent arithmetic)

Polyphonic fixture (pad 48/52/55 whole bar 0; lead 72, 74, 76, 77 quarters in bar 0; lead 72 at bar 2
beat 1): polyphony mean (4 x 1920 + 1 x 480) / 2400 = 3.4; variance 3456 / 2400 = 1.44; register
(2 x 1920 + 480) / 2400 = 1.8; sustained overlap 3/5; empty beats 4/9; active tracks variance 8/9;
density arc r = -0.6099942813304187 (densities 1.75, 0, 0.25). Arch control: densities 1,2,4,2,1 quarters
per bar /4 -> r = 0.8859053438189312, valley order 4,2,1,1,2 (same multiset) -> r = -0.7634762363846711.
