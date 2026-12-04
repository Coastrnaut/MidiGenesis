# Contract: TENSION and CADENCE realisation (MG-673)

## Compile behaviour
- Section TENSION t (finite, t != 0.5) on an unmuted pitched ENGINE cell: MG-637 dynamics and tension tones, then
  density (s = |t - 0.5| share of eligible onset groups removed below 0.5 or split above 0.5) and register (round(s N)
  notes moved one octave down below 0.5 or up above 0.5, inside the register). Drums/percussion: dynamics only.
- TENSION 0.5 or absent: no change. CADENCE absent: no change.
- ENGINE runs receive a FormCue; `ne_*` shift per-bar targets by t - 0.5; `phrase_*` land on the cue's cadence targets.

## Diagnostics (all `mgl.compile.no_effect`, warning, exit code unchanged)
| Case | Path | Message contains |
|------|------|------------------|
| TENSION != 0.5, no unmuted ENGINE cell in the section | `/sections/<i>/tension` | `TENSION` `declared but not realised` |
| TENSION != 0.5, only drum/percussion ENGINE cells | `/sections/<i>/tension` | `realised as dynamics only` |
| cadence point played by pitched ENGINE cells: none has a note in the cadence chord, or one with a note misses its target | `/harmonies/<h>/cadences` | `CADENCE <TYPE> at score bar <n>` `declared but not realised` |

## Tests
- `core.r6_tension_realised`: planted R6-004 songs, seeds 1-3, Spearman >= 0.7 per song, components > 0, neutral and
  absent TENSION byte identity, monotone pair check, register and duplicate checks, drums dynamics-only check, `ne_*` cue check (engine run
  directly with a FormCue), TENSION flags.
- `core.r6_cadence_realised`: planted cadence plans, 4 types x 4 keys x 3 lead variants x seeds 1-5, every point met,
  no false flag, density-0 flag, no-CADENCE byte identity.
