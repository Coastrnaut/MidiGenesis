# Research: MG-249 Transition generation

The seven devices are general practice for leading into a new section: a pivot chord shared by both harmonies,
thinning the rhythm, an anacrusis built from the opening motif, a drum fill on the toms, a break where the upper
texture drops out, a scale sweep to the register edge and a build of density and loudness. All rules, constants and
the implementation are original; no fill, pattern or passage is copied. No new source was needed; the existing
register entry for MG-249 is used.

## Sources (register; feature map MG-249: S060)

| Id | Source | Used for |
|---|---|---|
| S060 | McAdams, Goodchild, Soden (2022) (existing) | context: segmental grouping effects at section boundaries; here every transition is confined to an exact window ending at the boundary |

General MIDI percussion key numbers (36 bass drum, 38 snare, 42 closed hi-hat, 41-50 toms) follow the project's
existing drum strategies; the register notes for S086 record that the GM tables are independently maintained.

## Decisions

1. **Window parameter** `window_bars` (integer 1-4, default 1) so the exact window is user-visible; at least one body bar.
2. **Body** shared by the melodic strategies (seeded legato line) so window rules, not bodies, distinguish strategies.
3. **Pivot** among diatonic triads sharing a pitch class with the chord before the window and the arrival chord.
4. **Pickup** keeps the motif's durations and rank steps and ends a rank away from the arrival root.
5. **Fill** on quarter-beat slots with toms descending in six equal segments and rising velocity.
6. **Comparators**: `riser_build`, `pc_phrase_boundary_fills`, `pc_tom_fill`, `ne_controlled_release`, `rg_alternating_density`, `ot_sparse_to_dense`.

## Musically meaningful vs arbitrary (honest assessment)

| Strategy | Meaningful aspect | Arbitrary choices |
|---|---|---|
| Pivot bridge | harmony shared by both sides of the boundary | triad set, uniform voicing |
| Rhythmic thinning | slowing surface rhythm into the boundary | doubling gap sequence |
| Motif pickup | anacrusis recalling the opening into the next downbeat | k <= 4, approach by step |
| Drum fill | tom fill descending into the boundary | six-segment mapping, velocity ramp |
| Dropout | upper texture breaks, foundation continues | half-register split |
| Register sweep | stepwise run to the register edge | direction choice, first-note padding |
| Energy ramp | denser, louder, rising build | quarter-beat grid, velocity formula |

No claim about perceived tension or expectation; no listening evaluation was run.

## Provenance and licence

Original implementation, MIT; nothing copied.
