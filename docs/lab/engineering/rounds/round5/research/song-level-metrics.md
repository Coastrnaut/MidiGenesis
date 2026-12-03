# Song-level metrics (MG-623)

Design note for the `song` metric family (eight metrics, registry family `song`, `src/analysis/metric_song.cpp`),
research proposal EP-4 (`docs/lab/engineering-plan.md`). The formulas are the registry `formula` fields (generated
catalogue: `docs/metrics/metric-catalog.md`); this note records why each exists, where its rules come from and its
limits.

**Descriptors and guards, not quality scores.** No listening, user research or calibration study was done for this
feature. Advisory ranges are documentation defaults. A guard (new registry kind `guard`) flags a likely problem
against the plan or a harmonic convention; a high value says nothing about how good a song sounds.

## Metrics

| id | kind | what it answers | sources |
|---|---|---|---|
| `song.hook_recurrence` | descriptor | does the opening of the first chorus melody return in later choruses (transposition-invariant)? | S1114, S1115, S1116 |
| `song.hook_distinctiveness` | descriptor | does that hook stay out of verse, bridge and other non-chorus melody? | S1114, S1115, S1116 |
| `song.melody_chord_tone_time` | guard | share of melody time on chord tones (fit.py `chord_tone_time`) | fit.py, S1120, S1121 |
| `song.melody_strong_beat_chord_tones` | guard | share of strong-beat melody notes on chord tones (fit.py rule) | fit.py, S1120, S1121 |
| `song.melody_in_scale_time` | guard | share of melody time in the key scale (fit.py `in_scale_time`) | fit.py, S1120, S1121 |
| `song.melody_fit_section_min` | guard | which section's strong beats fit the chords least, and how much | fit.py, S1121 |
| `song.section_contrast` | descriptor | how much consecutive sections (or 8-bar blocks) differ in density, register and active parts | F6, S1121 |
| `song.energy_curve_fit` | guard | does the measured energy follow the shape of the plan's ENERGY values; which section departs most | EP-4, S1121 |

Sources: S1114 Hooked (Burgoyne et al. 2013), S1115 Van Balen et al. 2015, S1116 Margulis 2013, S1120 Temperley
2007, S1121 Temperley and de Clercq 2013 (all already in `docs/lab/engineering/research/sources.json`; register row MG-623 in
`song-craft-register.md`). Lab evidence: `docs/lab/songs/fit.py`, `docs/lab/songs/TRIAL.md`,
`docs/lab/ai-songwriting-agenda.md` (F6).

## Decisions

- **Fit parity with fit.py.** The product re-implements fit.py's documented rules (chord at onset = last chord by
  start containing it; strong beat = bar start, plus two quarter notes later when the numerator is 4; durations for
  time shares), per track for every pitched non-drum track (`melodyChordFitByTrack`, `analyze` key `melodyChordFit`)
  and pooled over the MG-617 melody tracks for the song metrics. CTest `oracle.song_fit` compiles the eight lab songs
  (seed 1) and compares with fit.py on every run.
- **Style-aware.** Planned tensions (`analysis.tensions`, MG-260) count as chord tones; without them the values equal
  fit.py. Rock melodies depart from the harmony more in verses than in choruses (S1120, S1121), so the per-section
  minimum names the weakest section instead of averaging it away.
- **Real confidence on long pieces.** The probe (`generate --prompt "lofi hip hop" --seed 1`, 160 bars) analysed
  from its `.mid` has no sections and `arrangement.section_contrast` reads unknown with confidence 0 (F6). The song
  contrast falls back to 8-bar blocks and takes its confidence from measured bars and pairs (1.0 at 64 bars and three
  pairs). The frozen baseline metric is unchanged.
- **Hook.** First eight melody notes of the first chorus (at least four); best positional interval match in each
  later chorus (recurrence) and in each non-chorus section (distinctiveness). Interval matching follows the
  corpus-relative view of hook features (S1115) and repetition as a recognition aid (S1114, S1116); no catchiness
  claim.
- **Energy.** Measured section energy averages relative density, mean velocity and the share of parts playing; both
  curves are min-max normalized so the comparison is about shape, and the worst section is named. The baseline
  `longform.energy_arc_fit` (correlation with density) stays.

## Limitations

- fit.py is a lab prototype; parity is with its rules, not with listening or a corpus.
- Advisory ranges are uncalibrated; hook and contrast values have no "right" level.
- Hook metrics need sections of type chorus; imported MIDI without sections gives unknown hook, section-minimum and
  energy metrics (fit and contrast still work).
- 8-bar blocks are a convention of popular forms; through-composed pieces may not segment that way.
