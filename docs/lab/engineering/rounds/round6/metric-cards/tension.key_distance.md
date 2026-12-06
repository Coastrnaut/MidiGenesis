# Metric card: `tension.key_distance`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | tension |
| kind | descriptor |
| formula | windows = bars of the meter map with sounding pitched notes; pitch classes weighted by overlap time, placed on the unit circle of fifths (angle 2pi((7pc) mod 12)/12); c = weighted centroid; raw = mean \|c - k\| over windows, k = centroid of the tonic triad of the key in effect at the bar (minor third for minor, aeolian, harmonic_minor, melodic_minor, dorian, phrygian, locrian); normalized = raw / 2 |
| units | circle-of-fifths distance (0..2) |
| scope | bar windows x key map |
| direction | tonal centre further from the local tonic triad (tonal tension proxy component, tensile-strain concept) |
| unknown when | no bar with sounding pitched notes |
| source | Lerdahl and Krumhansl 2007 S007, Lerdahl 2001 S008, Farbood 2012 S009, Herremans and Chew 2016 S010, Chew 2014 S012 (MG-262); original proxy, no perception claim |

## Validity record

| field | value |
|---|---|
| construct | estimates: tonal centre further from the local tonic triad (tonal tension proxy component, tensile-strain concept) |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: Lerdahl and Krumhansl 2007 S007, Lerdahl 2001 S008, Farbood 2012 S009, Herremans and Chew 2016 S010, Chew 2014 S012 (MG-262); original proxy, no perception claim |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | circle-of-fifths positions rotate together with the key under transposition; dispersion and centroid distances are rotation-invariant | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: groups notes by bar; a sub-beat shift moves notes near a bar line into the neighbouring bar | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | undeclared | - | 0.0 | doubt: key changes may not move with the reordered sections | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
