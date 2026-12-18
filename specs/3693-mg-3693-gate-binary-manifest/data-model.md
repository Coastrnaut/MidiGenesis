# Data model: MG-3693

## Build block (manifest key `build`, after `steps`)

| field | type | rule |
|---|---|---|
| compiler_version | string | banner or first version line; `unknown` when unreadable (never blank) |
| compiler_path | string or null | from CMakeCXXCompiler.cmake; null when not found |
| qt_version | string | PACKAGE_VERSION of Qt6_DIR; `unknown` otherwise |
| preset | string | the preset family (configure preset) of the run |
| commit | string | equals `source_revision` |
| clean_tree | bool | `not worktree_dirty` |
| output_dir | string | `build/<family>/Release`, relative to the repository |
| output_present | bool | the folder exists |
| binaries | array | [{name, sha256}] for each `.exe` and `.dll` directly in the folder, sorted by name |

The block is recomputed each time the manifest is written.

## Drop

A folder (name `build-proto-<sha>` gives the commit unless one is given). `SHA256SUMS` holds lines
`<64 hex> *<path>` or `<64 hex>  <path>`.

## Match result (printed)

`drop-match: match|differs|no gate`, then `manifest: <path>` and one line per differing file
`<name>: drop <sha> gate <sha|not in the gate>`. Exit 0 match, 1 differs, 2 no gate, 3 refused.
