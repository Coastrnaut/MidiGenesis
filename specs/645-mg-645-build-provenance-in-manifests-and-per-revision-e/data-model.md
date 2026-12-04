# Data model: Build provenance (MG-645)

## BuildProvenance (one per build tree, mg_core `core`)
| Field | JSON key | Values |
|---|---|---|
| compiler | `compiler` | `<compiler id> <full version>` e.g. `MSVC 19.50.35717.0`; 1..64 bytes |
| fpMode | `fpMode` | `precise` / `fast` / `strict` / `unknown` |
| buildType | `buildType` | `Debug` / `Release` / `RelWithDebInfo` / `MinSizeRel` / `unknown` |
| engineVersion | `engineVersion` | `midigenesis <version>` (kEngineVersion) |
| sourceCommit | `sourceCommit` | 40 lowercase hex, optional `-dirty`, or `unknown` |
| qt | `qt` | JSON boolean: tree configured with `MIDIGENESIS_BUILD_QT` |

## Revision provenance (per workspace revision)
| Record field | SQLite column (schema) | Unknown |
|---|---|---|
| buildCompiler | `revisions.build_compiler` (10) TEXT NOT NULL DEFAULT 'unknown', 1..64 bytes | `unknown` |
| buildFpMode | `revisions.build_fp_mode` (10) same | `unknown` |
| buildType | `revisions.build_type` (10) same | `unknown` |
| engineVersion | `revisions.engine_version` (9) nullable, 1..64 bytes | NULL -> `unknown` |

Validation: every value 1..64 bytes (`ws.store.constraint` otherwise). Lifecycle: set once when the revision is written
(root and every commit), never updated. SQLite integrity: `build_fp_mode` and `build_type` must be in their word sets.

## Surfaces
- Command contract revision JSON: `provenance` object with the four values (strings).
- Portable history `mg.history/1` revision entry: `compiler`, `fp_mode`, `build_type` when not `unknown` (and `engine` as before).
- Reproducibility manifest (`generation_settings.json`, schema `midigenesis.reproducibility`): `build` object = BuildProvenance JSON.
