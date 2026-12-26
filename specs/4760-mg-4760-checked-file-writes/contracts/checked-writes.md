# Contract: a failed write

| Command | Code | Exit | Files afterwards |
|---|---|---|---|
| `midigenesis seam-preview` | text error naming the file | 3 | finished files stay, the failed one is missing |
| `studio metrics card --all --markdown DIR` | `studio.io.output` | 3 | pages before it are new, the failed and later ones as before |
| `factory provenance step`, `historical` | `provenance.io` | 3 | no file |
| the same, the name is taken | `factory.usage` | 2 | the existing file unchanged |
| the picks of a batch | `io.write` | 3 | finished files stay, the failed one is missing |
| `studio theory fixtures generate`, `write-manifest` | `studio.io.output` | 3 | finished files stay, the failed one as before |
| `studio audibility plan` | `studio.io.audibility` | 3 | no new `plan.json` or `jobs.tsv` (earlier ones stay) |
| any of them, only the folder is not confirmed (`provenance` excepted) | - | 0 | all in place; a `note:` line or the warning `studio.io.folder_flush` |
