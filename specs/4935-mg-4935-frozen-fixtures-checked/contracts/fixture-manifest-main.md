# Contract: `mg_repo_check fixture-manifest --main`

```text
mg_repo_check fixture-manifest --root DIR --main
```

| Case | Output | Exit |
|---|---|---|
| all equal | `fixture manifest: OK (main set: 74 files, set <hash>; seal and recorded results not read)` | 0 |
| changed file | `error: hash mismatch: main/songs/main-07.mgl` | 1 |
| missing file | `error: missing listed file: main/briefs/main-03.md` | 1 |
| added file | `error: unlisted file: main/songs/extra.mgl` | 1 |
| file and row changed together | `error: set hash does not recompute from the listed files` | 1 |
| `--main` with `--all` | `fixture-manifest: --main cannot be combined with --all` | 2 |

After the error lines the program prints `fixture manifest: FAIL (N findings)`. Without `--main` nothing changes.
