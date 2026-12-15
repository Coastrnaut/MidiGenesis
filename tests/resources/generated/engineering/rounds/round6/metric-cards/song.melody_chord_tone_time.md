# Metric card: `song.melody_chord_tone_time`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | song |
| kind | guard |
| formula | melody tracks = MG-617 melody source (all Lead-role tracks, else theme tracks, else the highest pitched track); chord at an onset = the last chord by start with start <= t < start + duration; chord tones = chord pitch classes plus (root + tension) mod 12 for each planned tension (metadata analysis.tensions); strong beat = bar start, or 2 * ppq after it when the bar's numerator is 4 (fit.py rule); raw = sum(duration of melody notes that are chord tones of the chord at their onset) / sum(duration of melody notes), pooled over the melody tracks (per track: melodyChordFitByTrack, fit.py chord_tone_time) |
| units | share of melody note time 0..1 |
| scope | melody tracks |
| direction | more melody time sits on chord tones (low values warn of a melody that ignores the harmony) |
| unknown when | no chord map, no melody notes, or melody notes without duration |
| source | rules of the research lab prototype 598407af0:docs/lab/songs/fit.py (research EP-4); Temperley 2007 S1120 and Temperley and de Clercq 2013 S1121 for style and section dependence of melody-harmony fit (MG-623); original implementation; a guard, not a quality score |

## Validity record

| field | value |
|---|---|
| construct | estimates: more melody time sits on chord tones (low values warn of a melody that ignores the harmony) |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: rules of the research lab prototype 598407af0:docs/lab/songs/fit.py (research EP-4); Temperley 2007 S1120 and Temperley and de Clercq 2013 S1121 for style and section dependence of melody-harmony fit (MG-623); original implementation; a guard, not a quality score |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | compares pitch classes with the key tonic, scale or chord map; transposition moves notes, key, key changes and chords by the same k | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| time_shift:ticks | invariant | - | 1e-09 | reads pitches, durations, simultaneities or chord overlap only; a sub-beat shift moves every note, control and chord by the same ticks | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| track_reorder | invariant | - | 1e-09 | melody line from track roles and mean pitch, top note per onset; track order enters only as a tie-break between tracks of equal mean pitch | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| section_reorder | invariant | - | 1e-09 | pools per-note fit against the chord sounding at the note; a section's notes and chords move together (engine-free songs) | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
