# Contract: ways to a song

| Way | No folder | No song file | Unfinished song file | Finished song |
|---|---|---|---|---|
| start screen, recent song | not opened, as before | refused, `ws.open.no_song_file` | refused, `ws.open.unfinished` | opened |
| `midigenesis_studio --workspace` | refused, `ws.open.no_folder` | refused, the same | refused, the same | opened |
| `midigenesis_ws` commands that write, `studio` commands | refused, `ws.cli.not_found` | refused, `ws.cli.not_workspace` | refused, `ws.cli.not_workspace` with the text of `ws.open.unfinished` | opened |
| `midigenesis_ws_mcp` with write rights | ends with exit 3, `ws.open.no_folder` | exit 3, `ws.open.no_song_file` | exit 3, `ws.open.unfinished` | serves it |
| New Song, `create`, imports | makes the folder and the song | makes the song | as before | as before |

Every refusal leaves the folder byte for byte as it was. The studio shows its window without a song; its status line has the text and the code.
