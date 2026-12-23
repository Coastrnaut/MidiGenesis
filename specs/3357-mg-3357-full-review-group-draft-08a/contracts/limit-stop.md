# Contract: limit_stop (MG-3357)

- FullSongReport JSON (`midigenesis_ws compose --json` report, MCP `song.compose_draft`): `limit_stop` only after a
  limit stop; data-model.md.
- Workspace event `compose.limit_stop` (subject the final revision).
- `midigenesis_ws history DIR [--branch B] [--json]`: the entry of that revision gains `limit_stop` (JSON) or one line
  (text). Without such events the output is byte-identical.
- Exit codes unchanged.
