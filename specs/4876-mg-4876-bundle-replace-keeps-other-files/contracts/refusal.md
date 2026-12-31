# Contract: refusing to replace a bundle with other files

| Route | Exit | Code | Names the files | Changes |
|---|---|---|---|---|
| `midigenesis export --dir`, with or without `--replace` | 6 | `bundle.other_files` | standard error | none |
| `studio export --format package`, with or without `--overwrite`, `--dry-run` | 7 | `studio.output.exists` | `error.message` | none |
| studio, export of a bundle | - | `bundle.other_files` | status line, no question | none |
| a file that arrives after the exchange | 0 | - | `bundle_note:` names the kept folder | the new bundle is in place |

At most 10 names, each in single quotes with `/` between folders, sorted; then `and N more`.
