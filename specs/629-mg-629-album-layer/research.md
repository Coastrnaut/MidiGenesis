# Research: Album layer (MG-629)

## R1 Energy definition and margin

- Decision: per-track readings are bar-weighted plan ENERGY (sections without ENERGY count 0.5, as P0 `build.py`),
  notes per second (all notes of all tracks, drums included, over the song length in seconds) and mean velocity.
  Combined energy = mean of the available components among plan energy, min(notes per second / 32, 1) and mean
  velocity / 127. Margin 0.05 (absolute, on the combined energy) for "opener strongest" and "closer not the weakest".
- Rationale: acceptance text names the three readings (EP-8, P0 section 5 item 5). P0's densest tracks were 22.6 and
  22.4 notes/s, so 32 notes/s keeps realistic values below the cap. The margin resolves the P0 conflict between
  "opener strongest" and "tempo peaks mid-album": a 124 BPM middle track that is slightly denser than the opener no
  longer forces thinning. 0.05 on the combined value equals about 4.8 notes/s alone, larger than the P0 gap.
- Alternatives: per-component rules (P0 style; three separate rules multiply conflicts); album-relative min-max
  normalization (rejected: a track's energy would change when another track is added).

## R2 Arc template `classic-v1`

- Decision: rules opener_strongest, energy_alternates (raw sign, each interior step), tempo_peak_interior (strict),
  closer_calmer (strict), closer_not_weakest (margin), neighbours_distinct (key, tempo and form), plus order-independent
  album findings tempo_in_band and key_in_set. Slots by position: opener, down, up, down, ..., closer.
- Rationale: production-strategy 4.2/4.4; S1111 (open strong, alternate energy), S1112 (tempo inverted U, opener the
  most agreed position, no key pattern, so key flow is only a tie-break).
- Alternatives: a hard key rule (rejected by S1112), weighting rules (unnecessary: count of violations is clear).

## R3 Sequencing search

- Decision: exhaustive over all permutations for <= 8 tracks; above 8 a deterministic best-improvement pairwise swap
  search from the constructive order (opener = strongest, closer = calmest other, remainder alternating). Objective
  lexicographic: (order-dependent violations, key flow distance, input-order rank of the permutation).
- Rationale: 8! = 40320 cheap evaluations; deterministic tie-break by input order.

## R4 Key flow

- Decision: map each key to its signature on the circle of fifths via its relative major (minor +3 semitones, dorian
  +10, phrygian +8, lydian +7, mixolydian +5, locrian +1); distance = shortest steps around the 12-step circle; key
  flow = sum over neighbours.

## R5 Persistence

- Decision: append-only events `album.committed`, subject = workspace id, payload
  `{schema:"mg.album.revision/1", number, base, hash, author, reason, album}`; head = fold, verified (consecutive
  numbers, base chain, hash = SHA-256 of canonical album bytes, canonical re-encoding equal). Token `a<number>-<hash>`.
- Rationale: no migration (pinned schema files), atomic with song commits via the MG-561 transaction hook, included
  in backups and archives like every event.
- Alternatives: new table (migration); blob of kind brief (semantic misuse); album as a separate workspace (no shared
  track branches).

## R6 Fixture

- The 4 P0 plans `docs/lab/ep-pilot/01_ignition.mgl` .. `04_first_light.mgl` (research session's original material,
  2026-12-02) are copied unchanged into `tests/fixtures/album/` so tests do not depend on research files that may move.
  Bible values from `docs/lab/ep-pilot/BIBLE.md`.
- Oracle for sequencing: P0 plan energies 0.82/0.47/0.78/0.52 and tempos 116/92/124/84; the P0 order (1,2,3,4)
  satisfies every rule; the expected sequenced order is computed by hand in the test from the readings.
