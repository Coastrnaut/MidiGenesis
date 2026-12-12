# Metric card: `form.structureness_mid`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | literature |
| kind | descriptor |
| formula | as form.structureness_short with segment lengths 5..8 bars and 2l <= N |
| units | fitness 0..1 |
| scope | bars |
| direction | mid-length segments (5-8 bars) repeat more and cover more of the song |
| unknown when | no pitched note, or fewer than 10 bars |
| source | Wu and Yang 2020, The Jazz Transformer on the Front Line, arXiv:2008.01307 (Sec. 5.4, structureness indicator), with the segment fitness of Muller 2021 S029; bar pitch-class profiles replace the audio chroma, original implementation (MG-1250) |

## Validity record

| field | value |
|---|---|
| construct | estimates: mid-length segments (5-8 bars) repeat more and cover more of the song |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: Wu and Yang 2020, The Jazz Transformer on the Front Line, arXiv:2008.01307 (Sec. 5.4, structureness indicator), with the segment fitness of Muller 2021 S029; bar pitch-class profiles replace the audio chroma, original implementation (MG-1250) |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | entropy or count over a pitch or pitch-class histogram; transposition permutes the bins without changing the counts | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | undeclared | - | 0.0 | doubt: the bar matrix covers bars 0..last pitched onset bar; added or removed empty leading bars enter it as empty material | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: groups notes by bar; a sub-beat shift moves notes near a bar line into the neighbouring bar | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | undeclared | - | 0.0 | doubt: bar self-similarity and section boundaries are recomputed on the reordered bars | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
