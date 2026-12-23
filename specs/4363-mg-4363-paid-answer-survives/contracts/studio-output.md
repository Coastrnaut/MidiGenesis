# Contract: what song create and provider send print after a reply arrived (MG-4363)

## With --json (envelope mg.studio.cli/1, unchanged)

Error result (`ok: false`), when a reply was neither in the result nor kept:

```json
"result": {
  "received": {"text": "...", "bytes": 123, "sha256": "...", "stop_reason": "end_turn", "turn": 0, "usable": false},
  "received_earlier": [ {"text": "...", "bytes": 10, "sha256": "...", "stop_reason": "end_turn", "turn": 0, "usable": false} ]
}
```

`received_earlier` appears only when two or more replies are shown. The command's own fields (MG-4205's `cut`,
`stop_reason`, `replies`, `draft`, ...) stay. When the replies are kept: `"draft": "<branch>"` and no `received`.

## Without --json

Standard output, one pair per reply in turn order (the text exactly as received in between):

| kind | start line | end line |
|---|---|---|
| cut (MG-4205, unchanged) | `----- start of the cut-off reply: not complete, not used (stop reason S, N bytes, SHA-256 H) -----` | `----- end of the cut-off reply: it is not stored in the song -----` |
| cut, 0 bytes (MG-4205) | `----- cut-off reply without any text (stop reason S, 0 bytes, SHA-256 H) -----` | (none) |
| whole | `----- start of the provider's reply: received, not used (stop reason S, N bytes, SHA-256 H) -----` | `----- end of the provider's reply: it is not stored in the song -----` |
| prose | `----- start of the provider's reply: not a JSON object, not usable (stop reason S, N bytes, SHA-256 H) -----` | `----- end of the provider's reply: it is not stored in the song -----` |
| refused plan (song create; with or without a repair turn after it) | `----- start of the provider's reply: refused, not usable (stop reason S, N bytes, SHA-256 H) -----` | `----- end of the provider's reply: it is not stored in the song -----` |

In `studio run` and `studio replay` each object has `line` (the script line), and "script line N, " stands before
"stop reason" in the start line.

Kept replies: one line on standard error, `the plan made from the provider's reply is kept in the song on draft branch D;
studio song status shows it`.

## Standard error and exit codes

- Exception after a send: `error: studio.internal: unexpected failure: <what>; the provider's reply had arrived and is
  returned with this error; it was booked once and nothing was resent`, exit 1. When the reply was kept, the middle part
  reads `the plan made from the provider's reply is kept in the song on draft branch D`.
- `--out` place where no file can be made (the probe fails): `studio.io.output`, exit 3, before any reservation.
- `--out` write failed after the send: `error: studio.io.output: the run file <path> was not written (<reason>); the
  reply is returned with this error and nothing was resent`, exit 3. When the reply was cut or not a JSON object, the
  run file still wins: `error: studio.io.output: the run file <path> was not written (<reason>); <provider code>:
  <provider message>`, exit 3.
- An error after a reply that is neither in the result nor kept, whose message does not already say so: the message
  gains `; the provider's reply is returned with this error and is not stored in the song`.
- `--out` place refused before the send: today's codes, with ". Nothing was sent" added; exit 3 (missing folder) or 7.
- Failed standard output, any studio command: `error: studio.io.stdout: standard output could not be written`, plus,
  when a reply was neither seen nor kept, `; the provider's reply (N bytes, SHA-256 H) could not be shown anywhere and
  is not stored; it was booked once and nothing was resent`; exit 3.
- A rerun of song create over a refused plan whose refusal the flow record does not name: `studio.song.uncertain`, exit 7,
  before any reservation; the message says that the song flow could not record the refusal, that nothing was resent, and
  names `--abandon-uncertain` (a new request, booked and paid again).
- Never any part of a reply's text on standard error.
