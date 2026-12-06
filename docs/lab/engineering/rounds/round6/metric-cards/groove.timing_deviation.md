# Metric card: `groove.timing_deviation`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | groove |
| kind | descriptor |
| formula | parts = tracks with notes of positive duration (track order); tol = ppq / 8 ticks (a thirty-second note, inclusive); for part pairs i < j, each distinct onset of i is paired with the nearest onset of j within tol (earlier on ties); raw = mean abs(time(a) - time(b)) in milliseconds from the tempo map; normalized = min(1, raw / 30) |
| units | milliseconds |
| scope | part pairs |
| direction | near-simultaneous onsets of different parts are further apart in time (looser or laid-back feel) |
| unknown when | no pair of near-coincident onsets in different parts |
| source | Witek et al. 2014 S020, Janata et al. 2012 S025 (MG-264); original implementation, no groove or pleasure claim |

## Validity record

| field | value |
|---|---|
| construct | estimates: near-simultaneous onsets of different parts are further apart in time (looser or laid-back feel) |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: Witek et al. 2014 S020, Janata et al. 2012 S025 (MG-264); original implementation, no groove or pleasure claim |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads no pitch of a pitched note (timing, velocity, counts, sections, or drum pitches on channel 10, which transposition leaves unchanged) | untested | - |
| tempo_scale | equivariant | x 1/f | 0.0 | milliseconds between paired onsets scale by 1/f when every tempo of the tempo map is scaled by f | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: with tempo changes, onsets move relative to the unshifted tempo map, so paired times in seconds may change | untested | - |
| track_reorder | undeclared | - | 0.0 | doubt: pairs each onset of the earlier track with the nearest onset of the later one, so swapping tracks may change the pairing | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | undeclared | - | 0.0 | doubt: notes sustaining across a section boundary sound against different material after reordering | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
