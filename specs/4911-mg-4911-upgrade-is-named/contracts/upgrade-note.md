# Contract: the upgrade note

Printed once, on the error stream, by the command whose open upgraded the song:

```text
note: the song was upgraded from format N to M when it was opened; a safety copy from before is in DIR (midigenesis_ws restore COPY --into NEWDIR makes a song of it)
```

The tool server puts `midigenesis_ws_mcp: ` before it. Standard output and the exit code are those of the command.

A command that only reads refuses an older song with `ws.store.read_only`, exit 7, and names both formats and what upgrades it.
`health` and `validate` answer it instead (MG-4909).

Import of a project file of song version 0:

| Value | Listed as not imported |
|---|---|
| `bpm` or `ppq` is a number, no `time` part | no; it was applied |
| `bpm` or `ppq` is no number | yes, with 120 BPM or 480 used instead |
