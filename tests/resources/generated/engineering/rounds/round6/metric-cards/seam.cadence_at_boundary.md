# Metric card: `seam.cadence_at_boundary`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | seam |
| kind | descriptor |
| formula | per boundary B: 1 when the MG-753 realised-notes cadence checker (theory v1, MG-736 notes_only key) finds an authentic or half cadence (PAC, IAC or HC) at the phrase end of the section that ends at B, 0 for PC, DC or none; unknown with the checker's not-applicable reason; boundaries = distinct section start ticks after tick 0; song raw = mean over the boundaries where it is defined (frozen contract docs/lab/engineering/rounds/round6/contracts/seam-metrics.md) |
| units | share of boundaries |
| scope | song (section boundaries) |
| direction | more section ends close with an authentic or half cadence (realised notes) |
| unknown when | no section boundary (no_boundary) or no boundary where the value is defined (no_defined_boundary) |
| source | boundary conventions cited for paper reason C02-R3 (docs/lab/paper/assertionoutline.md: Dai, Zhang and Dannenberg 2020; Dai, Yu and Dannenberg 2022; van Kranenburg and Karsdorp 2020; not in the engineering register); cadence from the MG-753 realised-notes checker (frozen theory definitions section 11); original implementation (MG-756); descriptors, not quality scores |

## Validity record

| field | value |
|---|---|
| construct | estimates: more section ends close with an authentic or half cadence (realised notes) |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: boundary conventions cited for paper reason C02-R3 (docs/lab/paper/assertionoutline.md: Dai, Zhang and Dannenberg 2020; Dai, Yu and Dannenberg 2022; van Kranenburg and Karsdorp 2020; not in the engineering register); cadence from the MG-753 realised-notes checker (frozen theory definitions section 11); original implementation (MG-756); descriptors, not quality scores |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | compares pitch classes with the key tonic, scale or chord map; transposition moves notes, key, key changes and chords by the same k | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: counts notes starting inside each section; section bounds are bars and do not move with a sub-beat shift | untested | - |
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
