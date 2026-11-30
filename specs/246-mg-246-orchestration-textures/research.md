# Research: MG-246 Orchestration textures

The six textures are general orchestration practice (stratified registers, octave doubling, passing a line between
colours, antiphonal choirs, gradual layering, a foregrounded melody over accompaniment). Every rule, constant and
implementation here is original. No new source was needed; existing register entries for MG-246 are used.

## Sources (register; feature map MG-246: S048, S060, S061)

| Id | Source | Used for |
|---|---|---|
| S060 | McAdams, Goodchild, Soden (2022), taxonomy of orchestral grouping effects (existing) | register decision followed: stratification gives non-overlapping registers (register partition, sparse-to-dense bands); segmental contrast and antiphony change group at boundaries (handoff colours, antiphonal choirs) |
| S061 | Huron (1989), voice denumerability (existing) | context: at most three concurrent layers in register partition; sparse-to-dense reaches four only in its last section |
| S048 | Ebcioglu (1988), chorale harmonisation expert system (existing) | context only: rule-checked output |

## Decisions

1. **Roles encoded in the notes** (band, rhythm, velocity) because a strategy writes one note list; real instrument assignment is downstream. Alternative: tagging notes (rejected: not part of the fingerprinted note fields and invisible in MIDI).
2. **Bands over scale ranks**, not semitones, so a 12-semitone register still yields non-empty bands.
3. **Fixed velocity constants** per layer (declared, not a balance model).
4. **Foreground margin**: 3 semitones below and 40 velocity units, chosen as simple exact checks.
5. **Comparators**: `comp_block`, `pad_voice_led`, `vl_spacing_targets`, `cpx_second_species`, `canon_at_octave`, `at_waltz`.

## Musically meaningful vs arbitrary (honest assessment)

| Strategy | Meaningful aspect | Arbitrary choices |
|---|---|---|
| Register partition | three strata with distinct rates | three equal rank bands; rates bar / beat / half beat |
| Timbral handoff | line passed between two colours on a shared note | colours = velocity and duration pairs; bar-wise alternation |
| Octave doubling | line reinforced an octave below | velocities 96 / 80; seeded beat subdivision |
| Antiphonal | two choirs alternate in blocks | halves of the rank range; g in {1, 2} |
| Sparse-to-dense | layers enter one per section | four sections and bands |
| Melody foreground | melody on top, louder, not crowded by close accompaniment | 3-semitone and 40-velocity margins |

No aesthetic or perceptual claim is made; no listening evaluation was run.

## Provenance and licence

Original implementation, MIT; nothing copied; no named work or performer is imitated.
