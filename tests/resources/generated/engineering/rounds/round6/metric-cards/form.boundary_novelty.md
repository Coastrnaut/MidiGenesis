# Metric card: `form.boundary_novelty`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | form |
| kind | descriptor |
| formula | bars 0..B-1, B = min(256, bar of the last pitched onset + 1); material M_b = set of (floor((start - bar start) / (ppq / 4) + 0.5), pitch - lowest pitch starting in bar b) over pitched notes (not drums/percussion, duration > 0) starting in bar b; S(i, j) = \|M_i and M_j\| / \|M_i or M_j\| (Jaccard), 0 when either is empty; E = non-empty bars; N(i) = (S(i-2, i-1) + S(i, i+1)) / 2 - (S(i-2, i) + S(i-2, i+1) + S(i-1, i) + S(i-1, i+1)) / 4 for 2 <= i <= B-2 (curve: formNoveltyCurve); raw = mean N(s) over distinct section start bars s in that range; normalized = (raw + 1) / 2 |
| units | novelty -1..1 |
| scope | section boundaries |
| direction | declared section boundaries coincide more with changes of material |
| unknown when | no section start bar with 2 <= s <= B-2 |
| source | Herremans and Chew 2019 S011, Caplin 1998 S017, Foote 2000 S028, Muller 2021 S029 (MG-266); original symbolic adaptation |

## Validity record

| field | value |
|---|---|
| construct | estimates: declared section boundaries coincide more with changes of material |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: Herremans and Chew 2019 S011, Caplin 1998 S017, Foote 2000 S028, Muller 2021 S029 (MG-266); original symbolic adaptation |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads only differences between pitches (intervals, spans, distinct-pitch counts); transposition adds k to every pitched note | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| time_shift:bars | undeclared | - | 0.0 | doubt: the bar matrix covers bars 0..last pitched onset bar; added or removed empty leading bars enter it as empty material | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: groups notes by bar; a sub-beat shift moves notes near a bar line into the neighbouring bar | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| section_reorder | undeclared | - | 0.0 | doubt: bar self-similarity and section boundaries are recomputed on the reordered bars | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
