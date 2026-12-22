# MG-2695 before/after (census Q3)

Before (main at a6671d39c5):

```
 `mgl.harm.cadence_mismatch`  Q3  0.000 [0.000, 0.133] (0/25) 
 `mgl.jsonschema.const`  Q3  0.000 [0.000, 0.133] (0/25) 
 `mgl.jsonschema.enum`  Q3  0.000 [0.000, 0.133] (0/25) 
 `mgl.jsonschema.pattern`  Q3  0.000 [0.000, 0.133] (0/25) 
 `mgl.lex.invalid_escape`  Q3  0.000 [0.000, 0.133] (0/25) 
 `mgl.lex.non_ascii`  Q3  0.000 [0.000, 0.133] (0/25) 
 `mgl.lex.unterminated_string`  Q3  0.000 [0.000, 0.133] (0/25) 
 `mgl.lex.word_too_long`  Q3  0.000 [0.000, 0.133] (0/25) 
 `mgl.parse.bad_enum`  Q3  0.240 [0.115, 0.434] (6/25) 
 `mgl.sem.unknown_scale`  Q3  0.000 [0.000, 0.133] (0/25) 
 `mgl.time.ppq_indivisible`  Q3  0.000 [0.000, 0.133] (0/25) 
 `mgl.tx.schema.version`  Q3  0.000 [0.000, 0.133] (0/25) 
 `mgl.arr.too_many_tracks`  Q3  0.000 [0.000, 0.133] (0/25) 
| 1.000 [0.999, 1.000] (3050/3050) | 0.992 [0.988, 0.994] (2950/2975) | 0.856 [0.840, 0.871] (1751/2045) | 0.770 [0.755, 0.785] (2350/3050) |
```

After (slot 6, feat/r7-g047-mgl, 2026-12-22): each of the thirteen codes has Q3 1.000 [0.867, 1.000] (25/25).

```
| 1.000 [0.999, 1.000] (3075/3075) | 0.992 [0.988, 0.994] (2975/3000) | 1.000 [0.998, 1.000] (2070/2070) | 0.772 [0.757, 0.787] (2375/3075) |
```

(The all-errors row also counts MG-1716's new mgl.patch.beyond_song seed: 25 more instances.)

Goldens changed:
- tests/resources/generated/engineering/rounds/round6/mgl-diagnostic-quality.md: all-errors Q3 0.856 (1751/2045) -> 1.000 (2070/2070).
- resources/mgl/diagnostics.json: the templates of the changed messages now carry `{x}` for the offending text.
- resources/MANIFEST.json mgl.diagnostics sha256 490d214d45f2...6073ed -> 7f9e70e3706a...d524a3.
- No code renamed or reused; no MGL file or corpus file changed.

Tests: backlog.r8_422.ac01, ac02, ac03; core.r6_mgl_diag_quality (planted 2/2), core.r6_mgl_diag_registry,
core.r6_mgl_diag_locators, governance.r6_mgl_diag_registry_fresh: Passed.
