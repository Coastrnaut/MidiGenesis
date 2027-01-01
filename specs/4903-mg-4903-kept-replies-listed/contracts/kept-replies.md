# Contract: what is listed

1. A project folder is each folder directly below `projects`. A missing `projects` folder means an empty list.
2. A listed file is a regular file in `<project>/provider/claude-cli/replies/` with the name `call-<digits>` or `call-<digits>-<digits>` and the ending `.txt` or `.stream.jsonl`.
3. A record names a file by the last part of `reply_path` or `stream_path`, and only when the whole value is `replies/<name>`. Any other value names nothing.
4. Raw output is left out only when one record names both files and the answer file is there and can be read. Equal names or numbers prove nothing: call numbers start again when the settings are lost, and each kind of file is numbered on its own.
5. The text of an answer file is its bytes. The text of raw output is every text part of every assistant message, in order, joined by a line end, without messages of the model `<synthetic>`.
   A line that can't be read is passed over: the last line of a stopped program is often torn.
6. A file larger than 64 MiB isn't read; it counts as a file that can't be read.
7. No function of this contract writes, locks, moves or deletes anything.
