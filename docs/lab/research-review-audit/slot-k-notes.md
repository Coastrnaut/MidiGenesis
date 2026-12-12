# Slot K and the E47 pair count: sources and open points

Research, 2026-12-12 EST. Read-only work from stored files. Nothing was sent, built or run except small counting scripts.
Every search left out paths with "holdout" in the name. OUT = `C:/GIT/MidiGenesis-out` (working tree on 2026-12-12).

## Task 2. E47: why 283 pairs and not 288

Plan: 24 songs x 6 fault classes x 2 sizes = 288 pairs. Source of the count: the `status` and `reason` fields in
OUT `rc1/offline/E47-r2/E-47/recorded/call-0002.json` to `call-0025.json` (one file per song).

- 283 pairs have status `scored`. 5 have status `skipped`, all with reason `no_eligible_window`: the song had no place where
  that fault could be planted.
- main-13 (call-0014): leap_insertion, size 2. main-14 (call-0015): leap_insertion, size 2. main-15 (call-0016):
  leap_insertion, size 2, and register_collision, sizes 2 and 8.
- `result.json` agrees: `pairs` is 11, 11 and 9 for these three songs and 12 for the other songs.
- All 24 songs still enter the primary. These three use the mean of fewer pairs. `raw.json`, `steps.json` and `deviations.md`
  do not mention the skipped pairs; `result.md` says "Exclusions: 0", which counts songs, not pairs.
- The same sentence is now in the manuscript table row and in technical report Section 7.1. The technical report's
  "288 pairs" now reads "288 pairs planned, 283 scored".
