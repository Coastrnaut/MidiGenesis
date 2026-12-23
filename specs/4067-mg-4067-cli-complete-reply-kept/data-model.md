# Data Model: MG-4067

- **Cell record** (`mg.claude_cli.cell_record/1`): new optional field `reply_kept`: `complete_after_end` (the limit ended
  the program after a complete result; the response is ok) or `unused_after_cancel` (Cancel after a complete result; the
  response is the cancel). Absent otherwise and in older records.
- **Studio call record** (`mg.studio_cli_call/1`): carries the cell record's `reply_kept`; new optional `stream_path`
  (relative to the provider folder) when the raw stream of a send without a usable reply was saved.
- **CliSendOutcome**: new `streamPath` (absolute, empty when none); `replyPath` is also set for a reply kept unused.
