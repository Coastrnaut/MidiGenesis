# Contract: the upgrade note

MG-5235's line, printed once, on the error stream, by the command whose open upgraded the song:

```text
note: this song's file was upgraded from version N to version M; older versions of MidiGenesis can't open it any more. A copy from before the upgrade is in DIR
```

The tool server puts `midigenesis_ws_mcp: ` before it. Standard output and the exit code are those of the command.

A command that only reads refuses an older song with `ws.store.read_only`, exit 7, and names both formats and what upgrades it.
`health` and `validate` answer it instead (MG-4909).

Import of a project file of song version 0:

| Value | Listed as not imported |
|---|---|
| `bpm` or `ppq` is a number, no `time` part | no; it was applied |
| `bpm` or `ppq` is no number | yes, with 120 BPM or 480 used instead |
