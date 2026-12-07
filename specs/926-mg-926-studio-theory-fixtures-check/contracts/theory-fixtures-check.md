# Contract: `studio theory fixtures check | check-definitions | write-manifest`

- `check [--root REPO] [--no-regenerate] [--self-test] --json`
- `check-definitions [--root REPO] [--self-test] --json`
- `write-manifest [--root REPO] --out DIR [--overwrite] [--dry-run] --json`

| Exit | Code | When |
|------|------|------|
| 0 | - | check ran (outcome pass or fail); manifest written (outcome written) |
| 2 | studio.usage.params | unknown option or bad value |
| 3 | studio.io.inputs | the fixture folder, manifest or definitions missing under REPO |
| 3 | studio.io.output | write-manifest: `--out` missing |
| 5 | studio.validation.fixtures | write-manifest refused (definitions changed, label or count problems) |
| 7 | studio.output.exists | write-manifest: `DIR/dev` non-empty without `--overwrite` |
| 1 | studio.internal | unexpected failure |

Result schema `mg.studio.theory_fixtures_check/1`: `action`, `outcome`, `problems` (strings, validity.py text),
`problem_count`, `definitions_sha256`; check adds `regenerated`, `self_test`; write-manifest adds `files`, `output`.
Problems name repository-relative files only. Side effect: read.
