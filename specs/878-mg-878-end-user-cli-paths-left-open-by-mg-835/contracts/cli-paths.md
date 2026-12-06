# Contract: MG-878 CLI paths

## Write commands on a folder without a workspace
`midigenesis_ws compose|album <write verb>|merge|promote|command <DIR> ...`
- DIR missing or not a directory: stderr `error: ws.cli.not_found: '<DIR>' is not a song workspace directory; nothing
  was created (run create first for a new workspace)`, exit 3.
- DIR without workspace.sqlite: stderr `error: ws.cli.not_workspace: '<DIR>' holds no song workspace; nothing was
  created (run create first for a new workspace)`, exit 3.
- DIR unchanged afterwards. `--json`: `{"ok": false, "error": {"code", "message"}}` as for every refusal.

## midi-export
`midigenesis midi-export <missing> --dir D` -> exit 3, stderr contains `cannot read`. Unparseable existing file -> 4.

## import migration note
Text (stdout, after the import summary): `migration: <from_format> <from_version | version not recorded> -> workspace
schema <N>; <nothing dropped | K items dropped>`.
JSON: `"migration": {"from_format": "mgproj", "from_version": "formatVersion 1", "to_schema": 10, "dropped": 0}`.
