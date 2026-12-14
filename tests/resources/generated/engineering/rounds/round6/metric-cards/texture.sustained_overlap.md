# Metric card: `texture.sustained_overlap`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | texture |
| kind | descriptor |
| formula | distinct onset ticks t of pitched notes (duration > 0); raw = onset ticks at which a pitched note with start < t < start + duration sounds / onset ticks |
| units | share of onset times |
| scope | song (pitched onset times) |
| direction | more notes enter while an earlier note is still held (pad or pedal under moving parts) |
| unknown when | fewer than two distinct pitched onset ticks |
| source | MusPy S030, jSymbolic 2.2 S031, Huron 1989 S061 (MG-265); original implementation |

## Validity record

| field | value |
|---|---|
| construct | estimates: more notes enter while an earlier note is still held (pad or pedal under moving parts) |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: MusPy S030, jSymbolic 2.2 S031, Huron 1989 S061 (MG-265); original implementation |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads no pitch of a pitched note (timing, velocity, counts, sections, or drum pitches on channel 10, which transposition leaves unchanged) | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| time_shift:ticks | invariant | - | 1e-09 | reads pitches, durations, simultaneities or chord overlap only; a sub-beat shift moves every note, control and chord by the same ticks | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| section_reorder | undeclared | - | 0.0 | doubt: notes sustaining across a section boundary sound against different material after reordering | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
