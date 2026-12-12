# Metric card: `texture.density_arc`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | texture |
| kind | descriptor |
| formula | density_i = onsets (all tracks, duration > 0) in bar i / (ticksPerBar(i) / ppq) for bars 0..B-1, B = bar of the last onset + 1 (curve: textureDensityCurve); raw = Pearson(density_i, sin(pi (i + 0.5) / B)); normalized = (raw + 1) / 2 |
| units | correlation -1..1 |
| scope | song (bars) |
| direction | note density peaks in the middle of the piece (negative: dips in the middle) |
| unknown when | fewer than three bars, or no density variation |
| source | MusPy S030, jSymbolic 2.2 S031, Huron 1989 S061 (MG-265); original implementation |

## Validity record

| field | value |
|---|---|
| construct | estimates: note density peaks in the middle of the piece (negative: dips in the middle) |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: MusPy S030, jSymbolic 2.2 S031, Huron 1989 S061 (MG-265); original implementation |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads no pitch of a pitched note (timing, velocity, counts, sections, or drum pitches on channel 10, which transposition leaves unchanged) | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | undeclared | - | 0.0 | doubt: the sine reference spans bars 0..last onset bar, so leading empty bars shift the arc phase | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: groups notes by bar; a sub-beat shift moves notes near a bar line into the neighbouring bar | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | undeclared | - | 0.0 | doubt: reads note, chord or bar sequences across section boundaries; boundaries meet different material after reordering | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
