# Contract: metamorphic verdict suites (MG-715)

## Programs and tests
| ctest | program arguments | recorded file |
|---|---|---|
| core.r6_mt_engines | `r6_mt_engines_check <verdicts.json> [--write]` | tests/r6/metamorphic/engines/verdicts.json |
| core.r6_mt_analyzers | `r6_mt_analyzers_check <songs dir> <verdicts.json> [--write]` | tests/r6/metamorphic/analyzers/verdicts.json |
| core.r6_mt_export | `r6_mt_export_check <songs dir> <verdicts.json> [--write]` | tests/r6/metamorphic/export/verdicts.json |

Output: one line per verdict, then `<program>: OK (<n> verdicts, <h> holds, <f> fails, ...)` when the table equals the
record and the planted mismatch is refused; otherwise `FAIL ...` lines naming component, relation, recorded and
computed verdicts. `--write` writes the table and prints `written`.

## Relations
- Engines: `transpose_equivariant` (k = +3, -5; range moved by k), `register_after_transpose` (k = +3, -5; range
  unchanged). Drum engines (category `drums` or roles only Drums): `not_declared`.
- Analyzers `key_estimate.notes_only`, `key_estimate.shipped`, `chord_labels`, `section_boundaries`,
  `motif_finder`: `transpose` (+3, -5), `time_shift` (bars +1, +4).
- Export `smf_round_trip`: `channel_remap` (rotation 3, swap 0<->1), `track_reorder` (rotation 1, reversal);
  `mgl_compile`: `enharmonic_respell` (full), `section_reorder` (rotation by 1 with section 0 fixed).

## Schema
See [data-model.md](../data-model.md); schema id `midigenesis.r6.metamorphic_verdicts.v1`.
