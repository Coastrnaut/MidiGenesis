# MGL semantic rules, version 1

API (`include/midigenesis/mgl/semantic.h`): `SemanticResult validateSemantics(const Document&, const SemanticOptions& = {})`.

| Code | Severity | Rule | Path example |
|---|---|---|---|
| `mgl.sem.duplicate_name` | error | names unique per kind | `/tracks/2/name` |
| `mgl.sem.unknown_reference` | error | section.harmony, theme.from, track.theme, track.follow.target, track.sections[i] must exist | `/tracks/1/theme` |
| `mgl.sem.unknown_engine` | error | engine id registered | `/tracks/0/engine` |
| `mgl.sem.engine_disabled` | error | engine enabled in registry | `/tracks/0/engine` |
| `mgl.sem.unknown_param` | error | param names from the engine's ParamSpec list | `/tracks/0/params/x` |
| `mgl.sem.param_range` | error | min ≤ value ≤ max | `/tracks/0/params/density` |
| `mgl.sem.params_without_engine` | error | params require an engine | `/tracks/0/params` |
| `mgl.sem.unknown_role` | error | role is a score TrackRole name | `/tracks/0/role` |
| `mgl.sem.role_mismatch` | warning | engine offers the role (when it lists roles) | `/tracks/0/role` |
| `mgl.sem.unknown_scale` | error | key mode is a theory scale | `/key/mode` |
| `mgl.sem.unknown_pitch_class` | error | key tonic resolves | `/key/tonic` |
| `mgl.sem.unknown_chord` | error | chord parses with the theory library | `/harmonies/0/bars/1/0` |
| `mgl.sem.range` | error | tempo 20..400; PPQ 24..9600; meter num 1..64, den power of two 1..64; meter bar ≥ 1; tempo bar ≥ 0 (0 only with pickup) and ≥ 1 otherwise; section bars 1..1024; energy, tension, variation 0..1; channel 1..16; program 0..127; repeat 1..64; pitches 0..127 | `/tempos/0/bpm` |
| `mgl.sem.contradiction` | error | register low ≤ high; motif and rhythm lengths equal when both given; one tempo per position; one meter per bar | `/tracks/0/register` |
| `mgl.sem.cycle` | error | no cycles in FOLLOW TRACK or theme FROM graphs | `/tracks/0/follow` |

Hints: unknown names suggest the nearest candidate (Levenshtein ≤ max(2, len/3)); unknown params list
the allowed names; ranges state the allowed interval.
