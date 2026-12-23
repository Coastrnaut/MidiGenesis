# Contract: damage messages

Applies to codes starting `ws.blob.` or `ws.envelope.` whose message contains a 64-hex-digit hash.

- The code, the exit value and the message text before the words are unchanged.
- The words are appended as `; <words>` (see data-model.md), once per message.
- Command line: `midigenesis_ws <command> DIR ...` refusal lines `error: <code>: <message>; <words>` (and the JSON
  `error.message`); `validate`/`health` lines `ws.blob.corrupt <hash>; <words>`.
- The `studio` command on `--project DIR` and the song tools of `midigenesis_ws_mcp --workspace DIR`: `error.message` gains the words.
- Studio window: the open-failure text (start screen announcement, status bar) shows the message with the words.
- Nothing is written; the store is read through one reader snapshot.
