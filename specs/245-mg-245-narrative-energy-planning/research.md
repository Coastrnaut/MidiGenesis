# Research: MG-245 Narrative energy planning

The energy model, curves and realisation are original. Energy is modelled only through note density, dynamics
(velocity) and register, planned per bar; it is presented as an arrangement-intensity proxy, not as perceived
tension or emotion. No new source was needed; existing register entries for MG-245 are used.

## Sources (register; feature map MG-245: S003, S007, S009, S010, S011, S062)

| Id | Source | Used for |
|---|---|---|
| S009 | Farbood (2012), parametric temporal model of musical tension (existing) | register decision followed: keep tonal tension separate from a composite narrative-energy curve of dynamics, register and density; the composite here uses exactly those surface features |
| S062 | Braga, Bernardes, Dannenberg, Correia (2025) (existing) | narrative energy as a per-section target curve compared by distance; here per-bar targets with an exact bound |
| S011 | Herremans and Chew (2019), MorpheuS (existing) | context: generation against a target curve; here the curve is met by construction rather than by search |
| S003, S007, S010 | existing | not used: expectation and tonal-tension descriptors are outside this energy model |

## Decisions

1. **Energy = mean of density, dynamics, register**, each in [0, 1] and read directly from notes. Rationale: exact,
   recomputable, independent of harmony (S009 decision). Alternatives: tonal tension (rejected: separate concern and
   excluded from this model), loudness models (rejected: no audio), weighted means (rejected: arbitrary weights).
2. **Realisation by quantisation** with a closed-form error bound, so "target curve comparison" is an exact per-bar
   inequality plus exact component equalities.
3. **Curves**: four-knot piecewise linear; staged density (S = 3 or 4) at constant dynamics and register; delayed
   climax at 75-85 %; two or three triangular peaks rising in height over a 0.3 floor; hold-then-linear release.
   All parameter sets are original, small and enumerated.
4. **Pitch choice**: top rank exactly on the first onset; others within four ranks below; harmony is not consulted.
5. **Comparators**: `riser_build`, `contour_arch`, `expect_phrase_arch`, `rg_alternating_density`,
   `drums_ambient_pulse`, `pad_evolving_sparse`.

## Musically meaningful vs arbitrary (honest assessment)

| Strategy | Meaningful aspect | Arbitrary choices |
|---|---|---|
| Piecewise target | intensity follows a planned contour across the span | knot positions and level set |
| Density staging | texture thickens in clear stages at constant loudness and register | 3 or 4 equal stages |
| Delayed climax | long build to a late peak, short fall | 75-85 % peak, 0.2 / 1.0 / 0.3 levels |
| Multiple climaxes | several waves, each stronger than the last | triangular shape, 0.3 floor |
| Controlled release | sustained intensity then gradual thinning, softening and descent | hold length, 0.9 / 0.1 levels |

No aesthetic or perceptual claim is made; no listening evaluation was run.

## Provenance and licence

Original implementation, MIT; nothing copied.
