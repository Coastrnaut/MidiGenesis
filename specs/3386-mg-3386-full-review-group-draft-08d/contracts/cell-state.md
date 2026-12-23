# Contract: the `incomplete` cell state

- `factory status --run DIR --json`: a cell entry may have `"state": "incomplete"`, `"code": "factory.reply_missing"`
  or `"factory.reply_differs"`, and `next_action` "the reply file is missing; factory rerun --cell N makes a new
  attempt" (or "the reply file was changed; ...").
- The run is not `done` while any cell is incomplete; a run ends `incomplete`, code `factory.uncertain`, exit 3.
- `factory run` on the folder sends nothing for it; `factory rerun --cell N` is the only way to a new attempt.
- Folders whose reply files are all present give the same status bytes as before.
