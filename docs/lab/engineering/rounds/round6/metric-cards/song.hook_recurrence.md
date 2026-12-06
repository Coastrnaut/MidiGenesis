# Metric card: `song.hook_recurrence`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | song |
| kind | descriptor |
| formula | melody line = MG-617 whole-song line (top note per onset); choruses = sections whose type is chorus (case-insensitive), start order; hook H = intervals of the first min(8, n) melody notes of the first chorus (n >= 4); match(S) = max over windows of S's interval sequence of (positions j with S[i + j] == H[j]) / \|H\| (a sequence shorter than H is compared at offset 0); raw = mean match over the later choruses |
| units | share of hook interval positions 0..1 |
| scope | chorus sections |
| direction | the chorus hook returns more exactly (transpositions included) in later choruses |
| unknown when | no chorus section, first chorus melody shorter than four notes, or fewer than two choruses |
| source | Hooked, Burgoyne et al. 2013 S1114; Van Balen et al. 2015 S1115; Margulis 2013 S1116 (MG-623, research EP-4); original symbolic implementation; a descriptor, not a quality score |

## Validity record

| field | value |
|---|---|
| construct | estimates: the chorus hook returns more exactly (transpositions included) in later choruses |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: Hooked, Burgoyne et al. 2013 S1114; Van Balen et al. 2015 S1115; Margulis 2013 S1116 (MG-623, research EP-4); original symbolic implementation; a descriptor, not a quality score |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads only differences between pitches (intervals, spans, distinct-pitch counts); transposition adds k to every pitched note | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: counts notes starting inside each section; section bounds are bars and do not move with a sub-beat shift | untested | - |
| track_reorder | invariant | - | 1e-09 | melody line from track roles and mean pitch, top note per onset; track order enters only as a tie-break between tracks of equal mean pitch | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | undeclared | - | 0.0 | doubt: compares consecutive sections or the first section of a type; reordering changes which sections are compared | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
