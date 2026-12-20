# Metric card: `texture.pitch_range_overlap`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | coordination |
| kind | descriptor |
| formula | pitched parts (role not drums/percussion) with notes of positive duration; per unordered pair overlap = max(0, min(maxA, maxB) - max(minA, minB)) / (max(maxA, maxB) - min(minA, minB)), 1 when that joint span is 0; raw = mean over pairs; normalized = raw |
| units | semitones / semitones (0..1) |
| scope | pitched part pairs |
| direction | parts share more of the same pitch range |
| unknown when | fewer than two pitched parts with notes |
| source | original implementation; formula from research ruling MG-2051 (2026-12-19) |

## Validity record

| field | value |
|---|---|
| construct | estimates: parts share more of the same pitch range |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: original implementation; formula from research ruling MG-2051 (2026-12-19) |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads only differences between pitches (intervals, spans, distinct-pitch counts); transposition adds k to every pitched note | untested | - |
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
