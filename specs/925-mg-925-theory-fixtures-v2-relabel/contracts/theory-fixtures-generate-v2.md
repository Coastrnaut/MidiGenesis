# Contract: `studio theory fixtures generate --version 2`

`studio theory fixtures generate --version 2 [--split dev] --root REPO --out DIR [--overwrite] [--dry-run] --json`

| Exit | Code | When |
|------|------|------|
| 0 | - | generated (outcome `generated`) |
| 2 | studio.usage.params | `--version` not 1 or 2; `--split test` or `--definitions` with version 2 |
| 3 | studio.io.inputs | an input under REPO missing or unreadable (named by repository-relative path) |
| 3 | studio.io.output | `--out` missing |
| 7 | studio.output.exists | `DIR/fixtures-v2/` non-empty without `--overwrite` |
| 3 | studio.io.inputs | an input that does not parse, or a relabelled label whose note list is missing |
| 1 | studio.internal | an unexpected internal failure |

Result (`mg.studio.theory_fixtures_generate/1`): `version` 2, `split` dev, `definitions_sha256` (version 2),
`files` 317, `groups` {`v2`: {files 317, sha256}}, `set_sha256` (the manifest's: dev files only),
`manifest_sha256`, `output` {written, files}, `outcome` generated. Side effect: read (files outside the project only).
