# Contract: studio export, analyze, metrics, album (MG-691, R6-069)

Source: specs/691-mg-691-album-export-analyze-and-metrics-commands-on-wor/contracts/album-export-analyze.md (MG-691).

Envelope and exit codes: `mg.studio.cli/1`, the one R6-061 table (docs/cli/README.md#exit-codes). Offline, 0 USD.

| Command | Options | Side effect | Exit codes |
|---|---|---|---|
| `studio export` | `--format mid\|musicxml\|mgproj\|archive\|package` (required), `--out DIR` (required), `--revision T` or `--branch B`, `--overwrite` | read (writes under --out only) | 0 1 2 3 4 5 6 7 |
| `studio analyze` | `--all`, `--revision T`/`--branch B`, `--seeds LIST`, `--mgl FILE` | read | 0 1 2 3 4 5 7 |
| `studio metrics` | `--revision T`/`--branch B`, `--seeds LIST`, `--mgl FILE` | read | 0 1 2 3 4 5 7 |
| `studio album create` | `--file ALBUM.json` or `--title T --keys "K1,K2"`, `--reason` | write | 0 1 2 3 4 5 7 |
| `studio album add-track` | `--mgl FILE --id ID [--title] [--slot] [--album-base TOKEN] [--reason]` | write | 0 1 2 3 4 5 7 |
| `studio album order` | `[--apply] [--album-base TOKEN] [--reason]` | write with --apply | 0 1 2 5 7 |
| `studio album check` | `[--album-revision TOKEN]` | read | 0 1 2 5 7 |
| `studio album export` | `--out DIR [--album-revision TOKEN] [--overwrite]` | read (writes under --out only) | 0 1 2 3 5 6 7 |

Album commands need a persistent project (`--project DIR`, midigenesis_ws); elsewhere `studio.host.no_persistent_store` (7).
Archive needs a persistent project and a host store opener; elsewhere `studio.host.no_persistent_store` (7).

Errors: `studio.usage.format`, `studio.usage.out`, `studio.usage.seeds`, `studio.usage.album`, `studio.usage.snapshot`
(--branch with --revision), `studio.validation.no_plan` (5), `studio.export.empty` (6), `studio.export.package` (6),
`studio.output.exists`/`studio.output.inside_project` (7), `studio.io.output`/`studio.io.album` (3),
`studio.parse.album` (4), the workspace codes (`ws.service.revision` 2, `ws.album.*` per the table).

Files: `song.mid`, `song.musicxml`, `song.mgproj`, `song.mgarchive`, folder `song/` (package), and
`song.<format>.manifest.json`; album: the album bundle files and `album.export.manifest.json`.
Metric outputs: `interpretation: "diagnostic, not quality"`; unknown = `null` + `unknown: true` (never 0).
Album check: `outcome` pass|fail (exit 0), `order` (arc rules), `palette` (per track pass|fail|not_applicable).
