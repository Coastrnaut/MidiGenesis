# Contract: drop match

```text
cmake -DDROP=<drop folder> [-DCOMMIT=<sha, 7+ hex>] [-DEVIDENCE=<evidence folder, default .autonomy/evidence>] -P cmake/drop_match.cmake
```

Output, first line: `drop-match: match`, `drop-match: differs`, `drop-match: no gate` or `drop-match: refused: <reason>`.
- match (exit 0): `manifest: <path>`. Every `.exe` and `.dll` of the drop is in that manifest's binaries with the same
  sha256.
- differs (exit 1): `manifest: <path of the most recent passed gate>`, then `<name>: drop <sha> gate <sha>` or
  `<name>: drop <sha> gate not in the gate`, sorted by name.
- no gate (exit 2): `commit: <sha>`. The evidence folder is missing, or no passed manifest with a build block has a source_revision starting with it.
- refused (exit 3): missing drop, missing SHA256SUMS, no `.exe` or `.dll` entry, a malformed line (`line N`), no or short commit.
The command writes nothing.
