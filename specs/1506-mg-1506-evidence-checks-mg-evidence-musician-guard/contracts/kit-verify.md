# Contract: `mg_evidence kit verify`

```text
kit verify --run-dir DIR
kit verify --index FILE --root DIR
kit verify --bundle DIR
```

`FILE` is an `index.csv` as today, a CSV whose header has `path` and `sha256`, or a file named `SHA256SUMS` with lines
`<64 hex digits>  <path>` (a `*` before the path is allowed).

`DIR` of `--bundle` holds `bundle.zip`, or `bundle.zip.parts.sha256` and the parts, or both. Beside them may lie
`bundle.zip.sha256` (`sha256 <hash>`, `bytes <n>`) and `bundle-manifest.json`.

Result `mg.kit.verify/1`, as today, plus `skipped` (number of entries with a sealed name; never a name). With `--bundle`
also `parts_checked` and `bundle_files`.

| Code of a finding | Meaning |
|---|---|
| `missing`, `unlisted`, `size_mismatch`, `sha256_mismatch`, `parse_failed` | as today, also for parts |
| `bad_list` | a line of the parts list cannot be read, parts out of order, no `part` line, or not exactly one `whole` line named `bundle.zip` |
| `listed_twice` | the list names the same file twice, also under another spelling or through a link |
| `empty_list` | a `SHA256SUMS` file, or a CSV with `path` and `sha256` only, names no file |
| `no_list` | parts without a parts list, or no bundle at all |
| `bundle_unreadable` | the joined bytes are not a bundle |
| `bundle_mismatch` | a file inside the bundle or a root differs from the bundle's own list |
| `record_mismatch` | `bundle.zip.sha256` or `bundle-manifest.json` differs from the bundle |

Exit 0 without findings, 5 with findings (`evidence.kit.verify`), 3 for a missing folder or a missing `--index` file (a run
folder without `index.csv` reports its files as `unlisted`, as today), 7 for a row that leaves
the folder (`evidence.kit.path_escape`) or an argument with a sealed name (`evidence.kit.sealed_name`, the name is not
repeated).

Links are followed before a song or a bundle file is opened. A real place outside `DIR` is `evidence.kit.path_escape`, one
with a sealed name in it is `evidence.kit.sealed_name`. The message names the entry as listed, never the real place.

Lines of the parts list with a sealed name are added to `skipped` and not looked at further. An archive entry that cannot be
read is given by its number, counted from 1.
