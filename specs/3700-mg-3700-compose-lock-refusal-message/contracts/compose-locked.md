# Contract: compose on a song with locked material (MG-3700)

`midigenesis_ws compose DIR [options] [--json]` and the MCP song tool (same workflow).

- Song with any locked material: refused before anything is written.
  - text: `error: ws.service.locked: compose writes a new song, which would change locked material: the locked chord Am of bar 2 (the new song puts F there); nothing was written. Unlock it in the studio, or compose into a new song folder.` (the new chord depends on the request)
  - JSON: `{"ok": false, "error": {"code": "ws.service.locked", "message": "..."}}`
  - exit 7.
- Song without locks: unchanged behaviour and output.
- The old text "only the person can lock or unlock material" is never the answer to compose on a locked song.
