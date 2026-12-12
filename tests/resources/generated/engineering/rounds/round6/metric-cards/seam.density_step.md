# Metric card: `seam.density_step`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | seam |
| kind | descriptor |
| formula | per boundary B: abs(a - b) / max(a, b), b and a = note onsets of all tracks per quarter note in the bar holding B - 1 and in the bar holding B; boundaries = distinct section start ticks after tick 0; song raw = mean over the boundaries where it is defined (frozen contract docs/lab/engineering/rounds/round6/contracts/seam-metrics.md) |
| units | ratio 0..1 |
| scope | song (section boundaries) |
| direction | a larger change of onset density across the boundary (descriptor; no sourced target band) |
| unknown when | no section boundary (no_boundary) or no boundary where the value is defined (no_defined_boundary) |
| source | boundary conventions cited for paper reason C02-R3 (docs/lab/paper/assertionoutline.md: Dai, Zhang and Dannenberg 2020; Dai, Yu and Dannenberg 2022; van Kranenburg and Karsdorp 2020; not in the engineering register); cadence from the MG-753 realised-notes checker (frozen theory definitions section 11); original implementation (MG-756); descriptors, not quality scores |

## Validity record

| field | value |
|---|---|
| construct | estimates: a larger change of onset density across the boundary (descriptor; no sourced target band) |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: boundary conventions cited for paper reason C02-R3 (docs/lab/paper/assertionoutline.md: Dai, Zhang and Dannenberg 2020; Dai, Yu and Dannenberg 2022; van Kranenburg and Karsdorp 2020; not in the engineering register); cadence from the MG-753 realised-notes checker (frozen theory definitions section 11); original implementation (MG-756); descriptors, not quality scores |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads no pitch of a pitched note (timing, velocity, counts, sections, or drum pitches on channel 10, which transposition leaves unchanged) | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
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
