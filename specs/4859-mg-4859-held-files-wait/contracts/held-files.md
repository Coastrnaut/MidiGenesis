# Contract: held files

| Action | Held for a moment | Stays held | Only online |
|---|---|---|---|
| studio opens a song | opens | not opened, `ws.open.held` | not opened, `ws.open.online_only`, at once |
| `midigenesis_ws` commands, `studio` commands | work | exit 7, `ws.open.held` | exit 3, `ws.open.online_only`, at once |
| `midigenesis_ws_mcp` | serves the song | ends with exit 3 and the text | the same |
| production, album and audiovisual export | done | refused; the text names the held file; no finished folder | - |
| removal of an old backup | removed | kept and listed again, as before | - |
| save of a project (with `.bak`) or MIDI file | saved | refused with "another program has it open"; the old file is unchanged | - |

With `--json` a refusal has the usual form `{"ok": false, "error": {"code": ..., "message": ...}}`, also for `validate` and `health`.
The exact words are in [spec.md](../spec.md), New wording.
