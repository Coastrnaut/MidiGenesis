# Research: kept Claude Code answers

- **Where answers are kept.** `keepNewCallFile` (src/qt/cli_studio_route.cpp) writes `replies/call-N.txt`, or `call-N-2.txt` and so on when the name is taken. After a call without a usable answer the raw output goes to
  `call-N.stream.jsonl`. The record in `calls.jsonl` names both in `reply_path` and `stream_path`.
- **Decision: start from the files, not from the records.** A record can be missing (MG-4610: `callRecordLost`) while the file is there. Alternative: list the records and look for the files. Rejected: it hides
  exactly the answers that are hardest to find.
- **Decision: do not parse raw output with `parseCliStream`.** It judges a run against what was allowed and keeps no text of a failed run. The list needs only the text parts of the model's messages, in order.
  Messages under the name `<synthetic>` are Claude Code's own words.
- **Decision: a window of its own.** The box in the tab AI verbs shows one answer and has Delete, which is out of scope. Alternative: a list inside that tab. Rejected: the tab needs a song and an AI.
- **Decision: no "used" state from `outcomes.jsonl`.** It names a call by its number, and numbers can repeat after the count starts anew.
