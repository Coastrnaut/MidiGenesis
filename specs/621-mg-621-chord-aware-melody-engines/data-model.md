# Data model: Chord-aware melody engines (MG-621)

## ParamSpec (generator parameter declaration)
| field | type | rule |
|---|---|---|
| name, min, max, def, description | existing | unchanged |
| integer | bool, default false | true: min, max and def are whole numbers (registry refuses otherwise); plan values must be whole |

## New parameters
| parameter | engines | range | default | meaning |
|---|---|---|---|---|
| `chord_snap` | motif_* (classic 6 + transform 12), call_response, antecedent_consequent, question_answer, phrase_* (8) | 0..1 integer | 0 | 1 = strong-beat notes move to the nearest chord tone |
| `span` | contour_* (6) | 0..14 integer | 0 | scale degrees covered by the contour (0 = whole register) |
| `density_mode` | any engine track or IN block (track parameter, not passed to the engine) | 0..1 integer | 0 | 0 = gaps (MG-164); 1 = sustain kept notes |

## Diagnostics
| code | severity | when |
|---|---|---|
| `mgl.sem.param_integer` | error | fractional value for an integer parameter |
| `mgl.sem.density_mode_unused` | warning | `density_mode = 1` without any DENSITY below 1 on the track |
| `mgl.compile.density_strong_beats` | note | thinning removed every strong-beat note of a pitched cell that had some |
| `registry.param_integer` | error (MCP) | fractional value in the MCP generator run tool |

## Strong beat
Onset exactly on beat index 0, or 2 (numerator 4), or 3 (numerator 6), of the bar containing it.

## SentenceTheme (amendment 2026-12-03)
| field | type | rule |
|---|---|---|
| set | bool | false until the first sentence of the engine call has been fitted |
| cell | notes (relative onset, duration, pitch) | the first basic-idea statement after the D8 fit; restated by every basic idea, repetition and (first half) fragment of the call |

Lifetime: one engine call (one track section); never persisted; only used with `chord_snap = 1` on plans with a
continuation unit.

## Authored-lead snap (amendment 2026-12-03, second)
| item | rule |
|---|---|
| lead track | ROLE `lead` or `melody` (case-insensitive) |
| chord-aware engine | the engine declares a `chord_snap` parameter in the registry |
| track-level write | track ENGINE chord-aware, every IN-block ENGINE chord-aware, no `chord_snap` on the track (an explicit IN-block value wins over the track value and is kept) |
| IN-block write | otherwise (an IN block switches to an engine without the parameter), each IN block whose effective engine is chord-aware and that has no `chord_snap` (and the track has none) |
| explicit value | any `chord_snap` already present (0 or 1) is kept |
| Addition | track name, section ("" = all sections), engine |
| ComposeRequest.roleParams | role -> {parameter -> value}; applied only if the role's engine declares the parameter |
