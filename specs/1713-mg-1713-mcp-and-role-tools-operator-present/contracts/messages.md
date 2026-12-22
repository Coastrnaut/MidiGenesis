# Contract: MG-1713 messages
| Case | Output | Exit |
|------|--------|------|
| tool error with one message | message once (+ path line when given) | - |
| ws host: `--workspace`/`--grant-merge` missing, empty or `--...` value | stderr `midigenesis_ws_mcp: <option> needs a value` | 2 |
| ws host: song.propose without grant | `mcp.permission.denied: song.propose needs candidate.write ... Start midigenesis_ws_mcp with --grant-propose to allow proposals (candidate.write).` | - |
| general server refusal | unchanged | - |
