# Metric card: `rhythm.duration_entropy`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | rhythm.ext |
| kind | descriptor |
| formula | note durations of all notes (duration > 0) in sixteenths, floor(d / sixteenth + 0.5) clamped to 1..64; raw = H bits; normalized = raw / log2(64) |
| units | bits |
| scope | song (all tracks) |
| direction | more varied note durations |
| unknown when | no notes |
| source | Longuet-Higgins and Lee 1984 S019, Witek et al. 2014 S020, Gomez et al. 2005 S022, Fitch and Rosenfeld 2007 S023 (MG-263); original implementation |

## Validity record

| field | value |
|---|---|
| construct | estimates: more varied note durations |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: Longuet-Higgins and Lee 1984 S019, Witek et al. 2014 S020, Gomez et al. 2005 S022, Fitch and Rosenfeld 2007 S023 (MG-263); original implementation |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads no pitch of a pitched note (timing, velocity, counts, sections, or drum pitches on channel 10, which transposition leaves unchanged) | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | invariant | - | 1e-09 | reads pitches, durations, simultaneities or chord overlap only; a sub-beat shift moves every note, control and chord by the same ticks | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | invariant | - | 1e-09 | pools per-note pitch, duration or velocity values over the song; reordering sections moves notes by whole bars without changing that multiset (engine-free songs) | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
