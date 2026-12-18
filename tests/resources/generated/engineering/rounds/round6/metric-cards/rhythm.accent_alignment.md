# Metric card: `rhythm.accent_alignment`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | baseline.rhythm |
| kind | conformance |
| formula | 0.5 + (mean velocity of on-beat notes - mean velocity of off-beat notes) / 64, clamped (v2, MG-3527: unknown if all notes are on or all off the beat; the legacy 0.5 with confidence 0.2 stays stored) |
| units | ratio 0..1 (normalized; raw = value) |
| scope | song (all tracks) |
| direction | beats louder than off-beats |
| unknown when | fewer than four notes, or onsets only on or only off beats |
| source | round-1 original formula audited by MG-257; field vocabulary MusPy S030 and jSymbolic 2.2 S031 |

## Validity record

| field | value |
|---|---|
| construct | estimates: beats louder than off-beats |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: round-1 original formula audited by MG-257; field vocabulary MusPy S030 and jSymbolic 2.2 S031 |
| known failure modes | X6 misassigned it to the should-drop list (a rhythm metric; docs/lab/paper/deviations.md item 10); not invariant to velocity scaling x0.82 in X6 (13 of 24 pieces moved more than 0.05): velocity scaling moves the value toward 0.5 and changes it by more than 0.05 whenever the on-beat minus off-beat mean velocity gap exceeds 17.8 (MG-1058 relation: does not move away from 0.5); the clamp hides changes once the gap reaches 32; drum tracks are included in both means; in 6/8 the eighth grid has no off-beat notes and gives 0.5 with confidence 0.2 |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads no pitch of a pitched note (timing, velocity, counts, sections, or drum pitches on channel 10, which transposition leaves unchanged) | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| tempo_scale | invariant | - | 1e-09 | reads ticks only, not seconds; MG-287 tested invariance under tempo x1.3 with tolerance 1e-9 (tempo_scale changes only the tempo map) | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| time_shift:ticks | undeclared | - | 0.0 | doubt: reads positions on the beat or sixteenth grid; a sub-beat shift moves notes on and off the grid | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | holds | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |
| section_reorder | invariant | - | 1e-09 | pools per-note positions relative to the bar; sections move by whole bars, so the multiset of positions is unchanged (engine-free songs, one meter) | untested | - |
| velocity_scale | known-change | does not move away from 0.5 | 0.0 | 0.5 + d/64 clamped, d = on-beat minus off-beat mean velocity; MG-287's velocity x0.82 scales each velocity before integer rounding and clamping, so \|d\| does not grow and \|value - 0.5\| does not increase; the value moves by up to 0.18 \|d\| / 64, more than 0.05 once \|d\| > 17.8 (MG-1058, R12 3.5 fixture A1: 0.875 to 0.796875) | fails | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` (sha256 `c0605593cbb89d0c6d7bf69bc852a942c3471f6d9c9f91fa7dc719efea96459f`, entry `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8`) |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
