# E17 exploratory transition variants

Owner decision, 2026-12-06 (EST), given in the PM session: "Add exploratory test". These plans feed an **exploratory,
unregistered and claim-free** secondary of E17. The E17 primary, its registered secondaries and the pinned R6-004
plans (`tests/fixtures/r6/main/songs/`) are unchanged. The rules are in the E17 rows of
`docs/lab/paper/v2/deviation-log.md`.

## What changed

Each `main-NN.mgl` is the R6-004 plan of the same name plus one line, inserted after its last `TRACK` line:

`TRACK TRANSITION { ENGINE <engine>; ROLE LEAD; REGISTER <top-12>..<top> }`

- Engine: the seven pitched transition-category engines in name order (`riser_build`, `tr_dropout`, `tr_energy_ramp`,
  `tr_motif_pickup`, `tr_pivot_bridge`, `tr_register_sweep`, `tr_rhythmic_thinning`), song k takes index
  (k - 1) mod 7. `tr_drum_fill` is left out: MG-766 changes only its velocities, which no seam measure reads.
- Register: 12 semitones, the minimum the transition engines accept, ending at the highest REGISTER top of the
  song's LEAD tracks.
- No SECTIONS clause, so the track plays in every section. ROLE LEAD puts it in the melody line that the seam measures
  read (the top note per onset over all LEAD tracks).
- Nothing else in the plan changes. Each file differs from its source only by that line.

| song | engine | register |
|---|---|---|
| main-01 | riser_build | C5..C6 |
| main-02 | tr_dropout | G4..G5 |
| main-03 | tr_energy_ramp | G4..G5 |
| main-04 | tr_motif_pickup | G4..G5 |
| main-05 | tr_pivot_bridge | A4..A5 |
| main-06 | tr_register_sweep | A4..A5 |
| main-07 | tr_rhythmic_thinning | F4..F5 |
| main-08 | riser_build | F4..F5 |
| main-09 | tr_dropout | D4..D5 |
| main-10 | tr_energy_ramp | E4..E5 |
| main-11 | tr_motif_pickup | B3..B4 |
| main-12 | tr_pivot_bridge | F#4..F#5 |
| main-13 | tr_register_sweep | Bb3..Bb4 |
| main-14 | tr_rhythmic_thinning | E4..E5 |
| main-15 | riser_build | Bb3..Bb4 |
| main-16 | tr_dropout | C4..C5 |
| main-17 | tr_energy_ramp | D4..D5 |
| main-18 | tr_motif_pickup | A4..A5 |
| main-19 | tr_pivot_bridge | A3..A4 |
| main-20 | tr_register_sweep | C5..C6 |
| main-21 | tr_rhythmic_thinning | E4..E5 |
| main-22 | riser_build | F4..F5 |
| main-23 | tr_dropout | F4..F5 |
| main-24 | tr_energy_ramp | F#4..F#5 |

## Checks done (2026-12-06, before any E17 run)

- Every plan was compiled with `midigenesis mgl compile` (main Release build, default engine mode) at seeds 1-5:
  exit 0 on all 120 runs and no `mgl.compile.engine_fallback` warning. So every TRANSITION section was written by its
  named engine, never by a fallback. A planted 5-semitone register was used to confirm that a fallback is printed as a
  warning.
- The runner (MG-785) must repeat the fallback check on the E17 seeds. A song where a fallback occurs is reported and
  left out of this exploratory analysis only.

## Integrity

`manifest.sha256` lists each plan's sha256 (`sha256sum` format). The set hash is the sha256 of `manifest.sha256`.
`.gitattributes` keeps the bytes exact on every checkout.
