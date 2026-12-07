# Contract: section ENERGY velocity factor (MGL compile)

Input: an MGL plan; a section with `ENERGY a` or `ENERGY a TO b` (0..1).

Behaviour (normative, mirrored in docs/mgl/grammar.md):

1. Every note of the section (all tracks; engine, THEME and PHRASE notes) gets v' = clamp(lround(v x (0.6 + 0.4 e) / 0.8), 1, 127),
   e = a + (b - a) t, t = note onset position in the section (0 at the start), b = a without TO.
2. TENSION dynamics (1 + 0.3 (TENSION - 0.5)) act before the factor.
3. Energy 0.5 is neutral; a section without ENERGY is unchanged.
4. Drum engines keep the MG-653 pattern response (`energy_velocity = 0` from a section ENERGY); the factor applies to
   their notes too. Track `PARAM energy` / `PARAM energy_velocity` keep their meaning.
5. Only velocities change.

Observable through: `midigenesis mgl compile`, `studio export --format mid`, MCP/workbench compile (all use the one
compiler).

Tests: core.r6_energy_velocity_monotone, cli.r6_energy_velocity_export.
