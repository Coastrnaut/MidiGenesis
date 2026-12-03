# MG-616 before/after (seed 1, Release CLI, main 01480aaf + MG-612 merge as baseline)

Measured by `measure.py` (lab definitions of docs/lab/songs/fit.py and docs/lab/songs2/melody.py; top note per onset)
from `before.json` (unrepaired corpus) and `after.json` (repaired). Gate = `midigenesis analyze` `hardGatePassed`
(the same `analysis::hardGate` with the default configuration the new test calls). These are symbolic guard
readings; nobody listened. Gate negative oracle: before.json shows lofi, jazz and cinematic failing the gate.

| song | gate before -> after | lead track | span before -> after (MIDI) | stepwise | interval entropy | strong-beat chord tones |
|---|---|---|---|---|---|---|
| pop_bright_window | True -> True | LEAD | 60 (36..96) -> 12 (62..74) | 0.049 -> 0.522 | 0.837 -> 0.689 | 1.0 -> 1.0 |
| pop_bright_window | True -> True | HOOK_LINE | 7 (74..81) -> 7 (74..81) | 0.667 -> 0.667 | 0.368 -> 0.368 | 0.486 -> 0.486 |
| rock_iron_road | True -> True | LEAD | 60 (36..96) -> 12 (64..76) | 0.48 -> 0.406 | 0.595 -> 0.763 | 0.95 -> 0.76 |
| house_night_signal | True -> True | LEAD | 34 (43..77) -> 12 (65..77) | 0.821 -> 0.812 | 0.503 -> 0.539 | 0.48 -> 0.461 |
| lofi_rain_study | False -> True | MELODY | 10 (64..74) -> 10 (64..74) | 0.615 -> 0.615 | 0.494 -> 0.494 | 0.636 -> 0.636 |
| jazz_late_set | False -> True | SAX | 13 (38..51) -> 12 (58..70) | 0.989 -> 0.948 | 0.187 -> 0.444 | 0.891 -> 0.901 |
| jazz_late_set | False -> True | TRUMPET | 60 (36..96) -> 12 (65..77) | 0.718 -> 0.832 | 0.66 -> 0.545 | 0.838 -> 0.887 |
| ambient_tidal_glass | True -> True | GLINT | 58 (37..95) -> 12 (69..81) | 0.538 -> 0.889 | 0.747 -> 0.307 | 0.625 -> 0.292 |
| folk_hill_country | True -> True | WHISTLE | 58 (37..95) -> 12 (74..86) | 0.268 -> 0.681 | 0.848 -> 0.597 | 1.0 -> 1.0 |
| cinematic_northern_gate | False -> True | COUNTER | 19 (51..70) -> 19 (51..70) | 0.667 -> 0.667 | 0.654 -> 0.654 | 0.312 -> 0.312 |
| latin_salt_harbor | True -> True | BRASS | 7 (51..58) -> 7 (51..58) | 0.669 -> 0.669 | 0.505 -> 0.505 | 0.409 -> 0.409 |
| latin_salt_harbor | True -> True | FLUTE | 60 (36..96) -> 12 (67..79) | 0.078 -> 0.903 | 0.507 -> 0.498 | 1.0 -> 0.875 |

Lead-role tracks not changed by the repair (HOOK_LINE, lofi MELODY, cinematic COUNTER, latin BRASS) are themes or
already inside two octaves; their rows show identical values.

## Section detail for the two trill leads

| lead section | before (pitches, stepwise, entropy) | after |
|---|---|---|
| jazz SAX HEAD_A | 4, 0.991, 0.183 (`beam_search_melody`, 38..46) | 5, 0.941, 0.427 (`search_cadence_target`, 58..65) |
| jazz SAX SOLO_1 | 4, 0.991, 0.183 | 8, 0.958, 0.432 |
| jazz SAX HEAD_B | 5, 1.0, 0.156 | 8, 0.964, 0.432 |
| rock LEAD SOLO | 3, 1.0, 0.238 (`beam_search_melody`, 40..43) | 6, 0.503, 0.653 (`motif_interpolation`, 64..74) |

## Limits

- ambient GLINT (`lorenz_melody`, A4..A5): span 58 -> 12 but interval entropy 0.747 -> 0.307 and strong-beat chord
  tones 0.625 -> 0.292; it passes the FR-002a rule (entropy >= 0.3) only narrowly. Kept because the brief asks for
  a chaotic-attractor line and changing the engine would remove that purpose; flagged for listening.
- jazz SAX track stepwise 0.948 is near the 0.95 bound; entropy 0.44 keeps it out of the degenerate rule.
- rock LEAD strong-beat chord tones fell 0.95 -> 0.76 (the old value came from the 3-pitch trill on chord tones).
- Exercise ex11_walking_bass (BASS Bb0..Bb2, MIDI 24) also failed the gate; repaired with F1..F3 (36..53).
