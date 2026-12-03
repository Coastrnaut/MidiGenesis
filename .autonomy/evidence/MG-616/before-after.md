# MG-616 before/after (seed 1, Release CLI)

Before = unrepaired corpus (main 01480aaf); after = repaired corpus on this branch (main with MG-612, MG-614, MG-615 and
MG-619 merged). Measured by `measure.py` (lab definitions of docs/lab/songs/fit.py and docs/lab/songs2/melody.py; top
note per onset). Gate = `midigenesis analyze` `hardGatePassed` (the same `analysis::hardGate`, default configuration,
the new test calls). Symbolic guard readings only; nobody listened. Gate negative oracle: before.json shows lofi, jazz
and cinematic failing the gate.

## Leads

| song | gate before -> after | lead track | span before -> after (MIDI) | stepwise | interval entropy | strong-beat chord tones |
|---|---|---|---|---|---|---|
| pop_bright_window | True -> True | LEAD | 60 (36..96) -> 12 (62..74) | 0.049 -> 0.522 | 0.837 -> 0.689 | 1.0 -> 1.0 |
| pop_bright_window | True -> True | HOOK_LINE | 7 (74..81) -> 7 (74..81) | 0.667 -> 0.667 | 0.368 -> 0.368 | 0.486 -> 0.486 |
| rock_iron_road | True -> True | LEAD | 60 (36..96) -> 12 (64..76) | 0.48 -> 0.406 | 0.595 -> 0.763 | 0.95 -> 0.76 |
| house_night_signal | True -> True | LEAD | 34 (43..77) -> 12 (65..77) | 0.821 -> 0.812 | 0.503 -> 0.539 | 0.48 -> 0.461 |
| lofi_rain_study | False -> True | MELODY | 10 (64..74) -> 10 (64..74) | 0.615 -> 0.615 | 0.494 -> 0.494 | 0.636 -> 0.636 |
| jazz_late_set | False -> True | SAX | 13 (38..51) -> 10 (62..72) | 0.989 -> 0.884 | 0.187 -> 0.525 | 0.891 -> 0.901 |
| jazz_late_set | False -> True | TRUMPET | 60 (36..96) -> 12 (65..77) | 0.718 -> 0.832 | 0.66 -> 0.545 | 0.838 -> 0.887 |
| ambient_tidal_glass | True -> True | GLINT | 58 (37..95) -> 12 (69..81) | 0.538 -> 0.889 | 0.747 -> 0.307 | 0.625 -> 0.292 |
| folk_hill_country | True -> True | WHISTLE | 58 (37..95) -> 12 (74..86) | 0.268 -> 0.681 | 0.848 -> 0.597 | 1.0 -> 1.0 |
| cinematic_northern_gate | False -> True | COUNTER | 19 (51..70) -> 16 (63..79) | 0.667 -> 0.708 | 0.654 -> 0.609 | 0.312 -> 0.344 |
| latin_salt_harbor | True -> True | BRASS | 7 (51..58) -> 7 (51..58) | 0.669 -> 0.669 | 0.505 -> 0.505 | 0.409 -> 0.409 |
| latin_salt_harbor | True -> True | FLUTE | 60 (36..96) -> 7 (74..81) | 0.078 -> 0.871 | 0.507 -> 0.508 | 1.0 -> 0.875 |

Unchanged leads (HOOK_LINE, lofi MELODY, latin BRASS) are themes or already within two octaves.

## Section detail for the two trill leads

| lead section | before (pitches, stepwise, entropy) | after |
|---|---|---|
| jazz SAX HEAD_A | 4, 0.991, 0.183 (`beam_search_melody`, 38..46) | 7, 0.876, 0.516 (`search_cadence_target`, D4..D5) |
| jazz SAX SOLO_1 | 4, 0.991, 0.183 | 7, 0.888, 0.515 |
| jazz SAX HEAD_B | 5, 1.0, 0.156 | 7, 0.905, 0.493 |
| rock LEAD SOLO | 3, 1.0, 0.238 (`beam_search_melody`, 40..43) | 6, 0.503, 0.653 (`motif_interpolation`, E4..E5) |

## Whole-mix register collisions (docs/lab/songs2/collide.py, share of notes within 2 semitones of a simultaneous note)

| song | register collisions before | after |
|---|---|---|
| ambient_tidal_glass | (0.35) | (0.34) |
| cinematic_northern_gate | (0.25) | (0.23) |
| folk_hill_country | (0.13) | (0.03) |
| house_night_signal | (0.43) | (0.32) |
| jazz_late_set | (0.10) | (0.13) |
| latin_salt_harbor | (0.09) | (0.08) |
| lofi_rain_study | (0.08) | (0.06) |
| pop_bright_window | (0.19) | (0.15) |
| rock_iron_road | (0.04) | (0.01) |

The accompaniment REGISTERs were chosen after the MG-619 lint landed (every melodic engine track gets a band; one
sustained harmony part per band) and tuned with `collsweep.py` so the leads that moved into the middle register do not
sit on the comping parts (first try: jazz 0.30, latin 0.17, rock 0.06; final registers above).

## Lint (`mgl validate --lint`, lint-before.txt -> lint-after.txt)

- Before: 47 warnings over the 21 plans (35 on the songs, 12 on the exercises; ex11 had 1).
- After: the nine songs and ex11 report no register, band, range or channel finding. 19 `lint.theme.*` warnings remain
  on four songs whose written themes MG-616 keeps: pop HOOK (bar_sum, 2 strong_beat_chord), cinematic CALL (bar_sum,
  barline_crossing, 5 strong_beat_chord), folk TUNE (bar_sum, 3 strong_beat_chord), lofi LINE (2 section_length,
  loop_length, 2 strong_beat_chord). Fixing them means rewriting the melodies (out of scope by the clarification) or
  harmony-following themes (MG-620).
- The other eleven exercises keep 11 findings (9 register.missing, ex07 bar_sum and barline_crossing); not repaired.

## Limits

- ambient GLINT (`lorenz_melody`, A4..A5): span 58 -> 12 but interval entropy 0.747 -> 0.307 and strong-beat chord
  tones 0.625 -> 0.292; it passes the FR-002a rule (entropy >= 0.3) only narrowly; kept because the brief asks for a
  chaotic-attractor line; flagged for listening.
- jazz collisions rose 0.10 -> 0.13 (the SAX moved from the bass register into the horn register next to the piano).
- rock LEAD strong-beat chord tones fell 0.95 -> 0.76 (the old value came from the 3-pitch trill on chord tones).
- Exercise ex11_walking_bass (BASS Bb0..Bb2, MIDI 24) also failed the gate; repaired with F1..F3.
