# Contract: `factory song-usage` (MG-1378 AC-1)

```text
midigenesis factory song-usage --run DIR [--json]
```

- Reads `DIR/run.json`, the pool's planned cells and every `DIR/cells/<n>/<attempt>/record.json`. Writes nothing,
  starts no program, contacts nothing.
- Text: one line per planned cell: `cell N attempts A reported R missing M input S|- output S|- reasoning S|- (K of A)
  complete|incomplete`.
- `--json`: `{"schema": "mg.factory.song_usage/1", "run": "<folder name>", "songs": [SongTokenUsage...]}` (data-model.md).
- Exit codes: 0 report written to stdout; 2 usage (unknown option, missing `--run`); 3 `factory.run` (not a factory run
  folder) or I/O; never another code.
- An unreadable record is not an error: it is listed in `unreadable` and counted missing.

Library: `Result<std::vector<SongTokenUsage>> songTokenUsage(const std::filesystem::path& runDir)` and
`Json songTokenUsageJson(const std::vector<SongTokenUsage>&, const std::string& runName)` in
include/midigenesis/ai/factory.h. Errors: `factory.run`.
