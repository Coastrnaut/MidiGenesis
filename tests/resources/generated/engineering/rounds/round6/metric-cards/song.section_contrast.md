# Metric card: `song.section_contrast`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | song |
| kind | descriptor |
| formula | segments = declared sections (at least two, start-bar order), else consecutive 8-bar blocks from bar 0 to the bar of the last onset (trailing block kept from 4 bars; none below 16 bars); per segment with onsets: d = onsets (all tracks) / bars, p = mean pitch of pitched onsets, a = tracks with an onset; D(X, Y) = mean of \|dX - dY\| / max(dX, dY), min(1, \|pX - pY\| / 12) (when both have pitched onsets) and \|aX - aY\| / max(aX, aY); raw = mean D over consecutive segments with onsets |
| units | contrast 0..1 |
| scope | section or 8-bar block |
| direction | consecutive sections differ more in density, register and number of active parts |
| unknown when | fewer than two segments with onsets (no declared sections and fewer than 16 bars, or silent) |
| source | research finding F6 (598407af0:docs/lab/ai-songwriting-agenda.md: confidence 0 on a 160-bar piece) and EP-4; section-level differences in rock songs, Temperley and de Clercq 2013 S1121 (MG-623); original implementation; a descriptor, not a quality score |

## Validity record

| field | value |
|---|---|
| construct | estimates: consecutive sections differ more in density, register and number of active parts |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: research finding F6 (598407af0:docs/lab/ai-songwriting-agenda.md: confidence 0 on a 160-bar piece) and EP-4; section-level differences in rock songs, Temperley and de Clercq 2013 S1121 (MG-623); original implementation; a descriptor, not a quality score |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads only differences between pitches (intervals, spans, distinct-pitch counts); transposition adds k to every pitched note | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| time_shift:bars | undeclared | - | 0.0 | doubt: without two declared sections the 8-bar blocks start at bar 0, so a shift that is not a multiple of 8 bars regroups the bars | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: counts notes starting inside each section; section bounds are bars and do not move with a sub-beat shift | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| section_reorder | undeclared | - | 0.0 | doubt: compares consecutive sections or the first section of a type; reordering changes which sections are compared | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
